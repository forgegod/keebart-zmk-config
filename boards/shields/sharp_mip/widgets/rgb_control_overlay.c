/* SPDX-License-Identifier: MIT */

#include <stdio.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <dt-bindings/zmk/rgb.h>
#include <zmk/behavior.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/rgb_underglow.h>

#include "rgb_control_overlay.h"
#include "draw.h"

#if IS_ENABLED(CONFIG_KEEBART_SPATIAL_RGB)
#include "slots.h"
#endif

#define PORTRAIT_WIDTH CANVAS_SIZE
#define PORTRAIT_HEIGHT 160
#define RGB_READ_DELAY_MS 15
#define RGB_PERCENT_MAX 100
#define RGB_HUE_RANGE 360
#define RGB_EFFECT_COUNT 4

BUILD_ASSERT(DT_NODE_EXISTS(DT_NODELABEL(rgb_ug)), "RGB overlay requires the rgb_ug node label");
BUILD_ASSERT(CONFIG_ZMK_RGB_UNDERGLOW_SAT_STEP <= 50, "RGB overlay requires SAT_STEP <= 50");
BUILD_ASSERT(CONFIG_ZMK_RGB_UNDERGLOW_BRT_STEP <= 50, "RGB overlay requires BRT_STEP <= 50");

struct rgb_state {
    bool on;
    int effect;
    int hue;
    int saturation;
    int brightness;
};

static lv_obj_t *overlay;
static lv_obj_t *canvas;
static lv_color_t pixels[PORTRAIT_WIDTH * PORTRAIT_HEIGHT];

/* The system queue samples RGB state. The display queue owns the LVGL objects. */
static K_MUTEX_DEFINE(overlay_lock);
static int64_t read_at;
static int64_t hide_at;
static struct rgb_state latest_state;
static bool redraw_pending;

static int recover_clamped(int up, int down, int step, int min, int max) {
    if (min == max) {
        return min;
    }

    /* With step at most half the range, one direction can always be reversed. */
    return up < max ? up - step : down + step;
}

static bool read_rgb_state(struct rgb_state *state) {
    if (zmk_rgb_underglow_get_state(&state->on) != 0) {
        return false;
    }

    state->effect = (zmk_rgb_underglow_calc_effect(1) + RGB_EFFECT_COUNT - 1) % RGB_EFFECT_COUNT;
    state->hue = (zmk_rgb_underglow_calc_hue(1).h + RGB_HUE_RANGE -
                  CONFIG_ZMK_RGB_UNDERGLOW_HUE_STEP) %
                 RGB_HUE_RANGE;
    state->saturation = recover_clamped(zmk_rgb_underglow_calc_sat(1).s,
                                        zmk_rgb_underglow_calc_sat(-1).s,
                                        CONFIG_ZMK_RGB_UNDERGLOW_SAT_STEP, 0, RGB_PERCENT_MAX);
    state->brightness = recover_clamped(zmk_rgb_underglow_calc_brt(1).b,
                                        zmk_rgb_underglow_calc_brt(-1).b,
                                        CONFIG_ZMK_RGB_UNDERGLOW_BRT_STEP, 0, RGB_PERCENT_MAX);
    return true;
}

static void draw_value(lv_coord_t y, const char *name, int value, int max, const char *unit) {
    lv_draw_label_dsc_t label;
    init_label_dsc(&label, LVGL_FOREGROUND, &lv_font_montserrat_14, LV_TEXT_ALIGN_LEFT);
    lv_canvas_draw_text(canvas, 4, y, 16, &label, name);

    char text[16];
    snprintf(text, sizeof(text), "%d%s", value, unit);
    label.align = LV_TEXT_ALIGN_RIGHT;
    lv_canvas_draw_text(canvas, 20, y, PORTRAIT_WIDTH - 24, &label, text);

    lv_draw_rect_dsc_t track;
    init_rect_dsc(&track, LVGL_BACKGROUND);
    track.border_color = LVGL_FOREGROUND;
    track.border_width = 1;
    const lv_coord_t width = PORTRAIT_WIDTH - 8;
    lv_canvas_draw_rect(canvas, 4, (lv_coord_t)(y + 19), width, 5, &track);

    lv_coord_t filled = (lv_coord_t)((width - 2) * value / max);
    if (filled > 0) {
        lv_draw_rect_dsc_t fill;
        init_rect_dsc(&fill, LVGL_FOREGROUND);
        lv_canvas_draw_rect(canvas, 5, (lv_coord_t)(y + 20), filled, 3, &fill);
    }
}

