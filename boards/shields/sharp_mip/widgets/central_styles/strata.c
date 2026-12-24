/*
 * SPDX-License-Identifier: MIT
 *
 * Sharp MIP central status screen ported from forgegod/am-nice-view-strata
 * at e7f18e2097600fa5d8226dd572cb869d703bf487.
 * The USB icon is from Pixelarticons (https://github.com/halfmage/pixelarticons).
 *
 * MIT License
 *
 * Copyright (c) 2026 am
 * Copyright (c) 2019 Gerrit Halfmann (Pixelarticons USB icon)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stddef.h>
#include <string.h>
#include <zephyr/kernel.h>

#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#endif

#include "../status.h"

#define PANEL_WIDTH 160
#define PANEL_HEIGHT CANVAS_SIZE
#define PORTRAIT_WIDTH PANEL_HEIGHT
#define PORTRAIT_HEIGHT PANEL_WIDTH

#define PIXEL_STRIDE (PANEL_WIDTH / 8)
#define PALETTE_BYTES (2 * sizeof(lv_color32_t))

#define OUTPUT_HEIGHT 21
#define PROFILE_ROW (OUTPUT_HEIGHT + 8)
#define LAYER_TOP (PROFILE_ROW + 10)
#define BATTERY_ROW (PORTRAIT_HEIGHT - 12)
#define BATTERY_BODY_WIDTH 25
#define MAX_PROFILES 5

#define TILE_HALF_HEIGHT 17
#define TILE_HEIGHT (2 * TILE_HALF_HEIGHT)
#define TILE_STEP 12
#define TILE_LINE 2

BUILD_ASSERT(PANEL_WIDTH % 8 == 0, "Strata canvas rows must be byte-aligned");
BUILD_ASSERT(sizeof(((struct zmk_widget_status *)0)->cbuf) >=
                 LV_IMG_BUF_SIZE_INDEXED_1BIT(PANEL_WIDTH, PANEL_HEIGHT),
             "Strata canvas must fit in the status widget buffer");
BUILD_ASSERT(offsetof(struct zmk_widget_status, cbuf) % __alignof__(lv_color32_t) == 0,
             "Strata canvas palette must be aligned");

struct strata_icon {
    uint8_t width;
    uint8_t height;
    const uint8_t *data;
};

/* The nine central icons from src/strata/assets/icons.txt at the pinned revision. */
static const uint8_t icon_usb_data[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xff, 0x80, 0x01, 0xff, 0x80,
    0x06, 0x00, 0x60, 0x06, 0x00, 0x60, 0x06, 0x66, 0x60, 0x06, 0x66, 0x60,
    0x06, 0x66, 0x60, 0x06, 0x66, 0x60, 0x06, 0x66, 0x60, 0x06, 0x00, 0x60,
    0x06, 0x00, 0x60, 0x1f, 0xff, 0xf8, 0x1f, 0xff, 0xf8, 0x18, 0x00, 0x18,
    0x18, 0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x18,
    0x07, 0xff, 0xe0, 0x07, 0xff, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const struct strata_icon icon_usb = {24, 24, icon_usb_data};

static const uint8_t icon_bluetooth_data[] = {
    0x3f, 0xf0, 0x7f, 0xf8, 0xfc, 0xfc, 0xfc, 0x7c, 0xfc, 0x3c, 0xcc, 0x9c,
    0xe4, 0xcc, 0xf0, 0x9c, 0xf8, 0x3c, 0xfc, 0x7c, 0xfc, 0x7c, 0xf8, 0x3c,
    0xf0, 0x9c, 0xe4, 0xcc, 0xcc, 0x9c, 0xfc, 0x3c, 0xfc, 0x7c, 0xfc, 0xfc,
    0x7f, 0xf8, 0x3f, 0xf0,
};
static const struct strata_icon icon_bluetooth = {14, 20, icon_bluetooth_data};

static const uint8_t icon_linked_data[] = {
    0x1f, 0xcf, 0xc0, 0x7f, 0xf7, 0xf0, 0xe0, 0x38, 0x38, 0xc0, 0xd8, 0x18,
    0xc0, 0xd8, 0x18, 0xc0, 0xd8, 0x18, 0xe0, 0xe0, 0x38, 0x7f, 0x7f, 0xf0,
    0x1f, 0x9f, 0xc0,
};
static const struct strata_icon icon_linked = {21, 9, icon_linked_data};

static const uint8_t icon_unlinked_data[] = {
    0x00, 0x00, 0xc0, 0x00, 0x01, 0x80, 0x1f, 0xc3, 0x00, 0x7f, 0xe6, 0x70,
    0xe0, 0x0c, 0x38, 0xc0, 0x18, 0x18, 0xc0, 0x30, 0x18, 0xc0, 0x60, 0x18,
    0xe0, 0xc0, 0x38, 0x79, 0x9f, 0xf0, 0x03, 0x1f, 0xc0, 0x06, 0x00, 0x00,
    0x0c, 0x00, 0x00,
};
static const struct strata_icon icon_unlinked = {21, 13, icon_unlinked_data};

static const uint8_t icon_pairing_data[] = {
    0x1f, 0xc7, 0x00, 0x7f, 0xf7, 0x00, 0xe0, 0x38, 0x00, 0xc0, 0xd8, 0x18,
    0xc0, 0xd8, 0x18, 0xc0, 0xd8, 0x18, 0xe0, 0x38, 0x00, 0x7f, 0xf7, 0x00,
    0x1f, 0xc7, 0x00,
};
static const struct strata_icon icon_pairing = {21, 9, icon_pairing_data};

static const uint8_t icon_profile_data[] = {
    0x3c, 0x66, 0xc3, 0x81, 0x81, 0xc3, 0x66, 0x3c,
};
static const struct strata_icon icon_profile = {8, 8, icon_profile_data};

static const uint8_t icon_profile_active_data[] = {
    0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c,
};
static const struct strata_icon icon_profile_active = {8, 8, icon_profile_active_data};

static const uint8_t icon_battery_data[] = {
    0x3f, 0xff, 0xfe, 0x00, 0x3f, 0xff, 0xfe, 0x00, 0xc0, 0x00, 0x01, 0x80,
    0xc0, 0x00, 0x01, 0xe0, 0xc0, 0x00, 0x01, 0xe0, 0xc0, 0x00, 0x01, 0xe0,
    0xc0, 0x00, 0x01, 0xe0, 0xc0, 0x00, 0x01, 0xe0, 0xc0, 0x00, 0x01, 0xe0,
    0xc0, 0x00, 0x01, 0x80, 0x3f, 0xff, 0xfe, 0x00, 0x3f, 0xff, 0xfe, 0x00,
};
static const struct strata_icon icon_battery = {27, 12, icon_battery_data};

static const uint8_t icon_charging_data[] = {
    0x02, 0x04, 0x08, 0x18, 0x30, 0x70, 0xfe, 0x0c, 0x18, 0x10, 0x20, 0x40,
};
static const struct strata_icon icon_charging = {7, 12, icon_charging_data};

struct strata_state {
    enum zmk_transport transport;
    int profile_index;
    bool profile_connected;
    bool profile_bonded;
    zmk_keymap_layer_index_t layer_index;
    uint8_t battery;
    bool charging;
};

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

static void draw_pixel(uint8_t *pixels, int x, int y, bool on) {
    if (x < 0 || x >= PORTRAIT_WIDTH || y < 0 || y >= PORTRAIT_HEIGHT) {
        return;
    }

    /* Map portrait coordinates to the same quarter-turn as rotate_canvas(). */
    const bool flipped = IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180);
    int panel_x = flipped ? y : PANEL_WIDTH - 1 - y;
    int panel_y = flipped ? PANEL_HEIGHT - 1 - x : x;
    uint8_t *byte = &pixels[panel_y * PIXEL_STRIDE + panel_x / 8];
    uint8_t mask = 0x80 >> (panel_x % 8);
    if (on) {
        *byte |= mask;
    } else {
        *byte &= ~mask;
    }
}

