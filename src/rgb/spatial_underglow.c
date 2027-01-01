/*
 * Copyright (c) 2020 The ZMK Contributors
 * Copyright (c) 2026 Keebart
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>

#include <drivers/ext_power.h>
#include <zmk/activity.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/physical_layouts.h>
#include <zmk/rgb_underglow.h>
#include <zmk/workqueue.h>

#include "render.h"
#include "slots.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if !DT_HAS_CHOSEN(zmk_underglow)
#error "Keebart spatial RGB requires a zmk,underglow chosen node"
#endif

#define STRIP_NODE DT_CHOSEN(zmk_underglow)
#define STRIP_PIXELS DT_PROP(STRIP_NODE, chain_length)
#define HUE_MAX 360
#define PERCENT_MAX 100
#define FRAME_MS 50

#define REACTIVE_SLOTS (KEEBART_RGB_IS_REACTIVE(CONFIG_KEEBART_RGB_SLOT_0) || \
                        KEEBART_RGB_IS_REACTIVE(CONFIG_KEEBART_RGB_SLOT_1) || \
                        KEEBART_RGB_IS_REACTIVE(CONFIG_KEEBART_RGB_SLOT_2) || \
                        KEEBART_RGB_IS_REACTIVE(CONFIG_KEEBART_RGB_SLOT_3))

#if DT_NODE_EXISTS(DT_NODELABEL(five_col_layout))
#define COMPACT_CHAIN (DT_SAME_NODE(DT_CHOSEN(zmk_physical_layout), DT_NODELABEL(five_col_layout)) || \
                       STRIP_PIXELS == KS_HALF_LEDS - 3)
#else
#define COMPACT_CHAIN false
#endif

#ifdef KEEBART_RGB_RIGHT
#define HALF_OFFSET KS_HALF_LEDS
#else
#define HALF_OFFSET 0
#endif

BUILD_ASSERT(STRIP_PIXELS == KS_HALF_LEDS || (COMPACT_CHAIN && STRIP_PIXELS == KS_HALF_LEDS - 3),
             "RGB strip length does not match the Keebart geometry");

/* Preserve the ZMK v0.3 rgb/underglow/state record in both directions. */
struct rgb_underglow_state {
    struct zmk_led_hsb color;
    uint8_t animation_speed;
    uint8_t current_slot;
    uint16_t stock_animation_step;
    uint8_t on;
};
BUILD_ASSERT(sizeof(struct rgb_underglow_state) == 10);

static struct rgb_underglow_state state = {
    .color = {
        .h = CONFIG_ZMK_RGB_UNDERGLOW_HUE_START,
        .s = CONFIG_ZMK_RGB_UNDERGLOW_SAT_START,
        .b = CONFIG_ZMK_RGB_UNDERGLOW_BRT_START,
    },
    .animation_speed = CONFIG_ZMK_RGB_UNDERGLOW_SPD_START,
    .current_slot = CONFIG_ZMK_RGB_UNDERGLOW_EFF_START,
    .on = IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_ON_START),
};

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER)
static const struct device *const ext_power = DEVICE_DT_GET(DT_INST(0, zmk_ext_power_generic));
/* Protected by rgb_lock. A settings reload invalidates the last power command. */
static bool strip_on;
#endif

static struct led_rgb pixels[STRIP_PIXELS];
static struct ks_renderer renderer;
static bool ready;
static bool running;
static bool idle_allowed = true;
static bool usb_allowed = true;
static int64_t epoch;

K_MUTEX_DEFINE(rgb_lock);

static void write_pixels(void) {
    int err = led_strip_update_rgb(strip, pixels, ARRAY_SIZE(pixels));
    if (err < 0) {
        LOG_ERR("Failed to update the RGB strip (%d)", err);
    }
}

