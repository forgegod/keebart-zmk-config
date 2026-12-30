/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <string.h>
#include "mip_canvas.h"
#include "../src/keebart_anim_cadence.h"
#include "../src/keebart_key_label.h"

/* Portrait is a continuous LSB-first stream (68 bits, no row padding).
 * LVGL indexed rows are MSB first. Rotate clockwise like the existing widget. */
#define KEEBART_ROW_BYTES (KSM_HEIGHT / 8u)

static inline bool keebart_blit_row(uint8_t *dst, const uint8_t *fb, unsigned row, bool rotate,
                                    bool inverted) {
    unsigned x = rotate ? KSM_WIDTH - 1 - row : row;
    bool changed = false;
    for (unsigned byte = 0; byte < KEEBART_ROW_BYTES; byte++) {
        uint8_t value = 0;
        for (unsigned bit = 0; bit < 8; bit++) {
            unsigned column = byte * 8 + bit;
            unsigned y = rotate ? column : KSM_HEIGHT - 1 - column;
            value = (value << 1) | ksm_get_px(fb, x, y);
        }
        if (inverted) {
            value = ~value;
        }
        if (dst[byte] != value) {
            dst[byte] = value;
            changed = true;
        }
    }
    return changed;
}

static inline uint8_t keebart_mods(uint8_t mods) { return (mods | (mods >> 4)) & 0x0f; }

/* Stock Keebart layouts are row-major. The ABI omits the inner encoder
 * positions and centers the shorter thumb rows in its 12-column grid. */
static inline void keebart_position(ksm_state_t *state, size_t count, uint32_t position) {
    static const struct {
        uint8_t count, widths[5];
    } layouts[] = {
        {60, {12, 12, 12, 14, 10}}, /* Sofle */
        {46, {0, 14, 14, 12, 6}},   /* Corne */
        {40, {0, 12, 12, 10, 6}},   /* Corne five-column */
        {42, {0, 12, 12, 12, 6}},   /* Piantor */
        {36, {0, 10, 10, 10, 6}},
    };
    state->last_key_row = state->last_key_column = KSM_POSITION_NONE;
    for (unsigned i = 0; i < sizeof(layouts) / sizeof(layouts[0]); i++) {
        if (count != layouts[i].count) {
            continue;
        }
        for (unsigned row = 0; row < 5; row++) {
            unsigned width = layouts[i].widths[row];
            if (position >= width) {
                position -= width;
                continue;
            }
            bool encoders = width == 14 || (count == 40 && row < 3);
            if (encoders) {
                unsigned center = width / 2 - 1;
                if (position == center || position == center + 1) {
                    return;
                }
                width -= 2;
                if (position > center) {
                    position -= 2;
                }
            }
            state->last_key_column = position + (12 - width) / 2;
            state->last_key_row = row;
            return;
        }
    }
}

#ifdef __ZEPHYR__
/* Included by exactly one role. Only the display queue touches LVGL and the preset. */
#include <lvgl.h>
#include <zephyr/kernel.h>
#include <zmk/display.h>
#include <zmk/physical_layouts.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/position_state_changed.h>
#if IS_ENABLED(CONFIG_ZMK_BATTERY)
#include <zmk/battery.h>
#include <zmk/events/battery_state_changed.h>
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/usb.h>
#include <zmk/events/usb_conn_state_changed.h>
#endif

#if defined(SHARP_MIP_KEEBART_ANIM_ALWAYS)
#define PRESET_MODE KEEBART_ANIM_ALWAYS
#elif defined(SHARP_MIP_KEEBART_ANIM_BALANCED)
#define PRESET_MODE KEEBART_ANIM_BALANCED
#elif defined(SHARP_MIP_KEEBART_ANIM_EVENTS)
#define PRESET_MODE KEEBART_ANIM_EVENTS
#else
#error "Missing Sharp MiP animation mode"
#endif

static lv_obj_t *canvas;
static uint8_t fb[KSM_FB_BYTES];
static struct {
    lv_color32_t palette[2];
    uint8_t rows[KSM_WIDTH][KEEBART_ROW_BYTES];
} image;

/* Event callbacks may run before display initialization or during a render. */
static struct k_spinlock state_lock;
static ksm_state_t pending = {
    .central_battery = KSM_BATTERY_UNKNOWN,
    .peripheral_battery = KSM_BATTERY_UNKNOWN,
    .transport = KSM_TRANSPORT_NONE,
    .last_key_column = KSM_POSITION_NONE,
    .last_key_row = KSM_POSITION_NONE,
};
static uint32_t last_input_ms;
static uint32_t last_frame_ms;

#define KEEBART_SPLIT_STATUS                                                                       \
    (IS_ENABLED(CONFIG_SHARP_MIP_KEEBART_SYNC) && IS_ENABLED(CONFIG_ZMK_SPLIT_BLE))
#if KEEBART_SPLIT_STATUS
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
/* ussync v1 has neither reverse power telemetry nor the full host profile masks.
 * A paired-only encrypted characteristic supplements it without sending key data. */
#define KEEBART_UUID(id)                                                                           \
    BT_UUID_DECLARE_128(BT_UUID_128_ENCODE(0xaccd1b32, 0x3844, 0x4821, 0xad5a, id))
