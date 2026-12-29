/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include "status.h"
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/usb.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>
#include <zmk/wpm.h>

#define STATUS_HAS_ADDONS (IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS) ||                         \
                           IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_HID_INDICATORS) ||                    \
                           IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID))

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS)
#include "modifiers_status.h"
static struct zmk_widget_modifiers_status modifiers_widget;
#define MODIFIERS_HEIGHT SHARP_MIP_MODIFIERS_ROW_HEIGHT
#else
#define MODIFIERS_HEIGHT 0
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_HID_INDICATORS)
#include "hid_indicators_status.h"
static struct zmk_widget_hid_indicators_status hid_indicators_widget;
#define HID_INDICATORS_HEIGHT SHARP_MIP_HID_INDICATORS_ROW_HEIGHT
#else
#define HID_INDICATORS_HEIGHT 0
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID)
#include "raw_hid_status.h"
static struct sharp_mip_raw_hid_status raw_hid_widget;
#define RAW_HID_HEIGHT SHARP_MIP_RAW_HID_STATUS_HEIGHT
#else
#define RAW_HID_HEIGHT 0
#endif

#define STATUS_WIDTH 160 // Panel coordinates (landscape addressed).
#define ADDON_HEIGHT (MODIFIERS_HEIGHT + HID_INDICATORS_HEIGHT + RAW_HID_HEIGHT)
#define PROFILE_HEIGHT (CANVAS_SIZE - ADDON_HEIGHT)

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct output_status_state {
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
};

struct layer_status_state {
    zmk_keymap_layer_index_t index;
    const char *label;
};

struct wpm_status_state {
    uint8_t wpm;
};

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT)
LV_IMG_DECLARE(bongo_cat_idle);
LV_IMG_DECLARE(bongo_cat_left);
LV_IMG_DECLARE(bongo_cat_right);
LV_IMG_DECLARE(bongo_cat_fast);

#define BONGO_FAST_WPM 60

static lv_timer_t *bongo_timer;
// Four beats per cycle. Slower typing skips the two double strikes.
static uint8_t bongo_beat;

static const lv_img_dsc_t *bongo_frame(uint8_t wpm) {
    if (!wpm) {
        return &bongo_cat_idle;
    }
    if (wpm >= BONGO_FAST_WPM && (bongo_beat & 1)) {
        return &bongo_cat_fast;
    }
    return (bongo_beat & 2) ? &bongo_cat_right : &bongo_cat_left;
}
#endif

static void draw_top(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
    lv_draw_label_dsc_t label_dsc_wpm;
    init_label_dsc(&label_dsc_wpm, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_RIGHT);
    lv_draw_rect_dsc_t rect_black_dsc;
    init_rect_dsc(&rect_black_dsc, LVGL_BACKGROUND);
#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT)
    lv_draw_rect_dsc_t rect_white_dsc;
    init_rect_dsc(&rect_white_dsc, LVGL_FOREGROUND);
#endif
    lv_draw_line_dsc_t line_dsc;
    init_line_dsc(&line_dsc, LVGL_FOREGROUND, 1);

    // Fill background
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &rect_black_dsc);

    // Draw battery
    draw_battery(canvas, state);

    // Draw output status
    char output_text[10] = {};

    switch (state->selected_endpoint.transport) {
    case ZMK_TRANSPORT_USB:
        strcat(output_text, LV_SYMBOL_USB);
        break;
    case ZMK_TRANSPORT_BLE:
        if (state->active_profile_bonded) {
            if (state->active_profile_connected) {
                strcat(output_text, LV_SYMBOL_WIFI);
            } else {
                strcat(output_text, LV_SYMBOL_CLOSE);
            }
        } else {
            strcat(output_text, LV_SYMBOL_SETTINGS);
        }
        break;
    }

    lv_canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &label_dsc, output_text);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT)
    // Keep the ten-sample WPM history and number below the sprite.
    lv_draw_img_dsc_t image;
    lv_draw_img_dsc_init(&image);
    lv_canvas_draw_img(canvas, 0, 18, bongo_frame(state->wpm[9]), &image);
    const int text_y = 59, chart_bottom = 66, chart_range = 7, chart_step = 4;