static void render_work_handler(struct k_work *work) {
    /* The low-priority worker owns this buffer. Keep the hit ring off its stack. */
    static struct ks_renderer hits;

    k_mutex_lock(&rgb_lock, K_FOREVER);
    const bool render = running;
    const int64_t frame_epoch = epoch;
    const int64_t now = k_uptime_get();
    const struct rgb_underglow_state snapshot = state;
    const uint8_t effect_id = keebart_rgb_slot_effect(snapshot.current_slot);
    if (render && KEEBART_RGB_IS_REACTIVE(effect_id)) {
        hits = renderer;
    }
    k_mutex_unlock(&rgb_lock);

    if (render) {
        const struct ks_effect effect = {
            .id = effect_id,
            .speed = keebart_rgb_speed(snapshot.animation_speed),
            .hue = snapshot.color.h * 256 / HUE_MAX,
            .saturation = snapshot.color.s * UINT8_MAX / PERCENT_MAX,
            .brightness = keebart_rgb_brightness(snapshot.color.b,
                                                 CONFIG_ZMK_RGB_UNDERGLOW_BRT_MIN,
                                                 CONFIG_ZMK_RGB_UNDERGLOW_BRT_MAX),
        };
        const struct ks_phase phase = ks_render_phase(&effect, now - frame_epoch);
        for (unsigned i = 0; i < ARRAY_SIZE(pixels); i++) {
            uint8_t index = ksh_led(COMPACT_CHAIN, i);
            uint8_t rgb[3] = {0};
            if (index != KS_NO_LED) {
                unsigned position = ks_led_positions[HALF_OFFSET + index];
                ks_render_pixel(&hits, &effect, position, now, &phase, rgb);
            }
            pixels[i] = (struct led_rgb){.r = rgb[0], .g = rgb[1], .b = rgb[2]};
        }
    } else {
        memset(pixels, 0, sizeof(pixels));
    }

    /* A sleep transition or effect restart can supersede a frame during rendering. */
    k_mutex_lock(&rgb_lock, K_FOREVER);
    bool send = running == render && (!render || frame_epoch == epoch);
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER)
    if (send && render && !strip_on) {
        int err = ext_power_enable(ext_power);
        if (err) {
            LOG_ERR("Failed to enable RGB external power (%d)", err);
        }
        strip_on = err == 0;
        send = strip_on;
    }
#endif
    k_mutex_unlock(&rgb_lock);
    if (!send) {
        return;
    }
    write_pixels();

#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER)
    if (!render) {
        k_mutex_lock(&rgb_lock, K_FOREVER);
        if (!running) {
            int err = ext_power_disable(ext_power);
            if (err) {
                LOG_ERR("Failed to disable RGB external power (%d)", err);
            }
            strip_on = false;
        }
        k_mutex_unlock(&rgb_lock);
    }
#endif
}

K_WORK_DEFINE(render_work, render_work_handler);

static void frame_timer_handler(struct k_timer *timer) {
    k_work_submit_to_queue(zmk_workqueue_lowprio_work_q(), &render_work);
}

K_TIMER_DEFINE(frame_timer, frame_timer_handler, NULL);

static void update_running(void) {
    bool enable = state.on && idle_allowed && usb_allowed;
    if (!ready || running == enable) {
        return;
    }

    running = enable;
    if (running) {
        epoch = k_uptime_get();
        k_timer_start(&frame_timer, K_NO_WAIT, K_MSEC(FRAME_MS));
    } else {
        k_timer_stop(&frame_timer);
        k_work_submit_to_queue(zmk_workqueue_lowprio_work_q(), &render_work);
    }
}

static bool valid_color(struct zmk_led_hsb color) {
    return color.h <= HUE_MAX && color.s <= PERCENT_MAX && color.b <= PERCENT_MAX;
}

#if IS_ENABLED(CONFIG_SETTINGS)
#define SETTINGS_PATH "rgb/underglow"

static int load_state(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    const char *next;
    struct rgb_underglow_state saved;
    if (!settings_name_steq(name, "state", &next) || next) {
        return -ENOENT;
    }
    if (len != sizeof(saved)) {
        return -EINVAL;
    }
    int rc = read_cb(arg, &saved, sizeof(saved));
    if (rc < 0) {
        return rc;
    }
    if (rc != sizeof(saved) || !valid_color(saved.color) ||
        saved.current_slot >= KEEBART_RGB_SLOT_COUNT ||
        !IN_RANGE(saved.animation_speed, 1, 5) || saved.on > 1) {
        return -EINVAL;
    }

    k_mutex_lock(&rgb_lock, K_FOREVER);
    state = saved;
    state.stock_animation_step = 0;
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER)
    strip_on = false;
#endif
    epoch = k_uptime_get();
    update_running();
    k_mutex_unlock(&rgb_lock);
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(rgb_underglow, SETTINGS_PATH, NULL, load_state, NULL, NULL);

static void save_state_handler(struct k_work *work) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    struct rgb_underglow_state snapshot = state;
    k_mutex_unlock(&rgb_lock);

    int err = settings_save_one(SETTINGS_PATH "/state", &snapshot, sizeof(snapshot));
    if (err) {
        LOG_ERR("Failed to save RGB underglow state (%d)", err);
    }
}

K_WORK_DELAYABLE_DEFINE(save_work, save_state_handler);
#endif

static int save_state(void) {
#if IS_ENABLED(CONFIG_SETTINGS)
    int rc = k_work_reschedule(&save_work, K_MSEC(CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE));
    return MIN(rc, 0);
#else
    return 0;
#endif
}

