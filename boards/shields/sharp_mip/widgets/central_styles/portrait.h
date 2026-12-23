/* SPDX-License-Identifier: MIT */

#pragma once

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../status.h"

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
#include <zmk/battery.h>
#include <zmk/events/battery_state_changed.h>
#endif

#if IS_ENABLED(CONFIG_ZMK_BLE)
#include <zmk/events/ble_active_profile_changed.h>
#endif

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#endif

enum {
    PORTRAIT_WIDTH = CANVAS_SIZE,
    PORTRAIT_HEIGHT = 160,
    PORTRAIT_CENTER = PORTRAIT_WIDTH / 2,
    PORTRAIT_BAND_COUNT = 3,
    BATTERY_UNKNOWN = UINT8_MAX,
};

struct portrait_band {
    lv_obj_t *canvas;
    lv_color_t *pixels;
    int height;
};

struct portrait_status {
    uint8_t battery;
    bool charging;
    bool usb;
    bool linked;
    uint8_t profile;
    char layer[17];
};

static inline struct portrait_status portrait_read_status(const zmk_event_t *event) {
    ARG_UNUSED(event);
    struct portrait_status state = {
        .battery = BATTERY_UNKNOWN,
        .usb = zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB,
    };
#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
    state.battery = MIN(zmk_battery_state_of_charge(), 100);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    state.charging = zmk_usb_is_powered();
    state.linked = state.usb && zmk_usb_is_hid_ready();
#endif
#if IS_ENABLED(CONFIG_ZMK_BLE)
    if (!state.usb) {
        state.profile = zmk_ble_active_profile_index() + 1;
        state.linked = zmk_ble_active_profile_is_connected();
    }
#endif

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    zmk_keymap_layer_id_t id = zmk_keymap_layer_index_to_id(index);
    const char *name = id == ZMK_KEYMAP_LAYER_ID_INVAL ? NULL : zmk_keymap_layer_name(id);
    if (IS_ENABLED(CONFIG_SHARP_MIP_BATTERY_MINIMAL_HIDE_BASE_LAYER) &&
        (id == 0 || !name || !*name)) {
        return state;
    }
    if (!name || !*name) {
        snprintf(state.layer, sizeof(state.layer), "L%u", (unsigned)index);
        return state;
    }

    // Snapshot the name for the display queue and map non-ASCII characters to '?'.
    for (size_t i = 0; i < sizeof(state.layer) - 1 && *name; i++) {
        unsigned char byte = *name++;
        state.layer[i] = byte >= 0x20 && byte <= 0x7e ? byte : '?';
        if (byte >= 0xc0) {
            while (((unsigned char)*name & 0xc0) == 0x80) {
                name++;
            }
        }
    }
    return state;
}

#if IS_ENABLED(CONFIG_ZMK_BLE)
#define PORTRAIT_BLE_SUBSCRIPTION(listener) ZMK_SUBSCRIPTION(listener, zmk_ble_active_profile_changed);
#else
#define PORTRAIT_BLE_SUBSCRIPTION(listener)
#endif
#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
#define PORTRAIT_BATTERY_SUBSCRIPTION(listener) ZMK_SUBSCRIPTION(listener, zmk_battery_state_changed);
#else
#define PORTRAIT_BATTERY_SUBSCRIPTION(listener)
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#define PORTRAIT_USB_SUBSCRIPTION(listener) ZMK_SUBSCRIPTION(listener, zmk_usb_conn_state_changed);
#else
#define PORTRAIT_USB_SUBSCRIPTION(listener)
#endif

#define PORTRAIT_STATUS_LISTENER(listener, update)                                                  \
    ZMK_DISPLAY_WIDGET_LISTENER(listener, struct portrait_status, update, portrait_read_status)     \
    ZMK_SUBSCRIPTION(listener, zmk_layer_state_changed);                                            \
    ZMK_SUBSCRIPTION(listener, zmk_endpoint_changed);                                               \
    PORTRAIT_BLE_SUBSCRIPTION(listener)                                                            \
    PORTRAIT_BATTERY_SUBSCRIPTION(listener)                                                        \
    PORTRAIT_USB_SUBSCRIPTION(listener)

static inline bool portrait_battery_changed(const struct portrait_status *a,
                                            const struct portrait_status *b) {
    return a->battery != b->battery || a->charging != b->charging;
}

static inline bool portrait_link_changed(const struct portrait_status *a,
                                         const struct portrait_status *b) {
    return a->usb != b->usb || a->linked != b->linked || a->profile != b->profile;
}

static inline void portrait_percentage(char text[5], uint8_t battery) {
    if (battery == BATTERY_UNKNOWN) {
        strcpy(text, "--%");
    } else {
        snprintf(text, 5, "%u%%", (unsigned)battery);
    }
}

static inline void portrait_transport(char text[7], const struct portrait_status *status) {
    if (status->usb) {
        strcpy(text, "USB");
    } else if (status->profile) {
        snprintf(text, 7, "BT %u", (unsigned)status->profile);
    } else {
        strcpy(text, "--");
    }
}

