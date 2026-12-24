/* SPDX-License-Identifier: MIT */

#include "portrait.h"

LV_FONT_DECLARE(pixel_operator_mono_bold)

enum {
    LINK_HEIGHT = 28,
    BATTERY_HEIGHT = 66,
    LAYER_HEIGHT = PORTRAIT_HEIGHT - LINK_HEIGHT - BATTERY_HEIGHT,
};

BUILD_ASSERT(LINK_HEIGHT <= CANVAS_SIZE && BATTERY_HEIGHT <= CANVAS_SIZE &&
             LAYER_HEIGHT <= CANVAS_SIZE);

static struct portrait_band bands[PORTRAIT_BAND_COUNT];
static struct portrait_status shown;
static bool mounted;
static bool drawn;

static void draw_link(const struct portrait_status *state) {
    const struct portrait_band *band = &bands[0];
    char transport[7];

    portrait_clear(band);
    portrait_transport(transport, state);
    portrait_text(band, 29, 8, 48, &pixel_operator_mono_bold, transport, 1, LVGL_FOREGROUND);
    portrait_link_dot(band, 54, 13, state->linked);
    lv_obj_invalidate(band->canvas);
}

static void draw_battery_status(const struct portrait_status *state) {
    const struct portrait_band *band = &bands[1];
    const lv_font_t *font = &pixel_operator_mono_bold;
    char battery[5];

    portrait_clear(band);
    portrait_battery(band, 6, 4, 53, 24, state->battery);
    portrait_percentage(battery, state->battery);
    portrait_text(band, PORTRAIT_CENTER, 30, PORTRAIT_WIDTH, font, battery, 2, LVGL_FOREGROUND);
    if (state->charging) {
        portrait_text(band, PORTRAIT_CENTER, 53, 64, font, "+ CHG", 1, LVGL_FOREGROUND);
    }
    lv_obj_invalidate(band->canvas);
}

static void draw_layer(const char *layer) {
    const struct portrait_band *band = &bands[2];
    const lv_font_t *font = &pixel_operator_mono_bold;

    portrait_clear(band);
    if (*layer) {
        portrait_fill(band, 11, 12, 46, 1, LVGL_FOREGROUND);
        portrait_layer(band, PORTRAIT_CENTER, strlen(layer) > 8 ? 24 : 30, 64, font, layer,
                       LVGL_FOREGROUND);
    }
    lv_obj_invalidate(band->canvas);
}

static void update_status(struct portrait_status state) {
    if (!mounted) {
        return;
    }
    if (!drawn || portrait_link_changed(&shown, &state)) {
        draw_link(&state);
    }
    if (!drawn || portrait_battery_changed(&shown, &state)) {
        draw_battery_status(&state);
    }
    if (!drawn || strcmp(shown.layer, state.layer) != 0) {
        draw_layer(state.layer);
    }
    shown = state;
    drawn = true;
}

PORTRAIT_STATUS_LISTENER(battery_minimal_status, update_status)

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
int sharp_mip_style_battery_minimal_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#else
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#endif
    const int heights[] = {LINK_HEIGHT, BATTERY_HEIGHT, LAYER_HEIGHT};
    int rc = portrait_mount(widget, parent, bands, heights);
    if (rc) {
        return rc;
    }

    lv_obj_add_event_cb(widget->obj, portrait_unmount, LV_EVENT_DELETE, &mounted);
    mounted = true;
    drawn = false;
    battery_minimal_status_init();
    return 0;
}

#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
#endif
