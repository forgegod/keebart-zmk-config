/* SPDX-License-Identifier: MIT */

#pragma once

#include <lvgl.h>
#include <zephyr/sys/slist.h>

#define SHARP_MIP_HID_INDICATORS_ROW_HEIGHT 12

struct zmk_widget_hid_indicators_status {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_obj_t *canvas;
    uint8_t active;
    lv_color_t pixels[68 * SHARP_MIP_HID_INDICATORS_ROW_HEIGHT];
};

/* Mounts a 68 x 12 portrait row (12 x 68 in panel coordinates).
 * Keep the widget storage alive until its LVGL object is deleted.
 */
int zmk_widget_hid_indicators_status_init(struct zmk_widget_hid_indicators_status *widget,
                                          lv_obj_t *parent);
lv_obj_t *zmk_widget_hid_indicators_status_obj(struct zmk_widget_hid_indicators_status *widget);