#else
    lv_canvas_draw_rect(canvas, 0, 21, 68, 42, &rect_white_dsc);
    lv_canvas_draw_rect(canvas, 1, 22, 66, 40, &rect_black_dsc);
    const int text_y = 52, chart_bottom = 60, chart_range = 36, chart_step = 7;
#endif

    char wpm_text[6] = {};
    snprintf(wpm_text, sizeof(wpm_text), "%d", state->wpm[9]);
    lv_canvas_draw_text(canvas, 42, text_y, 24, &label_dsc_wpm, wpm_text);

    int max = 0;
    int min = 256;

    for (int i = 0; i < 10; i++) {
        if (state->wpm[i] > max) {
            max = state->wpm[i];
        }
        if (state->wpm[i] < min) {
            min = state->wpm[i];
        }
    }

    int range = max - min;
    if (range == 0) {
        range = 1;
    }

    lv_point_t points[10];
    for (int i = 0; i < 10; i++) {
        points[i].x = 2 + i * chart_step;
        points[i].y = chart_bottom - (state->wpm[i] - min) * chart_range / range;
    }
    lv_canvas_draw_line(canvas, points, 10, &line_dsc);

    // Rotate canvas
    rotate_canvas(canvas, cbuf);
}

static void draw_middle(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 1);

#if STATUS_HAS_ADDONS
    canvas = lv_obj_get_child(canvas, 0);
#endif

    lv_draw_rect_dsc_t rect_black_dsc;
    init_rect_dsc(&rect_black_dsc, LVGL_BACKGROUND);

    // Fill background
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &rect_black_dsc);

#if STATUS_HAS_ADDONS && (PROFILE_HEIGHT < 44)
    lv_draw_rect_dsc_t badge_dsc;
    init_rect_dsc(&badge_dsc, LVGL_BACKGROUND);
    badge_dsc.border_color = LVGL_FOREGROUND;
    badge_dsc.border_width = 1;
    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_CENTER);

    const lv_coord_t y = (PROFILE_HEIGHT - 12) / 2;
    for (int i = 0; i < 5; i++) {
        const bool selected = i == state->active_profile_index;
        const lv_coord_t x = 2 + i * 13;
        badge_dsc.bg_color = selected ? LVGL_FOREGROUND : LVGL_BACKGROUND;
        lv_canvas_draw_rect(canvas, x, y, 12, 12, &badge_dsc);
        label_dsc.color = selected ? LVGL_BACKGROUND : LVGL_FOREGROUND;
        char label[2];
        snprintf(label, sizeof(label), "%d", i + 1);
        lv_canvas_draw_text(canvas, x, y + 2, 12, &label_dsc, label);
    }
#else
#if STATUS_HAS_ADDONS
    const int radius = 10;
    const int fill_radius = 7;
    const int label_offset = 8;
    const lv_font_t *font = &lv_font_montserrat_14;
    const lv_point_t circles[] = {
        {12, PROFILE_HEIGHT / 2 - 11}, {34, PROFILE_HEIGHT / 2 - 11},
        {56, PROFILE_HEIGHT / 2 - 11}, {23, PROFILE_HEIGHT / 2 + 11},
        {45, PROFILE_HEIGHT / 2 + 11},
    };
#else
    const int radius = 13;
    const int fill_radius = 9;
    const int label_offset = 10;
    const lv_font_t *font = &lv_font_montserrat_18;
    const lv_point_t circles[] = {
        {13, 13}, {55, 13}, {34, 34}, {13, 55}, {55, 55},
    };