static int spatial_rgb_init(void) {
    if (!device_is_ready(strip)) {
        return -ENODEV;
    }
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER)
    if (!device_is_ready(ext_power)) {
        return -ENODEV;
    }
#endif

    k_mutex_lock(&rgb_lock, K_FOREVER);
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB)
    usb_allowed = zmk_usb_is_powered();
#endif
    ready = true;
    update_running();
    if (!running) {
        k_work_submit_to_queue(zmk_workqueue_lowprio_work_q(), &render_work);
    }
    k_mutex_unlock(&rgb_lock);
    return 0;
}

SYS_INIT(spatial_rgb_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

int zmk_rgb_underglow_get_state(bool *on) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    *on = state.on;
    bool available = ready;
    k_mutex_unlock(&rgb_lock);
    return available ? 0 : -ENODEV;
}

static int set_on(bool on, bool toggle) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    if (!ready) {
        k_mutex_unlock(&rgb_lock);
        return -ENODEV;
    }
    state.on = toggle ? !state.on : on;
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER)
    strip_on = false;
#endif
    memset(&renderer, 0, sizeof(renderer));
    epoch = k_uptime_get();
    update_running();
    int rc = save_state();
    k_mutex_unlock(&rgb_lock);
    return rc;
}

int zmk_rgb_underglow_on(void) { return set_on(true, false); }
int zmk_rgb_underglow_off(void) { return set_on(false, false); }
int zmk_rgb_underglow_toggle(void) { return set_on(false, true); }

static int wrap(int value, int direction, int range) {
    return (value + direction % range + range) % range;
}

int zmk_rgb_underglow_calc_effect(int direction) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    int slot = wrap(state.current_slot, direction, KEEBART_RGB_SLOT_COUNT);
    k_mutex_unlock(&rgb_lock);
    return slot;
}

/* Caller holds rgb_lock. */
static int select_slot(int slot) {
    if (!ready) {
        return -ENODEV;
    }
    if (slot < 0 || slot >= KEEBART_RGB_SLOT_COUNT) {
        return -EINVAL;
    }

    state.current_slot = slot;
    memset(&renderer, 0, sizeof(renderer));
    epoch = k_uptime_get();
    return save_state();
}

int zmk_rgb_underglow_select_effect(int slot) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    int rc = select_slot(slot);
    k_mutex_unlock(&rgb_lock);
    return rc;
}

int zmk_rgb_underglow_cycle_effect(int direction) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    int rc = select_slot(wrap(state.current_slot, direction, KEEBART_RGB_SLOT_COUNT));
    k_mutex_unlock(&rgb_lock);
    return rc;
}

static struct zmk_led_hsb adjust_hue(struct zmk_led_hsb color, int direction) {
    color.h = wrap(color.h % HUE_MAX, (direction % HUE_MAX) * CONFIG_ZMK_RGB_UNDERGLOW_HUE_STEP,
                   HUE_MAX);
    return color;
}

static struct zmk_led_hsb adjust_sat(struct zmk_led_hsb color, int direction) {
    int s = color.s + CLAMP(direction, -PERCENT_MAX, PERCENT_MAX) * CONFIG_ZMK_RGB_UNDERGLOW_SAT_STEP;
    color.s = CLAMP(s, 0, PERCENT_MAX);
    return color;
}

static struct zmk_led_hsb adjust_brt(struct zmk_led_hsb color, int direction) {
    int b = color.b + CLAMP(direction, -PERCENT_MAX, PERCENT_MAX) * CONFIG_ZMK_RGB_UNDERGLOW_BRT_STEP;
    color.b = CLAMP(b, 0, PERCENT_MAX);
    return color;
}

typedef struct zmk_led_hsb (*color_adjustment)(struct zmk_led_hsb color, int direction);

static struct zmk_led_hsb calc_color(color_adjustment adjust, int direction) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    struct zmk_led_hsb color = adjust(state.color, direction);
    k_mutex_unlock(&rgb_lock);
    return color;
}

struct zmk_led_hsb zmk_rgb_underglow_calc_hue(int direction) {
    return calc_color(adjust_hue, direction);
}

struct zmk_led_hsb zmk_rgb_underglow_calc_sat(int direction) {
    return calc_color(adjust_sat, direction);
}

struct zmk_led_hsb zmk_rgb_underglow_calc_brt(int direction) {
    return calc_color(adjust_brt, direction);
}

static int change_color(color_adjustment adjust, int direction) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    int rc = -ENODEV;
    if (ready) {
        state.color = adjust(state.color, direction);
        rc = save_state();
    }
    k_mutex_unlock(&rgb_lock);
    return rc;
}