static void draw_overlay(const struct rgb_state *state) {
#if IS_ENABLED(CONFIG_KEEBART_SPATIAL_RGB)
    const char *effect_label = keebart_rgb_slot_label(state->effect);
#else
    static const char *const effects[RGB_EFFECT_COUNT] = {"SOLID", "BREATHE", "SPECTRUM", "SWIRL"};
    const char *effect_label = effects[state->effect];
#endif
    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    lv_draw_label_dsc_t label;
    init_label_dsc(&label, LVGL_FOREGROUND, &lv_font_montserrat_16, LV_TEXT_ALIGN_LEFT);
    lv_canvas_draw_text(canvas, 2, 5, 37, &label, "RGB");

    lv_draw_rect_dsc_t fill;
    init_rect_dsc(&fill, LVGL_FOREGROUND);
    lv_canvas_draw_rect(canvas, 39, 6, 25, 16, &fill);
    init_label_dsc(&label, LVGL_BACKGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_CENTER);
    lv_canvas_draw_text(canvas, 39, 10, 25, &label, state->on ? "ON" : "OFF");
    lv_canvas_draw_rect(canvas, 4, 27, PORTRAIT_WIDTH - 8, 1, &fill);

    label.color = LVGL_FOREGROUND;
    lv_canvas_draw_text(canvas, 0, 35, PORTRAIT_WIDTH, &label, effect_label);
    char index[] = {(char)('1' + state->effect), '/', '4', '\0'};
    lv_canvas_draw_text(canvas, 0, 48, PORTRAIT_WIDTH, &label, index);
    lv_canvas_draw_rect(canvas, 4, 61, PORTRAIT_WIDTH - 8, 1, &fill);

    draw_value(70, "H", state->hue, RGB_HUE_RANGE - 1, "\xC2\xB0");
    draw_value(99, "S", state->saturation, RGB_PERCENT_MAX, "%");
    draw_value(128, "B", state->brightness, RGB_PERCENT_MAX, "%");
}

