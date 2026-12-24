/* SPDX-License-Identifier: MIT */

#include "portrait.h"

#include <zmk/wpm.h>

LV_FONT_DECLARE(pixel_operator_mono)

enum {
    STATUS_HEIGHT = 38,
    GAUGE_HEIGHT = 68,
    LAYER_HEIGHT = PORTRAIT_HEIGHT - STATUS_HEIGHT - GAUGE_HEIGHT,
    WPM_FULL_SCALE = 120,
    WPM_SAMPLES = 19,
};

BUILD_ASSERT(STATUS_HEIGHT <= CANVAS_SIZE && GAUGE_HEIGHT <= CANVAS_SIZE &&
             LAYER_HEIGHT <= CANVAS_SIZE);

// The custom status screen owns one persistent status widget.
static struct portrait_band bands[PORTRAIT_BAND_COUNT];
static struct portrait_status shown;
static bool mounted;
static bool drawn;
static uint8_t history[WPM_SAMPLES];
static uint8_t next_sample;

static void draw_status(const struct portrait_status *state) {
    const struct portrait_band *band = &bands[0];
    const lv_font_t *font = &pixel_operator_mono;
    char battery[5];
    char transport[7];

    portrait_clear(band);
    portrait_percentage(battery, state->battery);
    portrait_transport(transport, state);
    portrait_text(band, 18, 4, 34, font, battery, 1, LVGL_FOREGROUND);
    portrait_text(band, 50, 4, 32, font, transport, 1, LVGL_FOREGROUND);
    portrait_battery(band, 5, 21, 21, 9, state->battery);
    if (state->charging) {
        portrait_text(band, 34, 18, 8, font, "+", 1, LVGL_FOREGROUND);
    }
    portrait_link_dot(band, 48, 23, state->linked);
    portrait_fill(band, 4, 36, 60, 1, LVGL_FOREGROUND);
    lv_obj_invalidate(band->canvas);
}

static int spark_y(int wpm) { return 61 - MIN(wpm, WPM_FULL_SCALE) * 19 / WPM_FULL_SCALE; }

static void draw_wpm(uint8_t wpm) {
    const struct portrait_band *band = &bands[1];
    const lv_font_t *font = &pixel_operator_mono;
    char number[4];

    portrait_clear(band);
    snprintf(number, sizeof(number), "%u", (unsigned)wpm);
    portrait_text(band, PORTRAIT_CENTER, 0, 60, font, number, 2, LVGL_FOREGROUND);
    portrait_text(band, PORTRAIT_CENTER, 23, 60, font, "WPM", 1, LVGL_FOREGROUND);

    // The bar and sparkline use the same fixed scale. Keep the readout exact above the scale.
    portrait_frame(band, 5, 37, 58, 5);
    int fill = (54 * MIN(wpm, WPM_FULL_SCALE) + WPM_FULL_SCALE / 2) / WPM_FULL_SCALE;
    portrait_fill(band, 7, 39, fill, 1, LVGL_FOREGROUND);

    int previous = spark_y(history[next_sample]);
    portrait_pixel(band, 7, previous, LVGL_FOREGROUND);
    for (int i = 1; i < WPM_SAMPLES; i++) {
        int target = spark_y(history[(next_sample + i) % WPM_SAMPLES]);
        int start = previous;
        for (int step = 1; step <= 3; step++) {
            int y = start + (target - start) * step / 3;
            portrait_fill(band, 4 + 3 * i + step, MIN(previous, y), 1,
                          MAX(previous, y) - MIN(previous, y) + 1, LVGL_FOREGROUND);
            previous = y;
        }
    }
    portrait_fill(band, 5, 64, 58, 1, LVGL_FOREGROUND);
    lv_obj_invalidate(band->canvas);
}

static void draw_layer(const char *layer) {
    const struct portrait_band *band = &bands[2];
    const lv_font_t *font = &pixel_operator_mono;

    portrait_clear(band);
    portrait_text(band, PORTRAIT_CENTER, 6, 60, font, "LAYER", 1, LVGL_FOREGROUND);
    portrait_frame(band, 1, 21, 66, 31);
    portrait_layer(band, PORTRAIT_CENTER, 23, 64, font, layer, LVGL_FOREGROUND);
    lv_obj_invalidate(band->canvas);
}

static void update_status(struct portrait_status state) {
    if (!mounted) {
        return;
    }
    if (!drawn || portrait_battery_changed(&shown, &state) ||
        portrait_link_changed(&shown, &state)) {
        draw_status(&state);
    }
    if (!drawn || strcmp(shown.layer, state.layer) != 0) {
        draw_layer(state.layer);
    }
    shown = state;
    drawn = true;
}

PORTRAIT_STATUS_LISTENER(wpm_gauge_status, update_status)

static void sample_wpm(lv_timer_t *timer) {
    ARG_UNUSED(timer);
    int value = zmk_wpm_get_state();
    uint8_t wpm = CLAMP(value, 0, UINT8_MAX);
    bool changed = false;
    for (size_t i = 0; i < ARRAY_SIZE(history); i++) {
        changed |= history[i] != wpm;
    }

    history[next_sample] = wpm;
    next_sample = (next_sample + 1) % WPM_SAMPLES;
    if (changed) {
        draw_wpm(wpm);
    }
}

static void delete_status(lv_event_t *event) {
    mounted = false;
    lv_timer_t *timer = lv_event_get_user_data(event);
    if (timer) {
        lv_timer_del(timer);
    }
}

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
int sharp_mip_style_wpm_gauge_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#else
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#endif
    const int heights[] = {STATUS_HEIGHT, GAUGE_HEIGHT, LAYER_HEIGHT};
    int rc = portrait_mount(widget, parent, bands, heights);
    if (rc) {
        return rc;
    }

    memset(history, 0, sizeof(history));
    next_sample = 0;
    int value = zmk_wpm_get_state();
    uint8_t wpm = CLAMP(value, 0, UINT8_MAX);
    history[next_sample++] = wpm;
    draw_wpm(wpm);

    lv_timer_t *timer = lv_timer_create(sample_wpm, 1000, NULL);
    lv_obj_add_event_cb(widget->obj, delete_status, LV_EVENT_DELETE, timer);
    mounted = true;
    drawn = false;
    wpm_gauge_status_init();
    return timer ? 0 : -ENOMEM;
}

#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
#endif
