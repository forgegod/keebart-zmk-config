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

#define ROW_HEIGHT SHARP_MIP_RAW_HID_STATUS_HEIGHT
#define MAX_COLS SHARP_MIP_RAW_HID_STATUS_COLUMNS

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);
static atomic_t has_widgets;

static void copy_row(char out[MAX_COLS + 1], const char *src) {
    if (src == NULL || *src == '\0') {
        out[0] = '\0';
        return;
    }
    size_t len = MIN(strlen(src), (size_t)MAX_COLS);
    memcpy(out, src, len);
    out[len] = '\0';
}

static void format_rows(char rows[SHARP_MIP_RAW_HID_STATUS_ROWS][MAX_COLS + 1],
                        const struct sharp_mip_raw_hid_state *state) {
    memset(rows, 0, SHARP_MIP_RAW_HID_STATUS_ROWS * (MAX_COLS + 1));

    if (!state->connected) {
        if (IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_TIME)) {
            copy_row(rows[0], "--:--");
        }
        return;
    }

    char line[24] = {0};
    bool layout_placed = false;
    ARG_UNUSED(line);
    ARG_UNUSED(layout_placed);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_TIME)
    char time_buf[6];
    if (state->fields & SHARP_MIP_RAW_HID_HAS_TIME) {
        snprintf(time_buf, sizeof(time_buf), "%02u:%02u", (unsigned int)state->hour,
                 (unsigned int)state->minute);
    } else {
        strcpy(time_buf, "--:--");
    }
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
    if ((state->fields & SHARP_MIP_RAW_HID_HAS_LAYOUT) && state->layout[0] != '\0') {
        snprintf(line, sizeof(line), "%s %.2s", time_buf, state->layout);
        copy_row(rows[0], line);
        layout_placed = true;
    } else
#endif
    {
        copy_row(rows[0], time_buf);
    }
#elif IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
    if ((state->fields & SHARP_MIP_RAW_HID_HAS_LAYOUT) && state->layout[0] != '\0') {
        copy_row(rows[0], state->layout);
        layout_placed = true;
    }
#endif

    size_t next_row = rows[0][0] != '\0' ? 1 : 0;
    ARG_UNUSED(next_row);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_VOLUME) &&                                         \
    IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER)
    if (next_row < SHARP_MIP_RAW_HID_STATUS_ROWS &&
        (state->fields & SHARP_MIP_RAW_HID_HAS_VOLUME) &&
        (state->fields & SHARP_MIP_RAW_HID_HAS_WEATHER)) {
        snprintf(line, sizeof(line), "V%u%% %dC", (unsigned int)state->volume,
                 (int)state->temperature);
        copy_row(rows[next_row++], line);
    } else
#endif
    {
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_VOLUME)
        if (next_row < SHARP_MIP_RAW_HID_STATUS_ROWS &&
            (state->fields & SHARP_MIP_RAW_HID_HAS_VOLUME)) {
            snprintf(line, sizeof(line), "Vol %u%%", (unsigned int)state->volume);
            copy_row(rows[next_row++], line);
        }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER)
        if (next_row < SHARP_MIP_RAW_HID_STATUS_ROWS &&
            (state->fields & SHARP_MIP_RAW_HID_HAS_WEATHER)) {
            snprintf(line, sizeof(line), "%d C", (int)state->temperature);
            copy_row(rows[next_row++], line);
        }
#endif
    }

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
    if (!layout_placed && next_row < SHARP_MIP_RAW_HID_STATUS_ROWS &&
        (state->fields & SHARP_MIP_RAW_HID_HAS_LAYOUT) && state->layout[0] != '\0') {
        copy_row(rows[next_row++], state->layout);
    }
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA)
    if (next_row < SHARP_MIP_RAW_HID_STATUS_ROWS) {
        const char *media = *state->title ? state->title
                            : *state->compact_media ? state->compact_media
                                                    : state->artist;
        if (*media != '\0') {
            copy_row(rows[next_row++], media);
        }
    }