static inline int portrait_mount(struct zmk_widget_status *widget, lv_obj_t *parent,
                                 struct portrait_band bands[PORTRAIT_BAND_COUNT],
                                 const int heights[PORTRAIT_BAND_COUNT]) {
    lv_obj_t *obj = lv_obj_create(parent);
    widget->obj = obj;
    if (!obj) {
        return -ENOMEM;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, PORTRAIT_HEIGHT, PORTRAIT_WIDTH);
    lv_obj_set_style_bg_color(obj, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);

    lv_color_t *buffers[] = {widget->cbuf, widget->cbuf2, widget->cbuf3};
    int y = 0;
    for (int i = 0; i < PORTRAIT_BAND_COUNT; i++) {
        int height = heights[i];
        lv_obj_t *canvas = lv_canvas_create(obj);
        if (!canvas) {
            lv_obj_clean(obj);
            return -ENOMEM;
        }
        lv_obj_remove_style_all(canvas);
        lv_obj_clear_flag(canvas, LV_OBJ_FLAG_SCROLLABLE);
        lv_canvas_set_buffer(canvas, buffers[i], height, PORTRAIT_WIDTH, LV_IMG_CF_TRUE_COLOR);
        int panel_x = IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180) ? y : PORTRAIT_HEIGHT - y - height;
        lv_obj_set_pos(canvas, panel_x, 0);
        bands[i] = (struct portrait_band){.canvas = canvas, .pixels = buffers[i], .height = height};
        y += height;
    }
    return 0;
}

static inline void portrait_unmount(lv_event_t *event) {
    bool *mounted = lv_event_get_user_data(event);
    *mounted = false;
}

static inline void portrait_pixel(const struct portrait_band *band, int x, int y, lv_color_t color) {
    if (x < 0 || x >= PORTRAIT_WIDTH || y < 0 || y >= band->height) {
        return;
    }
    // Same quarter-turns as Compact. Store directly in panel order.
    int index = IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180)
                    ? (PORTRAIT_WIDTH - 1 - x) * band->height + y
                    : x * band->height + band->height - 1 - y;
    band->pixels[index] = color;
}

static inline void portrait_fill(const struct portrait_band *band, int x, int y, int width,
                                 int height, lv_color_t color) {
    for (int row = y; row < y + height; row++) {
        for (int col = x; col < x + width; col++) {
            portrait_pixel(band, col, row, color);
        }
    }
}

static inline void portrait_clear(const struct portrait_band *band) {
    const lv_color_t background = LVGL_BACKGROUND;
    for (int i = 0; i < PORTRAIT_WIDTH * band->height; i++) {
        band->pixels[i] = background;
    }
}

static inline void portrait_frame(const struct portrait_band *band, int x, int y, int width,
                                  int height) {
    portrait_fill(band, x, y, width, 1, LVGL_FOREGROUND);
    portrait_fill(band, x, y + height - 1, width, 1, LVGL_FOREGROUND);
    portrait_fill(band, x, y + 1, 1, height - 2, LVGL_FOREGROUND);
    portrait_fill(band, x + width - 1, y + 1, 1, height - 2, LVGL_FOREGROUND);
}

static inline void portrait_battery(const struct portrait_band *band, int x, int y, int width,
                                     int height, uint8_t level) {
    portrait_frame(band, x, y, width, height);
    portrait_fill(band, x + width, y + height / 3, 3, height / 3, LVGL_FOREGROUND);
    if (level != BATTERY_UNKNOWN) {
        int fill = ((width - 4) * level + 50) / 100;
        portrait_fill(band, x + 2, y + 2, fill, height - 4, LVGL_FOREGROUND);
    }
}

static inline void portrait_link_dot(const struct portrait_band *band, int x, int y, bool linked) {
    if (linked) {
        portrait_fill(band, x, y, 5, 5, LVGL_FOREGROUND);
    } else {
        portrait_frame(band, x, y, 5, 5);
    }
}

// Return the number of characters that fit, so a layer can continue on a second line.
static inline size_t portrait_text(const struct portrait_band *band, int center, int y, int limit,
                                   const lv_font_t *font, const char *text, int scale,
                                   lv_color_t ink) {
    int width = 0;
    size_t count = 0;
    for (; text[count]; count++) {
        int advance = lv_font_get_glyph_width(font, text[count], text[count + 1]);
        if ((width + advance) * scale > limit) {
            break;
        }
        width += advance;
    }

    int x = center - width * scale / 2;
    for (size_t i = 0; i < count; i++) {
        lv_font_glyph_dsc_t glyph;
        if (!lv_font_get_glyph_dsc(font, &glyph, text[i], text[i + 1])) {
            continue;
        }
        const uint8_t *bitmap = lv_font_get_glyph_bitmap(font, text[i]);
        int left = x + glyph.ofs_x * scale;
        int top = y + (font->line_height - font->base_line - glyph.box_h - glyph.ofs_y) * scale;

        // The selected fonts use tightly packed, uncompressed 1- or 4-bpp glyphs.
        for (int row = 0; bitmap && row < glyph.box_h; row++) {
            for (int col = 0; col < glyph.box_w; col++) {
                int bit = (row * glyph.box_w + col) * glyph.bpp;
                if (bitmap[bit / 8] & (0x80 >> (bit % 8))) {
                    portrait_fill(band, left + col * scale, top + row * scale, scale, scale, ink);
                }
            }
        }
        x += glyph.adv_w * scale;
    }
    return count;
}

static inline void portrait_layer(const struct portrait_band *band, int center, int y, int limit,
                                  const lv_font_t *font, const char *layer, lv_color_t ink) {
    size_t count = portrait_text(band, center, y, limit, font, layer, 1, ink);
    if (layer[count]) {
        portrait_text(band, center, y + font->line_height, limit, font, layer + count, 1, ink);
    }
}