#endif

    lv_draw_arc_dsc_t arc_dsc;
    init_arc_dsc(&arc_dsc, LVGL_FOREGROUND, 2);
    lv_draw_arc_dsc_t arc_dsc_filled;
    init_arc_dsc(&arc_dsc_filled, LVGL_FOREGROUND, fill_radius);
    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, font, LV_TEXT_ALIGN_CENTER);
    lv_draw_label_dsc_t label_dsc_black;
    init_label_dsc(&label_dsc_black, LVGL_BACKGROUND, font, LV_TEXT_ALIGN_CENTER);

    for (int i = 0; i < 5; i++) {
        bool selected = i == state->active_profile_index;

        lv_canvas_draw_arc(canvas, circles[i].x, circles[i].y, radius, 0, 360, &arc_dsc);

        if (selected) {
            lv_canvas_draw_arc(canvas, circles[i].x, circles[i].y, fill_radius, 0, 359,
                               &arc_dsc_filled);
        }

        char label[2];
        snprintf(label, sizeof(label), "%d", i + 1);
        lv_canvas_draw_text(canvas, circles[i].x - 8, circles[i].y - label_offset, 16,
                            (selected ? &label_dsc_black : &label_dsc), label);
    }
#endif

    // Rotate canvas
    rotate_canvas(canvas, cbuf);
}

static void draw_bottom(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 2);

    lv_draw_rect_dsc_t rect_black_dsc;
    init_rect_dsc(&rect_black_dsc, LVGL_BACKGROUND);
    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);

    // Fill background
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &rect_black_dsc);

    // Draw layer
    if (state->layer_label == NULL || strlen(state->layer_label) == 0) {
        char text[10] = {};

        sprintf(text, "LAYER %i", state->layer_index);

        lv_canvas_draw_text(canvas, 0, 5, 68, &label_dsc, text);
    } else {
        lv_canvas_draw_text(canvas, 0, 5, 68, &label_dsc, state->layer_label);
    }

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
    const struct zmk_battery_state_changed *ev = eh ? as_zmk_battery_state_changed(eh) : NULL;

    return (struct battery_status_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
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

static void set_output_status(struct zmk_widget_status *widget,
                              const struct output_status_state *state) {
    widget->state.selected_endpoint = state->selected_endpoint;
    widget->state.active_profile_index = state->active_profile_index;
    widget->state.active_profile_connected = state->active_profile_connected;
    widget->state.active_profile_bonded = state->active_profile_bonded;

    draw_top(widget->obj, widget->cbuf, &widget->state);
    draw_middle(widget->obj, widget->cbuf2, &widget->state);
}

static void output_status_update_cb(struct output_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_output_status(widget, &state); }
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh) {
    return (struct output_status_state){
        .selected_endpoint = zmk_endpoints_selected(),
        .active_profile_index = zmk_ble_active_profile_index(),
        .active_profile_connected = zmk_ble_active_profile_is_connected(),
        .active_profile_bonded = !zmk_ble_active_profile_is_open(),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);
#endif
#if defined(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif

static void set_layer_status(struct zmk_widget_status *widget, struct layer_status_state state) {
    widget->state.layer_index = state.index;
    widget->state.layer_label = state.label;

    draw_bottom(widget->obj, widget->cbuf3, &widget->state);
}

static void layer_status_update_cb(struct layer_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer_status(widget, state); }
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh) {
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index, .label = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index))};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)

ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT)
// ZMK only reports changes in WPM. Keep drumming between events at a steady speed.
static void bongo_tick(lv_timer_t *timer) {
    struct zmk_widget_status *widget = timer->user_data;
    bongo_beat += widget->state.wpm[9] >= BONGO_FAST_WPM ? 1 : 2;
    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void stop_bongo(void) {
    if (bongo_timer) {
        lv_timer_del(bongo_timer);
        bongo_timer = NULL;
    }
    bongo_beat = 0;
}
#endif

static void set_wpm_status(struct zmk_widget_status *widget, struct wpm_status_state state) {
    for (int i = 0; i < 9; i++) {
        widget->state.wpm[i] = widget->state.wpm[i + 1];
    }
    widget->state.wpm[9] = state.wpm;

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT)
    if (!state.wpm) {
        stop_bongo();
    } else {
        uint32_t period = state.wpm >= BONGO_FAST_WPM ? 150 : 300;
        if (bongo_timer) {
            lv_timer_set_period(bongo_timer, period);
        } else {
            bongo_timer = lv_timer_create(bongo_tick, period, widget);
        }
    }
#endif

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void wpm_status_update_cb(struct wpm_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_wpm_status(widget, state); }
}