#endif
}

static void render(struct sharp_mip_raw_hid_status *widget,
                   const char rows[SHARP_MIP_RAW_HID_STATUS_ROWS][MAX_COLS + 1]) {
    if (widget->canvas == NULL) {
        return;
    }
    if (widget->rendered && memcmp(widget->rows, rows, sizeof(widget->rows)) == 0) {
        return;
    }
    memcpy(widget->rows, rows, sizeof(widget->rows));
    widget->rendered = true;

    lv_canvas_fill_bg(widget->canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    lv_draw_label_dsc_t label;
    init_label_dsc(&label, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_CENTER);

    static const lv_coord_t row_y[SHARP_MIP_RAW_HID_STATUS_ROWS] = {2, 12};
    for (size_t i = 0; i < SHARP_MIP_RAW_HID_STATUS_ROWS; i++) {
        if (rows[i][0] != '\0') {
            lv_canvas_draw_text(widget->canvas, 0, row_y[i], SHARP_MIP_RAW_HID_STATUS_WIDTH,
                                &label, rows[i]);
        }
    }
    lv_obj_invalidate(widget->canvas);
}

static void refresh_widgets(struct k_work *work) {
    ARG_UNUSED(work);
    struct sharp_mip_raw_hid_state snapshot;
    char rows[SHARP_MIP_RAW_HID_STATUS_ROWS][MAX_COLS + 1];
    sharp_mip_raw_hid_get_snapshot(&snapshot);
    format_rows(rows, &snapshot);

    struct sharp_mip_raw_hid_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { render(widget, rows); }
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
    widget->canvas = NULL;
    widget->rendered = false;
    atomic_set(&has_widgets, !sys_slist_is_empty(&widgets));
}

int sharp_mip_raw_hid_status_init(struct sharp_mip_raw_hid_status *widget, lv_obj_t *parent) {
    if (widget == NULL || parent == NULL) {
        return -EINVAL;
    }
    if (widget->obj != NULL) {
        return -EALREADY;
    }

    lv_obj_t *obj = lv_obj_create(parent);
    if (obj == NULL) {
        return -ENOMEM;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, ROW_HEIGHT, SHARP_MIP_RAW_HID_STATUS_WIDTH);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *canvas = lv_canvas_create(obj);
    if (canvas == NULL) {
        lv_obj_del(obj);
        return -ENOMEM;
    }
    lv_obj_remove_style_all(canvas);
    lv_canvas_set_buffer(canvas, widget->pixels, SHARP_MIP_RAW_HID_STATUS_WIDTH, ROW_HEIGHT,
                         LV_IMG_CF_TRUE_COLOR);
    lv_img_set_pivot(canvas, 0, 0);
    lv_img_set_antialias(canvas, false);
    // Match the quarter-turn of the other widgets on the landscape-addressed panel.
    if (IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180)) {
        lv_obj_set_pos(canvas, 0, SHARP_MIP_RAW_HID_STATUS_WIDTH - 1);
        lv_img_set_angle(canvas, -900);
    } else {
        lv_obj_set_pos(canvas, ROW_HEIGHT - 1, 0);
        lv_img_set_angle(canvas, 900);
    }

    if (lv_obj_add_event_cb(obj, remove_widget, LV_EVENT_DELETE, widget) == NULL) {
        lv_obj_del(obj);
        return -ENOMEM;
    }

    widget->obj = obj;
    widget->canvas = canvas;
    widget->rendered = false;
    memset(widget->rows, 0, sizeof(widget->rows));

    sys_slist_append(&widgets, &widget->node);
    atomic_set(&has_widgets, true);
    refresh_widgets(NULL);
    return 0;
}

lv_obj_t *sharp_mip_raw_hid_status_obj(const struct sharp_mip_raw_hid_status *widget) {
    return widget ? widget->obj : NULL;
}
