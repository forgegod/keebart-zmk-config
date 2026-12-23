/* SPDX-License-Identifier: MIT */

#pragma once

#include <lvgl.h>
#include <zephyr/sys/slist.h>

#define SHARP_MIP_RAW_HID_STATUS_WIDTH 68
#define SHARP_MIP_RAW_HID_STATUS_COLUMNS 8
#define SHARP_MIP_RAW_HID_STATUS_ROWS 7

struct sharp_mip_raw_hid_status {
    sys_snode_t node;
    lv_obj_t *obj;
    char text[SHARP_MIP_RAW_HID_STATUS_ROWS * (SHARP_MIP_RAW_HID_STATUS_COLUMNS + 1)];
};

/* Initialize on the display queue. Keep the zero-initialized widget alive until LV_EVENT_DELETE. */
int sharp_mip_raw_hid_status_init(struct sharp_mip_raw_hid_status *widget, lv_obj_t *parent);
lv_obj_t *sharp_mip_raw_hid_status_obj(const struct sharp_mip_raw_hid_status *widget);

/* Queue an update from the USB callbacks or the telemetry timeout. */
void sharp_mip_raw_hid_status_notify(void);