static bool icon_pixel(const struct strata_icon *icon, int x, int y) {
    int stride = (icon->width + 7) / 8;
    return (icon->data[y * stride + x / 8] & (0x80 >> (x % 8))) != 0;
}

static void draw_icon(uint8_t *pixels, int x, int y, const struct strata_icon *icon) {
    for (int row = 0; row < icon->height; row++) {
        for (int col = 0; col < icon->width; col++) {
            if (icon_pixel(icon, col, row)) {
                draw_pixel(pixels, x + col, y + row, true);
            }
        }
    }
}

static void draw_output(uint8_t *pixels, const struct strata_state *state) {
    const struct strata_icon *output;
    const struct strata_icon *status;

    switch (state->transport) {
    case ZMK_TRANSPORT_USB:
        output = &icon_usb;
        status = &icon_linked;
        break;
    case ZMK_TRANSPORT_BLE:
        output = &icon_bluetooth;
        if (!state->profile_bonded) {
            status = &icon_pairing;
        } else {
            status = state->profile_connected ? &icon_linked : &icon_unlinked;
        }
        break;
    default:
        return;
    }

    draw_icon(pixels, 0, (OUTPUT_HEIGHT - output->height) / 2, output);
    draw_icon(pixels, PORTRAIT_WIDTH - status->width, (OUTPUT_HEIGHT - status->height) / 2,
              status);
}