int zmk_rgb_underglow_change_hue(int direction) { return change_color(adjust_hue, direction); }
int zmk_rgb_underglow_change_sat(int direction) { return change_color(adjust_sat, direction); }
int zmk_rgb_underglow_change_brt(int direction) { return change_color(adjust_brt, direction); }

int zmk_rgb_underglow_change_spd(int direction) {
    k_mutex_lock(&rgb_lock, K_FOREVER);
    int rc = -ENODEV;
    if (ready) {
        state.animation_speed = CLAMP(state.animation_speed + CLAMP(direction, -4, 4), 1, 5);
        rc = save_state();
    }
    k_mutex_unlock(&rgb_lock);
    return rc;
}

int zmk_rgb_underglow_set_hsb(struct zmk_led_hsb color) {
    if (!valid_color(color)) {
        return -ENOTSUP;
    }

    k_mutex_lock(&rgb_lock, K_FOREVER);
    state.color = color;
    int rc = save_state();
    k_mutex_unlock(&rgb_lock);
    return rc;
}

#if REACTIVE_SLOTS
static unsigned full_layout_position(unsigned position) {
#if DT_NODE_EXISTS(DT_NODELABEL(five_col_transform))
    /* Corne and Piantor layouts share a matrix. Match the compact key's
     * row/column pair to its index in the coordinate table's full layout. */
#define MATRIX_ENTRY(node, prop, idx) DT_PROP_BY_IDX(node, prop, idx),
    static const uint16_t compact_map[] = {
        DT_FOREACH_PROP_ELEM(DT_NODELABEL(five_col_transform), map, MATRIX_ENTRY)};
    static const uint16_t full_map[] = {
        DT_FOREACH_PROP_ELEM(DT_NODELABEL(default_transform), map, MATRIX_ENTRY)};
#undef MATRIX_ENTRY
    BUILD_ASSERT(ARRAY_SIZE(full_map) == KS_KEYS);
    ZMK_MATRIX_TRANSFORM_EXTERN(DT_NODELABEL(five_col_transform));

    const struct zmk_physical_layout *const *layouts;
    size_t count = zmk_physical_layouts_get_list(&layouts);
    unsigned selected = zmk_physical_layouts_get_selected();
    if (selected < count &&
        layouts[selected]->matrix_transform ==
            ZMK_MATRIX_TRANSFORM_T_FOR_NODE(DT_NODELABEL(five_col_transform))) {
        if (position < ARRAY_SIZE(compact_map)) {
            for (unsigned i = 0; i < ARRAY_SIZE(full_map); i++) {
                if (full_map[i] == compact_map[position]) {
                    return i;
                }
            }
        }
        return KS_KEYS;
    }
#endif
    return position;
}
#endif

#if REACTIVE_SLOTS || IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_IDLE) || \
    IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB)
static int spatial_rgb_listener(const zmk_event_t *event) {
#if REACTIVE_SLOTS
    const struct zmk_position_state_changed *press = as_zmk_position_state_changed(event);
    if (press && press->state && press->source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        k_mutex_lock(&rgb_lock, K_FOREVER);
        if (state.on && KEEBART_RGB_IS_REACTIVE(keebart_rgb_slot_effect(state.current_slot))) {
            ks_render_press(&renderer, full_layout_position(press->position), press->timestamp);
        }
        k_mutex_unlock(&rgb_lock);
    }
#endif
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_IDLE)
    const struct zmk_activity_state_changed *activity = as_zmk_activity_state_changed(event);
    if (activity) {
        k_mutex_lock(&rgb_lock, K_FOREVER);
        idle_allowed = activity->state == ZMK_ACTIVITY_ACTIVE;
        update_running();
        k_mutex_unlock(&rgb_lock);
    }
#endif
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB)
    const struct zmk_usb_conn_state_changed *usb = as_zmk_usb_conn_state_changed(event);
    if (usb) {
        k_mutex_lock(&rgb_lock, K_FOREVER);
        usb_allowed = usb->conn_state != ZMK_USB_CONN_NONE;
        update_running();
        k_mutex_unlock(&rgb_lock);
    }
#endif
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(keebart_spatial_rgb, spatial_rgb_listener);
#endif

#if REACTIVE_SLOTS
ZMK_SUBSCRIPTION(keebart_spatial_rgb, zmk_position_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_IDLE)
ZMK_SUBSCRIPTION(keebart_spatial_rgb, zmk_activity_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB)
ZMK_SUBSCRIPTION(keebart_spatial_rgb, zmk_usb_conn_state_changed);
#endif