#define KEEBART_STATUS_UUID KEEBART_UUID(0x9b23711a7021)
struct peripheral_power {
    uint8_t level, charging;
};
struct central_output {
    uint8_t transport, bonded, connected, caps_word;
};
#endif

static inline uint8_t local_battery(void) {
#if IS_ENABLED(CONFIG_ZMK_BATTERY)
    return zmk_battery_state_of_charge();
#else
    return KSM_BATTERY_UNKNOWN;
#endif
}

static inline bool local_charging(void) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    return zmk_usb_is_powered();
#else
    return false;
#endif
}

static void preset_snapshot(ksm_state_t *state);
static void preset_event(const zmk_event_t *eh);
static void draw_frame(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(frame_work, draw_frame);

static inline void set_layer(ksm_state_t *state, uint8_t index, const char *name) {
    state->layer = index;
    keebart_copy_ascii_bounded(state->layer_name, sizeof(state->layer_name), name);
    if (!state->layer_name[0]) {
        snprintk(state->layer_name, sizeof(state->layer_name), "L%u", (unsigned)index);
    }
}

static inline void sample_wpm(uint8_t wpm) {
    memmove(pending.wpm_history, pending.wpm_history + 1, KSM_WPM_SAMPLES - 1);
    pending.wpm_history[KSM_WPM_SAMPLES - 1] = pending.wpm = wpm;
}

static void blit_frame(void) {
    /* The LS0xx driver accepts full-width rows. Merge adjacent dirty lines. */
    int start = -1;
    for (int row = 0; row <= (int)KSM_WIDTH; row++) {
        if (row < (int)KSM_WIDTH &&
            keebart_blit_row(image.rows[row], fb, row, IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180),
                             IS_ENABLED(CONFIG_SHARP_MIP_WIDGET_INVERTED))) {
            if (start < 0) {
                start = row;
            }
        } else if (start >= 0) {
            lv_area_t area = {0, start, KSM_HEIGHT - 1, row - 1};
            /* LVGL 8 pads object invalidations by five pixels on each side.
             * This untransformed full-screen canvas is already in display coordinates. */
            _lv_inv_area(lv_obj_get_disp(canvas), &area);
            start = -1;
        }
    }
}

static void draw_frame(struct k_work *work) {
    if (zmk_activity_get_state() != ZMK_ACTIVITY_ACTIVE) {
        return;
    }
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    ksm_state_t state = pending;
    uint32_t input = last_input_ms;
    k_spin_unlock(&state_lock, key);

    state.now_ms = k_uptime_get_32();
    /* Coalesce related position, keycode and status events during animation. */
    uint32_t elapsed = keebart_elapsed_ms(state.now_ms, last_frame_ms);
    if (PRESET_MODE != KEEBART_ANIM_EVENTS && work && elapsed < 100) {
        k_work_schedule_for_queue(zmk_display_work_q(), &frame_work, K_MSEC(100 - elapsed));
        return;
    }
    last_frame_ms = state.now_ms;
    preset_snapshot(&state);
#if IS_ENABLED(CONFIG_ZMK_SPLIT) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    ksm_preset_render_right(fb, &state);
#else
    ksm_preset_render_left(fb, &state);
#endif
    blit_frame();

    uint32_t delay = keebart_anim_next_delay_ms(PRESET_MODE, KEEBART_ACT_ACTIVE,
                                                keebart_elapsed_ms(state.now_ms, input), true);
    if (delay && zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE) {
        /* Do not replace an immediate refresh queued during rendering. */
        k_work_schedule_for_queue(zmk_display_work_q(), &frame_work, K_MSEC(delay));
    }
}

static void request_frame(void) {
    if (zmk_display_is_initialized()) {
        if (zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE) {
            k_work_reschedule_for_queue(zmk_display_work_q(), &frame_work, K_NO_WAIT);
        } else {
            k_work_cancel_delayable(&frame_work);
        }
    }
}

static int handle_event(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(eh);
    k_spinlock_key_t key = k_spin_lock(&state_lock);
    if (pos && pos->state) {
        last_input_ms = k_uptime_get_32();
        if (pos->source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
            pending.key_press_count++;
            const struct zmk_physical_layout *const *layouts;
            size_t count = zmk_physical_layouts_get_list(&layouts);
            int selected = zmk_physical_layouts_get_selected();
            size_t keys =
                selected >= 0 && (size_t)selected < count ? layouts[selected]->keys_len : 0;
            keebart_position(&pending, keys, pos->position);
        }
    }
    preset_event(eh);
    k_spin_unlock(&state_lock, key);

    request_frame();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(keebart, handle_event);
ZMK_SUBSCRIPTION(keebart, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(keebart, zmk_position_state_changed);
#if IS_ENABLED(CONFIG_ZMK_BATTERY)
ZMK_SUBSCRIPTION(keebart, zmk_battery_state_changed);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(keebart, zmk_usb_conn_state_changed);
#endif

void keebart_preset_init(lv_obj_t *screen) {
    canvas = lv_canvas_create(screen);
    lv_canvas_set_buffer(canvas, &image, KSM_HEIGHT, KSM_WIDTH, LV_IMG_CF_INDEXED_1BIT);
    lv_canvas_set_palette(canvas, 0, lv_color_white());
    lv_canvas_set_palette(canvas, 1, lv_color_black());
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);
    draw_frame(NULL);
}
#endif /* __ZEPHYR__ */