static void draw_profiles(uint8_t *pixels, int active_profile) {
    int count = MIN(ZMK_ENDPOINT_BLE_COUNT, MAX_PROFILES);
    int span = PORTRAIT_WIDTH - icon_profile.width;

    for (int i = 0; i < count; i++) {
        int x = count > 1 ? i * span / (count - 1) : span / 2;
        draw_icon(pixels, x, PROFILE_ROW,
                  i == active_profile ? &icon_profile_active : &icon_profile);
    }
}

/* A tile has 2:1 pixel edges. Each row widens by four pixels to the middle. */
static int tile_half_width(int row) {
    if (row < 0 || row >= TILE_HEIGHT) {
        return 0;
    }
    return row < TILE_HALF_HEIGHT ? 2 * (row + 1) : 2 * (TILE_HEIGHT - row);
}

enum tile_style { TILE_ACTIVE, TILE_OUTLINE, TILE_TOP };

static void draw_tile(uint8_t *pixels, int top, enum tile_style style) {
    for (int row = 0; row < TILE_HEIGHT; row++) {
        int half = tile_half_width(row);
        int inner = MIN(tile_half_width(row - TILE_LINE), tile_half_width(row + TILE_LINE));

        for (int dx = -half; dx < half; dx++) {
            int distance = dx < 0 ? -dx - 1 : dx;
            bool on = style == TILE_ACTIVE || (style == TILE_OUTLINE && distance >= inner) ||
                      (style == TILE_TOP && row % 2 == 0);
            /* Clear pixels as well so each tile covers the tiles beneath it. */
            draw_pixel(pixels, PORTRAIT_WIDTH / 2 + dx, top + row, on);
        }
    }
}

static void draw_layers(uint8_t *pixels, zmk_keymap_layer_index_t active) {
    int count = ZMK_KEYMAP_LAYERS_LEN;
    if (IS_ENABLED(CONFIG_SHARP_MIP_STRATA_BASE_LAYER_SECOND) && count >= 2 && active < 2) {
        active = 1 - active;
    }

    int band_height = BATTERY_ROW - LAYER_TOP;
    int step = count > 1 ? MIN(TILE_STEP, (band_height - TILE_HEIGHT) / (count - 1)) : 0;
    int height = TILE_HEIGHT + (count - 1) * step;
    int bottom_tile = LAYER_TOP + (band_height - height) / 2 + (count - 1) * step;

    for (int i = 0; i < count; i++) {
        enum tile_style style = TILE_OUTLINE;
        if (i == active) {
            style = TILE_ACTIVE;
        } else if (i == count - 1) {
            style = TILE_TOP;
        }
        draw_tile(pixels, bottom_tile - i * step, style);
    }
}

