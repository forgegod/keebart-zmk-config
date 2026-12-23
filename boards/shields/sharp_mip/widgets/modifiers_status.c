/*
 * Copyright (c) 2024 The ZMK Contributors
 * Copyright (c) 2024 Marcos Chow Castro
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>

#include <zephyr/kernel.h>
#include <dt-bindings/zmk/modifiers.h>
#include <zmk/display.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>

#include "modifiers_status.h"
#include "util.h"

#define ROW_HEIGHT SHARP_MIP_MODIFIERS_ROW_HEIGHT

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

static void draw_modifiers(lv_obj_t *canvas, zmk_mod_flags_t mods) {
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS_MAC_STYLE)
    static const char *const labels[] = {"S", "C", "O", "M"};
#else
    static const char *const labels[] = {"S", "C", "A", "G"};
#endif
    static const zmk_mod_flags_t masks[] = {MOD_LSFT, MOD_LCTL, MOD_LALT, MOD_LGUI};
    lv_draw_label_dsc_t label;
    init_label_dsc(&label, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_CENTER);
    lv_draw_rect_dsc_t badge;
    init_rect_dsc(&badge, LVGL_BACKGROUND);
    badge.border_color = LVGL_FOREGROUND;
    badge.border_width = 1;
    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    for (size_t i = 0; i < ARRAY_SIZE(labels); i++) {
        const lv_coord_t x = 1 + i * 17;
        const bool active = (mods & masks[i]) != 0;
        badge.bg_color = active ? (LVGL_FOREGROUND) : (LVGL_BACKGROUND);
        lv_canvas_draw_rect(canvas, x, 0, 16, ROW_HEIGHT, &badge);
        label.color = active ? (LVGL_BACKGROUND) : (LVGL_FOREGROUND);
        lv_canvas_draw_text(canvas, x, 2, 16, &label, labels[i]);
    }
}

static void modifiers_update(zmk_mod_flags_t mods) {
    struct zmk_widget_modifiers_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        if (widget->active != mods) {
            widget->active = mods;
            draw_modifiers(widget->canvas, mods);
        }
    }
}

static zmk_mod_flags_t modifiers_get_state(const zmk_event_t *event) {
    ARG_UNUSED(event);
    // Sample the held and sticky state after the HID listener processes the keycode.
    // Right modifiers mirror the order of the four left modifier bits.
    const zmk_mod_flags_t mods = zmk_hid_get_explicit_mods();
    return (mods | (mods >> 4)) & (MOD_LSFT | MOD_LCTL | MOD_LALT | MOD_LGUI);
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_modifiers_status, zmk_mod_flags_t, modifiers_update,
                            modifiers_get_state)
ZMK_SUBSCRIPTION(widget_modifiers_status, zmk_keycode_state_changed);

static void modifiers_deleted(lv_event_t *event) {
    struct zmk_widget_modifiers_status *widget = lv_event_get_user_data(event);
    sys_slist_find_and_remove(&widgets, &widget->node);
    widget->obj = NULL;
    widget->canvas = NULL;
}

int zmk_widget_modifiers_status_init(struct zmk_widget_modifiers_status *widget, lv_obj_t *parent) {
    lv_obj_t *obj = lv_obj_create(parent);
    if (!obj) {
        return -ENOMEM;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, ROW_HEIGHT, CANVAS_SIZE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *canvas = lv_canvas_create(obj);
    if (!canvas) {
        lv_obj_del(obj);
        return -ENOMEM;
    }
    lv_obj_remove_style_all(canvas);
    lv_canvas_set_buffer(canvas, widget->pixels, CANVAS_SIZE, ROW_HEIGHT, LV_IMG_CF_TRUE_COLOR);
    lv_img_set_pivot(canvas, 0, 0);
    lv_img_set_antialias(canvas, false);
    // Match the quarter-turn of the other widgets on the landscape-addressed panel.
    if (IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180)) {
        lv_obj_set_pos(canvas, 0, CANVAS_SIZE - 1);
        lv_img_set_angle(canvas, -900);
    } else {
        lv_obj_set_pos(canvas, ROW_HEIGHT - 1, 0);
        lv_img_set_angle(canvas, 900);
    }

    widget->obj = obj;
    widget->canvas = canvas;
    widget->active = UINT8_MAX;
    lv_obj_add_event_cb(obj, modifiers_deleted, LV_EVENT_DELETE, widget);
    sys_slist_append(&widgets, &widget->node);
    widget_modifiers_status_init();
    return 0;
}

lv_obj_t *zmk_widget_modifiers_status_obj(struct zmk_widget_modifiers_status *widget) {
    return widget->obj;
}
