/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#if defined(CONFIG_ZMK_SPLIT) && !defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include "widgets/peripheral_status.h"
#else
#include "widgets/status.h"
#endif

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY)
#include "widgets/rgb_control_overlay.h"
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_WIDGET_STATUS)
static struct zmk_widget_status status_widget;
#endif

lv_obj_t *zmk_display_status_screen() {

    lv_obj_t *screen;
    screen = lv_obj_create(NULL);

#if IS_ENABLED(CONFIG_SHARP_MIP_WIDGET_STATUS)
    zmk_widget_status_init(&status_widget, screen);
    lv_obj_align(zmk_widget_status_obj(&status_widget), LV_ALIGN_TOP_LEFT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY)
    sharp_mip_rgb_control_overlay_init(screen);
#endif

    return screen;
}