static void draw_charging(uint8_t *pixels, int x, int y) {
    /* Clear one pixel around the bolt where it meets the battery outline. */
    for (int row = 0; row < icon_charging.height; row++) {
        for (int col = 0; col < icon_charging.width; col++) {
            if (icon_pixel(&icon_charging, col, row)) {
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        draw_pixel(pixels, x + col + dx, y + row + dy, false);
                    }
                }
            }
        }
    }
    draw_icon(pixels, x, y, &icon_charging);
}

static void draw_strata_battery(uint8_t *pixels, const struct strata_state *state) {
    int x = (PORTRAIT_WIDTH - icon_battery.width) / 2;
    draw_icon(pixels, x, BATTERY_ROW, &icon_battery);

    if (state->charging) {
        draw_charging(pixels, x + (BATTERY_BODY_WIDTH - icon_charging.width) / 2,
                      BATTERY_ROW + (icon_battery.height - icon_charging.height) / 2);
        return;
    }

    int cells = (MIN(state->battery, 100) + 19) / 20;
    for (int i = 0; i < cells; i++) {
        for (int row = 0; row < 6; row++) {
            for (int col = 0; col < 3; col++) {
                draw_pixel(pixels, x + 3 + i * 4 + col, BATTERY_ROW + 3 + row, true);
            }
        }
    }
}

static void strata_update(struct strata_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        /* LVGL 8 indexed pixels follow two palette entries, with the MSB at the left. */
        uint8_t *pixels = (uint8_t *)widget->cbuf + PALETTE_BYTES;
        memset(pixels, 0, PIXEL_STRIDE * PANEL_HEIGHT);
        draw_output(pixels, &state);
        draw_profiles(pixels, state.profile_index);
        draw_layers(pixels, state.layer_index);
        draw_strata_battery(pixels, &state);
        lv_obj_invalidate(widget->obj);
    }
}

static struct strata_state strata_get_state(const zmk_event_t *event) {
    struct strata_state state = {
        .transport = zmk_endpoints_selected().transport,
        .layer_index = zmk_keymap_highest_layer_active(),
    };

#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
    const struct zmk_battery_state_changed *battery =
        event ? as_zmk_battery_state_changed(event) : NULL;
    state.battery = battery ? battery->state_of_charge : zmk_battery_state_of_charge();
#else
    ARG_UNUSED(event);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    state.charging = zmk_usb_is_powered();
#endif
#if IS_ENABLED(CONFIG_ZMK_BLE)
    state.profile_index = zmk_ble_active_profile_index();
    state.profile_connected = zmk_ble_active_profile_is_connected();
    state.profile_bonded = !zmk_ble_active_profile_is_open();
#endif

    return state;
}

ZMK_DISPLAY_WIDGET_LISTENER(sharp_mip_strata, struct strata_state, strata_update, strata_get_state)
ZMK_SUBSCRIPTION(sharp_mip_strata, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(sharp_mip_strata, zmk_layer_state_changed);
#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
ZMK_SUBSCRIPTION(sharp_mip_strata, zmk_battery_state_changed);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(sharp_mip_strata, zmk_usb_conn_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(sharp_mip_strata, zmk_ble_active_profile_changed);
#endif

static void strata_deleted(lv_event_t *event) {
    struct zmk_widget_status *widget = lv_event_get_user_data(event);
    sys_slist_find_and_remove(&widgets, &widget->node);
    widget->obj = NULL;
}

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
int sharp_mip_style_strata_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#else
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#endif
    widget->obj = lv_canvas_create(parent);
    lv_obj_remove_style_all(widget->obj);
    lv_canvas_set_buffer(widget->obj, widget->cbuf, PANEL_WIDTH, PANEL_HEIGHT,
                         LV_IMG_CF_INDEXED_1BIT);
    lv_canvas_set_palette(widget->obj, 0, LVGL_BACKGROUND);
    lv_canvas_set_palette(widget->obj, 1, LVGL_FOREGROUND);

    lv_obj_add_event_cb(widget->obj, strata_deleted, LV_EVENT_DELETE, widget);
    sys_slist_append(&widgets, &widget->node);
    sharp_mip_strata_init();
    return 0;
}

#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
#endif
