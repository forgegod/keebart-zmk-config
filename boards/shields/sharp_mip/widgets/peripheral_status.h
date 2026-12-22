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
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
    lv_obj_t *art_img;
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_ANIM)
    lv_obj_t *art_anim;
#endif
    uint8_t art_index;
#endif
    lv_color_t cbuf[CANVAS_SIZE * CANVAS_SIZE];
    struct status_state state;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);
#if IS_ENABLED(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
int sharp_mip_peripheral_art_next(void);
#endif
