/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#include <zephyr/sys/util.h>
#include <lvgl.h>

#define SHARP_MIP_RGB_OVERLAY_ACTIVE                                                              \
    (IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY) &&                                  \
     (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)))

#if SHARP_MIP_RGB_OVERLAY_ACTIVE
#include "widgets/rgb_control_overlay.h"
#endif

#ifdef CONFIG_SHARP_MIP_KEEBART_PRESET
void keebart_preset_init(lv_obj_t *screen);
#else
#if defined(CONFIG_ZMK_SPLIT) && !defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include "widgets/peripheral_status.h"
#else
#include "widgets/status.h"
#endif

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define SHARP_MIP_CENTRAL_SWITCH_ACTIVE                                                            \
    (IS_ENABLED(CONFIG_SHARP_MIP_WIDGET_STATUS) &&                                                 \
     IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH) &&                                        \
     (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)))

#if IS_ENABLED(CONFIG_SHARP_MIP_WIDGET_STATUS)
static struct zmk_widget_status status_widget;
#endif

#if SHARP_MIP_CENTRAL_SWITCH_ACTIVE
#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zmk/display.h>

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_PERSIST)
#include <zephyr/settings/settings.h>
#endif

typedef int (*sharp_mip_style_init_fn)(struct zmk_widget_status *widget, lv_obj_t *parent);

#define STYLE_ENABLED(id)                                                                        \
    (IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_STYLE_##id) ||                                            \
     IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_##id))
#define STYLE_BIT(id) (STYLE_ENABLED(id) << SHARP_MIP_CENTRAL_STYLE_ID_##id)

static const uint8_t style_enabled = STYLE_BIT(DEFAULT) | STYLE_BIT(STRATA) | STYLE_BIT(COMPACT) |
                                     STYLE_BIT(WPM_GAUGE) | STYLE_BIT(BATTERY_MINIMAL) |
                                     STYLE_BIT(BOLD_TYPE);

static const char *const style_tokens[SHARP_MIP_CENTRAL_STYLE_COUNT] = {
    [SHARP_MIP_CENTRAL_STYLE_ID_DEFAULT] = "default",
    [SHARP_MIP_CENTRAL_STYLE_ID_STRATA] = "strata",
    [SHARP_MIP_CENTRAL_STYLE_ID_COMPACT] = "compact",
    [SHARP_MIP_CENTRAL_STYLE_ID_WPM_GAUGE] = "wpm_gauge",
    [SHARP_MIP_CENTRAL_STYLE_ID_BATTERY_MINIMAL] = "battery_minimal",
    [SHARP_MIP_CENTRAL_STYLE_ID_BOLD_TYPE] = "bold_type",
};

static const sharp_mip_style_init_fn style_inits[SHARP_MIP_CENTRAL_STYLE_COUNT] = {
#if STYLE_ENABLED(DEFAULT)
    [SHARP_MIP_CENTRAL_STYLE_ID_DEFAULT] = sharp_mip_style_default_init,
#endif
#if STYLE_ENABLED(STRATA)
    [SHARP_MIP_CENTRAL_STYLE_ID_STRATA] = sharp_mip_style_strata_init,
#endif
#if STYLE_ENABLED(COMPACT)
    [SHARP_MIP_CENTRAL_STYLE_ID_COMPACT] = sharp_mip_style_compact_init,
#endif
#if STYLE_ENABLED(WPM_GAUGE)
    [SHARP_MIP_CENTRAL_STYLE_ID_WPM_GAUGE] = sharp_mip_style_wpm_gauge_init,
#endif
#if STYLE_ENABLED(BATTERY_MINIMAL)
    [SHARP_MIP_CENTRAL_STYLE_ID_BATTERY_MINIMAL] = sharp_mip_style_battery_minimal_init,
#endif
#if STYLE_ENABLED(BOLD_TYPE)
    [SHARP_MIP_CENTRAL_STYLE_ID_BOLD_TYPE] = sharp_mip_style_bold_type_init,
#endif
};

static lv_obj_t *style_root;
static uint8_t active_style_index;
static uint8_t cycle_order[SHARP_MIP_CENTRAL_STYLE_COUNT];
static uint8_t cycle_count;

static void warn_style_token(const char *token, size_t len) {
    LOG_WRN("Skipping unknown or excluded central style '%.*s'", (int)MIN(len, 48U), token);
}

static uint8_t boot_style_index(void) {
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_STYLE_STRATA)
    return SHARP_MIP_CENTRAL_STYLE_ID_STRATA;
#elif IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_STYLE_COMPACT)
    return SHARP_MIP_CENTRAL_STYLE_ID_COMPACT;
#elif IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_STYLE_WPM_GAUGE)
    return SHARP_MIP_CENTRAL_STYLE_ID_WPM_GAUGE;
#elif IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_STYLE_BATTERY_MINIMAL)
    return SHARP_MIP_CENTRAL_STYLE_ID_BATTERY_MINIMAL;
#elif IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_STYLE_BOLD_TYPE)
    return SHARP_MIP_CENTRAL_STYLE_ID_BOLD_TYPE;
#else
    return SHARP_MIP_CENTRAL_STYLE_ID_DEFAULT;
#endif
}

static void sharp_mip_apply_central_style(uint8_t idx) {
    if (!style_root || !sharp_mip_cycle_enabled(style_enabled, idx)) {
        return;
    }
    if (status_widget.obj) {
        lv_obj_del(status_widget.obj);
        status_widget.obj = NULL;
    }
    memset(&status_widget.state, 0, sizeof(status_widget.state));
    int rc = style_inits[idx](&status_widget, style_root);
    if (rc < 0) {
        LOG_WRN("Failed to mount central style %u: %d", (unsigned)idx, rc);
    }
    if (status_widget.obj) {
        lv_obj_align(status_widget.obj, LV_ALIGN_TOP_LEFT, 0, 0);
    }
    active_style_index = idx;
}

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_PERSIST)
static K_MUTEX_DEFINE(style_settings_lock);
static uint8_t persisted_style_index;
static bool persisted_style_valid;
static uint8_t pending_save_style_index;