static struct wpm_status_state wpm_status_get_state(const zmk_event_t *eh) {
    return (struct wpm_status_state){.wpm = zmk_wpm_get_state()};
};

ZMK_DISPLAY_WIDGET_LISTENER(widget_wpm_status, struct wpm_status_state, wpm_status_update_cb,
                            wpm_status_get_state)
ZMK_SUBSCRIPTION(widget_wpm_status, zmk_wpm_state_changed);

#ifdef CONFIG_SHARP_MIP_ROTATE_180 // sets positions for default and flipped canvases
static int top_pos = 0;
static int bottom_pos = 136;
#else
static int top_pos = 92;
static int bottom_pos = -44;
#endif

#if STATUS_HAS_ADDONS
static void align_addon_row(lv_obj_t *obj, lv_coord_t y, lv_coord_t height) {
    const lv_coord_t x = IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180) ? y : STATUS_WIDTH - y - height;
    lv_obj_align(obj, LV_ALIGN_TOP_LEFT, x, 0);
}
#endif

static void status_deleted(lv_event_t *event) {
    struct zmk_widget_status *widget = lv_event_get_user_data(event);
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT)
    stop_bongo();
#endif
    sys_slist_find_and_remove(&widgets, &widget->node);
    widget->obj = NULL;
}

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
int sharp_mip_style_default_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#else
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#endif
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, STATUS_WIDTH, CANVAS_SIZE);
    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_LEFT, top_pos, 0);
    lv_canvas_set_buffer(top, widget->cbuf, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);
#if STATUS_HAS_ADDONS
    // Clip the unused end of the square profile canvas before placing the add-on rows.
    lv_obj_t *profile_clip = lv_obj_create(widget->obj);
    lv_obj_remove_style_all(profile_clip);
    lv_obj_set_size(profile_clip, PROFILE_HEIGHT, CANVAS_SIZE);
    lv_obj_clear_flag(profile_clip, LV_OBJ_FLAG_SCROLLABLE);
    align_addon_row(profile_clip, CANVAS_SIZE, PROFILE_HEIGHT);
    lv_obj_t *middle = lv_canvas_create(profile_clip);
    lv_obj_align(middle, LV_ALIGN_TOP_LEFT,
                 IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180) ? 0 : -ADDON_HEIGHT, 0);
#else
    const int middle_pos = IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180) ? 68 : 24;
    lv_obj_t *middle = lv_canvas_create(widget->obj);
    lv_obj_align(middle, LV_ALIGN_TOP_LEFT, middle_pos, 0);
#endif
    lv_canvas_set_buffer(middle, widget->cbuf2, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);
    lv_obj_t *bottom = lv_canvas_create(widget->obj);
    lv_obj_align(bottom, LV_ALIGN_TOP_LEFT, bottom_pos, 0);
    lv_canvas_set_buffer(bottom, widget->cbuf3, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS)
    if (zmk_widget_modifiers_status_init(&modifiers_widget, widget->obj) == 0) {
        align_addon_row(zmk_widget_modifiers_status_obj(&modifiers_widget),
                        CANVAS_SIZE + PROFILE_HEIGHT, MODIFIERS_HEIGHT);
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_HID_INDICATORS)
    if (zmk_widget_hid_indicators_status_init(&hid_indicators_widget, widget->obj) == 0) {
        align_addon_row(zmk_widget_hid_indicators_status_obj(&hid_indicators_widget),
                        CANVAS_SIZE + PROFILE_HEIGHT + MODIFIERS_HEIGHT, HID_INDICATORS_HEIGHT);
    }
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID)
    if (sharp_mip_raw_hid_status_init(&raw_hid_widget, widget->obj) == 0) {
        align_addon_row(sharp_mip_raw_hid_status_obj(&raw_hid_widget),
                        CANVAS_SIZE + PROFILE_HEIGHT + MODIFIERS_HEIGHT + HID_INDICATORS_HEIGHT,
                        RAW_HID_HEIGHT);
    }
#endif

    lv_obj_add_event_cb(widget->obj, status_deleted, LV_EVENT_DELETE, widget);
    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_output_status_init();
    widget_layer_status_init();
    widget_wpm_status_init();

    return 0;
}

#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
#endif
