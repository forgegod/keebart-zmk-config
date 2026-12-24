/* SPDX-License-Identifier: MIT */

#include "portrait.h"

enum {
    LAYER_HEIGHT = 64,
    BATTERY_HEIGHT = 49,
    LINK_HEIGHT = PORTRAIT_HEIGHT - LAYER_HEIGHT - BATTERY_HEIGHT,
};

BUILD_ASSERT(LAYER_HEIGHT <= CANVAS_SIZE && BATTERY_HEIGHT <= CANVAS_SIZE &&
             LINK_HEIGHT <= CANVAS_SIZE);

static struct portrait_band bands[PORTRAIT_BAND_COUNT];
static struct portrait_status shown;
static bool mounted;
static bool drawn;

static void draw_layer(const char *layer) {
    const struct portrait_band *band = &bands[0];

    portrait_clear(band);
    if (IS_ENABLED(CONFIG_SHARP_MIP_BOLD_TYPE_DITHER_BG)) {
        // Generate the 4x4 Bayer rank from coordinate bits.
        for (int y = 0; y < band->height; y++) {
            int threshold = y < 16 ? 6 : 3;
            for (int x = 0; x < PORTRAIT_WIDTH; x++) {
                int xy = x ^ y;
                int rank = (xy & 1) * 8 + (y & 1) * 4 + (xy & 2) + (y >> 1 & 1);
                if (rank < threshold) {
                    portrait_pixel(band, x, y, LVGL_FOREGROUND);
                }
            }
        }
    }

    portrait_fill(band, 2, 9, 64, 52, LVGL_FOREGROUND);
    portrait_text(band, PORTRAIT_CENTER, 13, 60, &lv_font_unscii_8, "LAYER", 1, LVGL_BACKGROUND);
    // Widen the 1-bit glyph strokes by one pixel inside the reverse-color field.
    portrait_layer(band, PORTRAIT_CENTER, 22, 56, &lv_font_montserrat_16, layer, LVGL_BACKGROUND);
    portrait_layer(band, PORTRAIT_CENTER + 1, 22, 56, &lv_font_montserrat_16, layer,
                   LVGL_BACKGROUND);
    lv_obj_invalidate(band->canvas);
}

static void draw_battery_status(const struct portrait_status *state) {
    const struct portrait_band *band = &bands[1];
    char battery[5];

    portrait_clear(band);
    portrait_frame(band, 3, 5, 62, 42);
    portrait_percentage(battery, state->battery);
    portrait_text(band, PORTRAIT_CENTER, 9, 52, &lv_font_montserrat_14, battery, 1, LVGL_FOREGROUND);
    portrait_battery(band, 13, 30, 32, 9, state->battery);
    if (state->charging) {
        portrait_text(band, 55, 30, 8, &lv_font_unscii_8, "+", 1, LVGL_FOREGROUND);
    }
    lv_obj_invalidate(band->canvas);
}

static void draw_link(const struct portrait_status *state) {
    const struct portrait_band *band = &bands[2];
    char transport[7];

    portrait_clear(band);
    portrait_frame(band, 3, 3, 62, 35);
    portrait_transport(transport, state);
    portrait_text(band, 29, 11, 48, &lv_font_montserrat_16, transport, 1, LVGL_FOREGROUND);
    portrait_link_dot(band, 53, 18, state->linked);
    lv_obj_invalidate(band->canvas);
}

static void update_status(struct portrait_status state) {
    if (!mounted) {
        return;
    }
    if (!drawn || strcmp(shown.layer, state.layer) != 0) {
        draw_layer(state.layer);
    }
    if (!drawn || portrait_battery_changed(&shown, &state)) {
        draw_battery_status(&state);
    }
    if (!drawn || portrait_link_changed(&shown, &state)) {
        draw_link(&state);
    }
    shown = state;
    drawn = true;
}

PORTRAIT_STATUS_LISTENER(bold_type_status, update_status)

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
int sharp_mip_style_bold_type_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#else
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#endif
    const int heights[] = {LAYER_HEIGHT, BATTERY_HEIGHT, LINK_HEIGHT};
    int rc = portrait_mount(widget, parent, bands, heights);
    if (rc) {
        return rc;
    }

    lv_obj_add_event_cb(widget->obj, portrait_unmount, LV_EVENT_DELETE, &mounted);
    mounted = true;
    drawn = false;
    bold_type_status_init();
    return 0;
}

#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
#endif