static void update_display(struct k_work *work) {
    k_mutex_lock(&overlay_lock, K_FOREVER);
    int64_t remaining = hide_at - k_uptime_get();
    if (remaining <= 0) {
        redraw_pending = false;
        lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
        k_mutex_unlock(&overlay_lock);
        return;
    }

    bool redraw = redraw_pending;
    struct rgb_state state = latest_state;
    redraw_pending = false;
    k_work_reschedule_for_queue(zmk_display_work_q(), k_work_delayable_from_work(work),
                                K_MSEC(remaining));
    k_mutex_unlock(&overlay_lock);

    if (redraw) {
        draw_overlay(&state);
        lv_obj_clear_flag(overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

static K_WORK_DELAYABLE_DEFINE(display_work, update_display);

static void sample_rgb(struct k_work *work) {
    k_mutex_lock(&overlay_lock, K_FOREVER);
    int64_t now = k_uptime_get();
    if (now < read_at) {
        /* Rescheduling cannot remove work already queued by an earlier press. */
        k_work_reschedule(k_work_delayable_from_work(work), K_MSEC(read_at - now));
    } else if (now < hide_at && read_rgb_state(&latest_state)) {
        redraw_pending = true;
        k_work_reschedule_for_queue(zmk_display_work_q(), &display_work, K_NO_WAIT);
    }
    k_mutex_unlock(&overlay_lock);
}

static K_WORK_DELAYABLE_DEFINE(sample_work, sample_rgb);

static bool is_rgb_adjustment(const struct zmk_behavior_binding *binding) {
#if DT_NODE_EXISTS(DT_NODELABEL(rgb_ug))
    if (strcmp(binding->behavior_dev, DEVICE_DT_NAME(DT_NODELABEL(rgb_ug))) != 0) {
        return false;
    }

    switch (binding->param1) {
    case RGB_EFF_CMD:
    case RGB_EFR_CMD:
    case RGB_HUI_CMD:
    case RGB_HUD_CMD:
    case RGB_SAI_CMD:
    case RGB_SAD_CMD:
    case RGB_BRI_CMD:
    case RGB_BRD_CMD:
        return true;
    default:
        return false;
    }
#else
    (void)binding;
    return false;
#endif
}

static bool position_adjusts_rgb(uint8_t position) {
    for (int index = zmk_keymap_highest_layer_active(); index >= 0; index--) {
        zmk_keymap_layer_id_t layer = zmk_keymap_layer_index_to_id((zmk_keymap_layer_index_t)index);
        if (layer == ZMK_KEYMAP_LAYER_ID_INVAL || !zmk_keymap_layer_active(layer)) {
            continue;
        }

        const struct zmk_behavior_binding *binding =
            zmk_keymap_get_layer_binding_at_idx(layer, position);
        if (binding == NULL || binding->behavior_dev == NULL) {
            return false;
        }

#if DT_NODE_EXISTS(DT_NODELABEL(trans))
        if (strcmp(binding->behavior_dev, DEVICE_DT_NAME(DT_NODELABEL(trans))) == 0) {
            if (layer != zmk_keymap_layer_default()) {
                continue;
            }
            return false;
        }
#endif
        return is_rgb_adjustment(binding);
    }
    return false;
}

static int position_listener(const zmk_event_t *event) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(event);
    if (ev == NULL || !ev->state || ev->position > UINT8_MAX ||
        !position_adjusts_rgb((uint8_t)ev->position)) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    k_mutex_lock(&overlay_lock, K_FOREVER);
    if (overlay != NULL) {
        int64_t now = k_uptime_get();
        read_at = now + RGB_READ_DELAY_MS;
        hide_at = now + CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY_TIMEOUT_MS;
        redraw_pending = false;
        k_work_reschedule(&sample_work, K_MSEC(RGB_READ_DELAY_MS));
    }
    k_mutex_unlock(&overlay_lock);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sharp_mip_rgb_control_overlay, position_listener);
ZMK_SUBSCRIPTION(sharp_mip_rgb_control_overlay, zmk_position_state_changed);

void sharp_mip_rgb_control_overlay_init(lv_obj_t *screen) {
    lv_obj_t *container = lv_obj_create(screen);
    lv_obj_remove_style_all(container);
    lv_obj_set_size(container, PORTRAIT_HEIGHT, PORTRAIT_WIDTH);
    lv_obj_align(container, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(container, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(container, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(container, LV_OBJ_FLAG_HIDDEN);

    canvas = lv_canvas_create(container);
    lv_obj_remove_style_all(canvas);
    lv_canvas_set_buffer(canvas, pixels, PORTRAIT_WIDTH, PORTRAIT_HEIGHT, LV_IMG_CF_TRUE_COLOR);
    lv_img_set_pivot(canvas, 0, 0);
    lv_img_set_antialias(canvas, false);
    /* Match the status canvases on the landscape-addressed panel. */
#if IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180)
    lv_obj_set_pos(canvas, 0, PORTRAIT_WIDTH - 1);
    lv_img_set_angle(canvas, -900);
#else
    lv_obj_set_pos(canvas, PORTRAIT_HEIGHT - 1, 0);
    lv_img_set_angle(canvas, 900);
#endif

    k_mutex_lock(&overlay_lock, K_FOREVER);
    overlay = container;
    k_mutex_unlock(&overlay_lock);
}
