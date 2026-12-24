/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>
#include "util.h"

struct zmk_widget_status {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_color_t cbuf[CANVAS_SIZE * CANVAS_SIZE];
    lv_color_t cbuf2[CANVAS_SIZE * CANVAS_SIZE];
    lv_color_t cbuf3[CANVAS_SIZE * CANVAS_SIZE];
    struct status_state state;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
enum sharp_mip_central_style {
    SHARP_MIP_CENTRAL_STYLE_ID_DEFAULT = 0,
    SHARP_MIP_CENTRAL_STYLE_ID_STRATA,
    SHARP_MIP_CENTRAL_STYLE_ID_COMPACT,
    SHARP_MIP_CENTRAL_STYLE_ID_WPM_GAUGE,
    SHARP_MIP_CENTRAL_STYLE_ID_BATTERY_MINIMAL,
    SHARP_MIP_CENTRAL_STYLE_ID_BOLD_TYPE,
    SHARP_MIP_CENTRAL_STYLE_COUNT,
};

int sharp_mip_style_default_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_strata_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_compact_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_wpm_gauge_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_battery_minimal_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_bold_type_init(struct zmk_widget_status *widget, lv_obj_t *parent);

int sharp_mip_central_style_next(void);
#endif
