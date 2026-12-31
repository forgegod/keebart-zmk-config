/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <zephyr/kernel.h>

#define SHARP_MIP_PRESET_ANIMATED                                                                 \
    (IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP) &&                                     \
     !IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH))
#define SHARP_MIP_PRESET_RANDOM_BOOT                                                               \
    (!IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_MOUNTAIN) &&                                      \
     !IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_BALLOON) &&                                       \
     !IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP))

#define ART_BALLOON_ENABLED                                                                      \
    (IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_BALLOON) || SHARP_MIP_PRESET_RANDOM_BOOT ||         \
     IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_INCLUDE_BALLOON))
#define ART_MOUNTAIN_ENABLED                                                                     \
    (IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_MOUNTAIN) || SHARP_MIP_PRESET_RANDOM_BOOT ||        \
     IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_INCLUDE_MOUNTAIN))
#define ART_URCHIN_ENABLED                                                                       \
    (IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP) ||                                    \
     IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_ANIM))

#if SHARP_MIP_PRESET_RANDOM_BOOT
#include <zephyr/random/random.h>
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST)
#include <zephyr/settings/settings.h>
#endif

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>

#include "peripheral_status.h"
#include "status.h"

enum sharp_mip_art_id {
    SHARP_MIP_ART_BALLOON = 0,
    SHARP_MIP_ART_MOUNTAIN = 1,
    SHARP_MIP_ART_URCHIN = 2,
    SHARP_MIP_ART_COUNT,
    SHARP_MIP_ART_PRESET_RANDOM_BOOT = UINT8_MAX,
};

LV_IMG_DECLARE(balloon);
LV_IMG_DECLARE(mountain);

#if ART_URCHIN_ENABLED
LV_IMG_DECLARE(corro01);
LV_IMG_DECLARE(corro02);
LV_IMG_DECLARE(corro03);
LV_IMG_DECLARE(corro04);
LV_IMG_DECLARE(corro05);
LV_IMG_DECLARE(corro06);
LV_IMG_DECLARE(corro07);
LV_IMG_DECLARE(corro08);
LV_IMG_DECLARE(corro09);
LV_IMG_DECLARE(corro10);
LV_IMG_DECLARE(corro11);
LV_IMG_DECLARE(corro12);

static const void *sharp_mip_art_frames[] = {
    &corro01, &corro02, &corro03, &corro04, &corro05, &corro06,
    &corro07, &corro08, &corro09, &corro10, &corro11, &corro12,
};
BUILD_ASSERT(ARRAY_SIZE(sharp_mip_art_frames) <= 127, "LVGL 8 animimg frame count exceeds int8_t");
#endif

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct peripheral_status_state {
    bool connected;
};

static void draw_top(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
    lv_draw_rect_dsc_t rect_black_dsc;
    init_rect_dsc(&rect_black_dsc, LVGL_BACKGROUND);

    // Fill background
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &rect_black_dsc);

    // Draw battery
    draw_battery(canvas, state);

    // Draw output status
    lv_canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &label_dsc,
                        state->connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    // Rotate canvas
    rotate_canvas(canvas, cbuf);
}

