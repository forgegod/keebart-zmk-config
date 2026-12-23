/* SPDX-License-Identifier: MIT */

#include "raw_hid_status.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>

#include <zmk/display.h>

#include "util.h"
#include "../src/raw_hid_telemetry.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);
static atomic_t has_widgets;

static void append_line(char *text, const char *line) {
    if (*line == '\0') {
        return;
    }
    size_t offset = strlen(text);
    if (offset > 0) {
        text[offset++] = '\n';
    }
    size_t length = MIN(strlen(line), (size_t)SHARP_MIP_RAW_HID_STATUS_COLUMNS);
    memcpy(text + offset, line, length);
    text[offset + length] = '\0';
}

static void format_status(char *text, const struct sharp_mip_raw_hid_state *state) {
    if (!state->connected) {
        if (IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_TIME)) {
            append_line(text, "--:--");
        }
        return;
    }

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_TIME) ||                                            \
    IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_VOLUME) ||                                          \
    IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER)
    char line[SHARP_MIP_RAW_HID_STATUS_COLUMNS + 1];
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_TIME)
    if (state->fields & SHARP_MIP_RAW_HID_HAS_TIME) {
        snprintf(line, sizeof(line), "%02u:%02u", (unsigned int)state->hour,
                 (unsigned int)state->minute);
        append_line(text, line);
    } else {
        append_line(text, "--:--");
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_VOLUME)
    if (state->fields & SHARP_MIP_RAW_HID_HAS_VOLUME) {
        snprintf(line, sizeof(line), "Vol %u%%", (unsigned int)state->volume);
        append_line(text, line);
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
    if (state->fields & SHARP_MIP_RAW_HID_HAS_LAYOUT) {
        append_line(text, state->layout);
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER)
    if (state->fields & SHARP_MIP_RAW_HID_HAS_WEATHER) {
        snprintf(line, sizeof(line), "%d C", (int)state->temperature);
        append_line(text, line);
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA)
    append_line(text, *state->title ? state->title : state->compact_media);
    append_line(text, state->artist);
    if (state->fields & SHARP_MIP_RAW_HID_HAS_PLAYBACK) {
        const char *status = state->playback_status == 1 ? "Play"
                             : state->playback_status == 2 ? "Paused"
                                                           : "Stopped";
        append_line(text, status);
    }
#endif
}

static void render(struct sharp_mip_raw_hid_status *widget, const char *text) {
    if (strcmp(widget->text, text) == 0) {
        return;
    }
    strcpy(widget->text, text);
    lv_label_set_text_static(widget->obj, widget->text);
    if (*text == '\0') {
        lv_obj_add_flag(widget->obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(widget->obj, LV_OBJ_FLAG_HIDDEN);
    }
}

static void refresh_widgets(struct k_work *work) {
    ARG_UNUSED(work);
    struct sharp_mip_raw_hid_state snapshot;
    char text[sizeof(((struct sharp_mip_raw_hid_status *)0)->text)] = {0};
    sharp_mip_raw_hid_get_snapshot(&snapshot);
    format_status(text, &snapshot);

    struct sharp_mip_raw_hid_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { render(widget, text); }
}

K_WORK_DEFINE(refresh_work, refresh_widgets);

void sharp_mip_raw_hid_status_notify(void) {
    if (atomic_get(&has_widgets)) {
        k_work_submit_to_queue(zmk_display_work_q(), &refresh_work);
    }
}

static void remove_widget(lv_event_t *event) {
    struct sharp_mip_raw_hid_status *widget = lv_event_get_user_data(event);
    sys_slist_find_and_remove(&widgets, &widget->node);
    widget->obj = NULL;
    atomic_set(&has_widgets, !sys_slist_is_empty(&widgets));
}

int sharp_mip_raw_hid_status_init(struct sharp_mip_raw_hid_status *widget, lv_obj_t *parent) {
    if (widget == NULL || parent == NULL) {
        return -EINVAL;
    }
    if (widget->obj != NULL) {
        return -EALREADY;
    }

    lv_obj_t *label = lv_label_create(parent);
    if (label == NULL) {
        return -ENOMEM;
    }
    if (lv_obj_add_event_cb(label, remove_widget, LV_EVENT_DELETE, widget) == NULL) {
        lv_obj_del(label);
        return -ENOMEM;
    }

    widget->obj = label;
    widget->text[0] = '\0';
    lv_label_set_text_static(label, widget->text);
    lv_obj_remove_style_all(label);
    lv_obj_set_width(label, SHARP_MIP_RAW_HID_STATUS_WIDTH);
    lv_obj_set_height(label, LV_SIZE_CONTENT);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_bg_color(label, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(label, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, LVGL_FOREGROUND, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_unscii_8, LV_PART_MAIN);
    lv_obj_set_style_text_letter_space(label, 0, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(label, 0, LV_PART_MAIN);
    lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);

    sys_slist_append(&widgets, &widget->node);
    atomic_set(&has_widgets, true);
    refresh_widgets(NULL);
    return 0;
}

lv_obj_t *sharp_mip_raw_hid_status_obj(const struct sharp_mip_raw_hid_status *widget) {
    return widget ? widget->obj : NULL;
}