static void sharp_mip_style_restore(struct k_work *work) {
    ARG_UNUSED(work);
    k_mutex_lock(&style_settings_lock, K_FOREVER);
    uint8_t idx = persisted_style_index;
    bool valid = persisted_style_valid;
    k_mutex_unlock(&style_settings_lock);

    if (valid) {
        sharp_mip_apply_central_style(idx);
    }
}

static K_WORK_DEFINE(style_restore_work, sharp_mip_style_restore);

static int sharp_mip_style_settings_set(const char *name, size_t len, settings_read_cb read_cb,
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
    if (!sharp_mip_cycle_restore_valid(record, len, boot_style_index(), style_enabled)) {
        return 0;
    }

    k_mutex_lock(&style_settings_lock, K_FOREVER);
    persisted_style_index = record[0];
    persisted_style_valid = true;
    bool ready = style_root != NULL && zmk_display_is_initialized();
    k_mutex_unlock(&style_settings_lock);

    if (ready) {
        rc = k_work_submit_to_queue(zmk_display_work_q(), &style_restore_work);
        if (rc < 0) {
            LOG_WRN("Failed to queue central style restore: %d", rc);
            return rc;
        }
    }
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(sharp_mip_style, "sharp_mip/style", NULL,
                               sharp_mip_style_settings_set, NULL, NULL);

static void sharp_mip_style_save(struct k_work *work) {
    ARG_UNUSED(work);
    k_mutex_lock(&style_settings_lock, K_FOREVER);
    uint8_t idx = pending_save_style_index;
    k_mutex_unlock(&style_settings_lock);

    const uint8_t record[] = {idx, boot_style_index()};
    int rc = settings_save_one("sharp_mip/style/idx", record, sizeof(record));
    if (rc < 0) {
        LOG_WRN("Failed to save central style index: %d", rc);
    }
}

static K_WORK_DELAYABLE_DEFINE(style_save_work, sharp_mip_style_save);

static void sharp_mip_style_schedule_save(uint8_t idx) {
    k_mutex_lock(&style_settings_lock, K_FOREVER);
    persisted_style_valid = false;
    pending_save_style_index = idx;
    k_mutex_unlock(&style_settings_lock);

    int rc = k_work_reschedule(&style_save_work, K_SECONDS(1));
    if (rc < 0) {
        LOG_WRN("Failed to schedule central style save: %d", rc);
    }
}
#endif

static void sharp_mip_central_style_next_work_cb(struct k_work *work) {
    ARG_UNUSED(work);
    uint8_t next;
    if (!style_root || !sharp_mip_cycle_enabled(style_enabled, active_style_index) ||
        !sharp_mip_cycle_next(cycle_order, cycle_count, active_style_index, &next)) {
        return;
    }
    sharp_mip_apply_central_style(next);
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_PERSIST)
    sharp_mip_style_schedule_save(active_style_index);
#endif
}

K_WORK_DEFINE(sharp_mip_central_style_next_work, sharp_mip_central_style_next_work_cb);

int sharp_mip_central_style_next(void) {
    if (!zmk_display_is_initialized()) {
        return 0;
    }
    int rc = k_work_submit_to_queue(zmk_display_work_q(), &sharp_mip_central_style_next_work);
    if (rc < 0) {
        LOG_WRN("Failed to queue central style switch: %d", rc);
        return rc;
    }
    return 0;
}
#endif

#endif /* CONFIG_SHARP_MIP_KEEBART_PRESET */

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

#ifdef CONFIG_SHARP_MIP_KEEBART_PRESET
    keebart_preset_init(screen);
#elif SHARP_MIP_CENTRAL_SWITCH_ACTIVE
    cycle_count = sharp_mip_cycle_build(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_ORDER, style_tokens,
                                       ARRAY_SIZE(cycle_order), style_enabled, cycle_order,
                                       warn_style_token);
    if (!cycle_count) {
        LOG_ERR("Central style cycle is empty");
        return screen;
    }

    lv_obj_t *root = lv_obj_create(screen);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, 160, CANVAS_SIZE);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(root, LV_ALIGN_TOP_LEFT, 0, 0);

    uint8_t boot_idx = boot_style_index();
    if (!sharp_mip_cycle_enabled(style_enabled, boot_idx)) {
        boot_idx = cycle_order[0];
    }
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_PERSIST)
    k_mutex_lock(&style_settings_lock, K_FOREVER);
    if (persisted_style_valid && sharp_mip_cycle_enabled(style_enabled, persisted_style_index)) {
        boot_idx = persisted_style_index;
    }
    style_root = root;
    k_mutex_unlock(&style_settings_lock);
#else
    style_root = root;
#endif
    sharp_mip_apply_central_style(boot_idx);
#elif IS_ENABLED(CONFIG_SHARP_MIP_WIDGET_STATUS)
    if (zmk_widget_status_init(&status_widget, screen) == 0) {
        lv_obj_align(zmk_widget_status_obj(&status_widget), LV_ALIGN_TOP_LEFT, 0, 0);
    }
#endif

#if SHARP_MIP_RGB_OVERLAY_ACTIVE
    /* The opaque overlay must be the last sibling above either display mode. */
    sharp_mip_rgb_control_overlay_init(screen);
#endif

    return screen;
}