static void set_battery_status(struct zmk_widget_status *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    widget->state.battery = state.level;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    return (struct battery_status_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)

ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

static struct peripheral_status_state get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    return (struct peripheral_status_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void set_connection_status(struct zmk_widget_status *widget,
                                  struct peripheral_status_state state) {
    widget->state.connected = state.connected;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void output_status_update_cb(struct peripheral_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_connection_status(widget, state); }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            output_status_update_cb, get_state)
ZMK_SUBSCRIPTION(widget_peripheral_status, zmk_split_peripheral_status_changed);

#ifdef CONFIG_SHARP_MIP_ROTATE_180 // sets positions for default and flipped canvases
int art_pos = 20;
int top_pos = 0;
#else
int art_pos = 0;
int top_pos = 92;
#endif

#if !SHARP_MIP_PRESET_ANIMATED
static const lv_img_dsc_t *const art_pool[SHARP_MIP_ART_COUNT] = {
#if ART_BALLOON_ENABLED
    [SHARP_MIP_ART_BALLOON] = &balloon,
#endif
#if ART_MOUNTAIN_ENABLED
    [SHARP_MIP_ART_MOUNTAIN] = &mountain,
#endif
    [SHARP_MIP_ART_URCHIN] = NULL,
};

#if SHARP_MIP_PRESET_RANDOM_BOOT
#define SHARP_MIP_ART_BOOT_PRESET SHARP_MIP_ART_PRESET_RANDOM_BOOT
#elif IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP)
#define SHARP_MIP_ART_BOOT_PRESET SHARP_MIP_ART_URCHIN
#elif IS_ENABLED(CONFIG_SHARP_MIP_DISPLAY_PRESET_MOUNTAIN)
#define SHARP_MIP_ART_BOOT_PRESET SHARP_MIP_ART_MOUNTAIN
#else
#define SHARP_MIP_ART_BOOT_PRESET SHARP_MIP_ART_BALLOON
#endif
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
static const uint8_t art_enabled = (ART_BALLOON_ENABLED << SHARP_MIP_ART_BALLOON) |
                                   (ART_MOUNTAIN_ENABLED << SHARP_MIP_ART_MOUNTAIN) |
                                   (ART_URCHIN_ENABLED << SHARP_MIP_ART_URCHIN);

static const char *const art_tokens[SHARP_MIP_ART_COUNT] = {
    [SHARP_MIP_ART_BALLOON] = "balloon",
    [SHARP_MIP_ART_MOUNTAIN] = "mountain",
    [SHARP_MIP_ART_URCHIN] = "urchin_loop",
};

static uint8_t cycle_order[SHARP_MIP_ART_COUNT];
static uint8_t cycle_count;

static void warn_art_token(const char *token, size_t len) {
    LOG_WRN("Skipping unknown or excluded artwork '%.*s'", (int)MIN(len, 48U), token);
}

static void sharp_mip_apply_art(struct zmk_widget_status *widget, uint8_t idx) {
    if (!sharp_mip_cycle_enabled(art_enabled, idx)) {
        return;
    }
    widget->art_index = idx;
#if ART_URCHIN_ENABLED
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_ANIM)
    lv_obj_t *art_anim = widget->art_anim;
#else
    // Urchin Start also creates the animation just after the status canvas.
    lv_obj_t *art_anim = lv_obj_get_child(widget->obj, 1);
#endif
    if (idx == SHARP_MIP_ART_URCHIN) {
        lv_obj_add_flag(widget->art_img, LV_OBJ_FLAG_HIDDEN);
        if (lv_obj_has_flag(art_anim, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_clear_flag(art_anim, LV_OBJ_FLAG_HIDDEN);
            lv_animimg_start(art_anim);
        }
        return;
    }
    if (!lv_obj_has_flag(art_anim, LV_OBJ_FLAG_HIDDEN)) {
        lv_anim_del(art_anim, NULL);
        lv_obj_add_flag(art_anim, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(widget->art_img, LV_OBJ_FLAG_HIDDEN);
#endif
    lv_img_set_src(widget->art_img, art_pool[idx]);
}

#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST)
static K_MUTEX_DEFINE(art_settings_lock);
static uint8_t persisted_art_index;
static bool persisted_art_valid;
static uint8_t pending_save_art_index;

static void sharp_mip_art_restore(struct k_work *work) {
    ARG_UNUSED(work);
    k_mutex_lock(&art_settings_lock, K_FOREVER);
    uint8_t idx = persisted_art_index;
    bool valid = persisted_art_valid;
    k_mutex_unlock(&art_settings_lock);

    if (valid) {
        struct zmk_widget_status *widget;
        SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { sharp_mip_apply_art(widget, idx); }
    }
}

static K_WORK_DEFINE(art_restore_work, sharp_mip_art_restore);

static int sharp_mip_art_settings_set(const char *name, size_t len, settings_read_cb read_cb,
                                      void *cb_arg) {
    const char *next;
    uint8_t record[2];
    if (!name || !settings_name_steq(name, "idx", &next) || next) {
        return -ENOENT;
    }
    if (len != 1 && len != sizeof(record)) {
        return -EINVAL;
    }
    int rc = read_cb(cb_arg, record, len);
    if (rc < 0) {
        return rc;
    }
    if ((size_t)rc != len) {
        return -EINVAL;
    }
    if (!sharp_mip_cycle_restore_valid(record, len, SHARP_MIP_ART_BOOT_PRESET, art_enabled)) {
        return 0;
    }

    k_mutex_lock(&art_settings_lock, K_FOREVER);
    persisted_art_index = record[0];
    persisted_art_valid = true;
    bool ready = !sys_slist_is_empty(&widgets) && zmk_display_is_initialized();
    k_mutex_unlock(&art_settings_lock);

    if (ready) {
        rc = k_work_submit_to_queue(zmk_display_work_q(), &art_restore_work);
        if (rc < 0) {
            LOG_WRN("Failed to queue artwork restore: %d", rc);
            return rc;
        }
    }
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(sharp_mip_art, "sharp_mip/art", NULL, sharp_mip_art_settings_set,
                               NULL, NULL);

static void sharp_mip_art_save(struct k_work *work) {
    ARG_UNUSED(work);
    k_mutex_lock(&art_settings_lock, K_FOREVER);
    uint8_t idx = pending_save_art_index;
    k_mutex_unlock(&art_settings_lock);

    const uint8_t record[] = {idx, SHARP_MIP_ART_BOOT_PRESET};
    int rc = settings_save_one("sharp_mip/art/idx", record, sizeof(record));
    if (rc < 0) {
        LOG_WRN("Failed to save artwork index: %d", rc);
    }
}

static K_WORK_DELAYABLE_DEFINE(art_save_work, sharp_mip_art_save);

static void sharp_mip_art_schedule_save(uint8_t idx) {
    k_mutex_lock(&art_settings_lock, K_FOREVER);
    // A press supersedes any older restore still waiting on the display queue.
    persisted_art_valid = false;
    pending_save_art_index = idx;
    k_mutex_unlock(&art_settings_lock);

    int rc = k_work_reschedule(&art_save_work, K_SECONDS(1));
    if (rc < 0) {
        LOG_WRN("Failed to schedule artwork save: %d", rc);
    }
}
#endif

static void sharp_mip_art_next_work_cb(struct k_work *work) {
    ARG_UNUSED(work);
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        uint8_t next;
        if (!sharp_mip_cycle_enabled(art_enabled, widget->art_index) ||
            !sharp_mip_cycle_next(cycle_order, cycle_count, widget->art_index, &next)) {
            continue;
        }
        sharp_mip_apply_art(widget, next);
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST)
        sharp_mip_art_schedule_save(widget->art_index);
#endif
    }
}

K_WORK_DEFINE(sharp_mip_art_next_work, sharp_mip_art_next_work_cb);

int sharp_mip_peripheral_art_next(void) {
    if (!zmk_display_is_initialized()) {
        return 0;
    }
    int rc = k_work_submit_to_queue(zmk_display_work_q(), &sharp_mip_art_next_work);
    if (rc < 0) {
        LOG_WRN("Failed to queue artwork switch: %d", rc);
        return rc;
    }
    return 0;
}
#endif

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
    cycle_count = sharp_mip_cycle_build(CONFIG_SHARP_MIP_RUNTIME_ART_ORDER, art_tokens,
                                       ARRAY_SIZE(cycle_order), art_enabled, cycle_order,
                                       warn_art_token);
    if (!cycle_count) {
        LOG_ERR("Peripheral artwork cycle is empty");
        return -EINVAL;
    }
#endif

    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 160, 68);
    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_LEFT, top_pos, 0);
    lv_canvas_set_buffer(top, widget->cbuf, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

#if ART_URCHIN_ENABLED
    lv_obj_t *art_anim = lv_animimg_create(widget->obj);
    lv_obj_align(art_anim, LV_ALIGN_TOP_LEFT, art_pos, 0);
    lv_animimg_set_src(art_anim, sharp_mip_art_frames, ARRAY_SIZE(sharp_mip_art_frames));
    lv_animimg_set_duration(art_anim, CONFIG_SHARP_MIP_ART_DURATION_MS);
    lv_animimg_set_repeat_count(art_anim, LV_ANIM_REPEAT_INFINITE);
#if SHARP_MIP_PRESET_ANIMATED
    lv_animimg_start(art_anim);
#else
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_ANIM)
    widget->art_anim = art_anim;
#endif
    lv_obj_add_flag(art_anim, LV_OBJ_FLAG_HIDDEN);
#endif
#endif

#if !SHARP_MIP_PRESET_ANIMATED
    lv_obj_t *art_img = lv_img_create(widget->obj);
    lv_obj_align(art_img, LV_ALIGN_TOP_LEFT, art_pos, 0);
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
    widget->art_img = art_img;
#endif
#if SHARP_MIP_PRESET_RANDOM_BOOT
    uint8_t boot_idx = sys_rand32_get() % 2U;
#else
    uint8_t boot_idx = SHARP_MIP_ART_BOOT_PRESET;
#endif
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
    if (!sharp_mip_cycle_enabled(art_enabled, boot_idx)) {
        boot_idx = cycle_order[0];
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST)
    // Publish the widget and snapshot the boot selection together so a late load queues a restore.
    k_mutex_lock(&art_settings_lock, K_FOREVER);
    if (persisted_art_valid && sharp_mip_cycle_enabled(art_enabled, persisted_art_index)) {
        boot_idx = persisted_art_index;
    }
#endif
    sys_slist_append(&widgets, &widget->node);
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST)
    k_mutex_unlock(&art_settings_lock);
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
    sharp_mip_apply_art(widget, boot_idx);
#elif !SHARP_MIP_PRESET_ANIMATED
    lv_img_set_src(art_img, art_pool[boot_idx]);
#endif

    widget_battery_status_init();
    widget_peripheral_status_init();

    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
