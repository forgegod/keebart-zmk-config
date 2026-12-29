/* SPDX-License-Identifier: MIT */

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../status.h"
#include "compact.h"

#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/wpm.h>

#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
#include <zmk/battery.h>
#include <zmk/events/battery_state_changed.h>
#endif

#if IS_ENABLED(CONFIG_ZMK_BLE)
#include <zmk/ble.h>
#include <zmk/events/ble_active_profile_changed.h>
#endif

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_MODIFIERS)
#include "../modifiers_status.h"
#define MODIFIERS_HEIGHT SHARP_MIP_MODIFIERS_ROW_HEIGHT
static struct zmk_widget_modifiers_status mod_widget;
#else
#define MODIFIERS_HEIGHT 0
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_HID_INDICATORS)
#include "../hid_indicators_status.h"
#define LOCKS_HEIGHT SHARP_MIP_HID_INDICATORS_ROW_HEIGHT
static struct zmk_widget_hid_indicators_status hid_widget;
#else
#define LOCKS_HEIGHT 0
#endif

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID)
#include "../raw_hid_status.h"
#define RAW_HID_HEIGHT SHARP_MIP_RAW_HID_STATUS_HEIGHT
static struct sharp_mip_raw_hid_status raw_hid_widget;
#else
#define RAW_HID_HEIGHT 0
#endif

enum {
    WIDTH = SHARP_MIP_COMPACT_WIDTH,
    HEIGHT = SHARP_MIP_COMPACT_HEIGHT,
    PROFILE_COUNT = SHARP_MIP_COMPACT_PROFILE_COUNT,
    WPM_SAMPLES = SHARP_MIP_COMPACT_WPM_SAMPLES,

    // Portrait y ranges, inclusive. A zero-height add-on slot has no object.
    HEADER_HEIGHT = 20,                            // 0..19
    PROFILES_Y = HEADER_HEIGHT,                    // 20..37
    ADDONS_Y = PROFILES_Y + 18,                    // 38..
    ADDONS_HEIGHT = MODIFIERS_HEIGHT + LOCKS_HEIGHT + RAW_HID_HEIGHT,
    WPM_Y = ADDONS_Y + ADDONS_HEIGHT,
    WPM_HEIGHT = 30,
    LAYERS_Y = WPM_Y + WPM_HEIGHT,
    LAYER_HEIGHT = 12,
    LAYER_ROWS = (HEIGHT - LAYERS_Y) / LAYER_HEIGHT,
    LAYER_CHARS = 8,

    // Share a canvas between adjacent zones wherever they fit in a status buffer.
    MIDDLE_ROWS = (CANVAS_SIZE - WPM_HEIGHT) / LAYER_HEIGHT,
    LOWER_Y = LAYERS_Y + MIDDLE_ROWS * LAYER_HEIGHT,
};

BUILD_ASSERT(WIDTH == CANVAS_SIZE);
BUILD_ASSERT(ADDONS_Y <= CANVAS_SIZE && HEIGHT - LOWER_Y <= CANVAS_SIZE);
BUILD_ASSERT(MIDDLE_ROWS <= LAYER_ROWS);

enum profile_style {
    PROFILE_EMPTY,
    PROFILE_SAVED,
    PROFILE_INACTIVE_CONNECTED,
    PROFILE_ACTIVE_OPEN,
    PROFILE_ACTIVE_SAVED,
    PROFILE_ACTIVE_CONNECTED,
    PROFILE_MUTED,
};

struct header_state {
    uint8_t battery;
    bool charging;
    bool usb;
    uint8_t active_profile;
    uint8_t profiles[PROFILE_COUNT];
};

struct layer_state {
    char names[LAYER_ROWS][LAYER_CHARS + 1];
    uint8_t active_row;
};

struct band {
    lv_obj_t *canvas;
    lv_color_t *pixels;
    int height;
};

// The custom status screen owns one persistent status widget.
static struct {
    struct band top;
    struct band middle;
    struct band lower;
    struct header_state header;
    struct layer_state layers;
    zmk_keymap_layers_state_t active_layers;
    bool mounted;
    uint8_t wpm[WPM_SAMPLES];
    uint8_t next_sample;
    uint32_t last_sample;
} compact;

static int panel_x(int y, int height) {
    return IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180) ? y : HEIGHT - y - height;
}

static void pixel(const struct band *band, int x, int y, lv_color_t color) {
    // Match rotate_canvas()'s quarter-turns, writing straight to panel order.
    // lv_canvas_transform() allocates two scanline buffers on each redraw.
    if (IS_ENABLED(CONFIG_SHARP_MIP_ROTATE_180)) {
        band->pixels[(WIDTH - 1 - x) * band->height + y] = color;
    } else {
        band->pixels[x * band->height + band->height - 1 - y] = color;
    }
}

static void fill(const struct band *band, int x, int y, int width, int height, lv_color_t color) {
    for (int row = y; row < y + height; row++) {
        for (int col = x; col < x + width; col++) {
            pixel(band, col, row, color);
        }
    }
}

static void frame(const struct band *band, int x, int y, int width, int height) {
    const lv_color_t ink = LVGL_FOREGROUND;
    fill(band, x, y, width, 1, ink);
    fill(band, x, y + height - 1, width, 1, ink);
    fill(band, x, y + 1, 1, height - 2, ink);
    fill(band, x + width - 1, y + 1, 1, height - 2, ink);
}

static void text(const struct band *band, int center, int y, const lv_font_t *font,
                 const char *label, lv_color_t color) {
    int width = 0;
    for (const char *c = label; *c; c++) {
        width += lv_font_get_glyph_width(font, *c, c[1]);
    }

    int x = center - width / 2;
    for (const char *c = label; *c; c++) {
        lv_font_glyph_dsc_t glyph;
        if (!lv_font_get_glyph_dsc(font, &glyph, *c, c[1])) {
            continue;
        }
        // UNSCII 8 and Montserrat 14 use tightly packed, uncompressed 1/4-bpp glyphs.
        const uint8_t *bitmap = lv_font_get_glyph_bitmap(font, *c);
        int left = x + glyph.ofs_x;
        int top = y + font->line_height - font->base_line - glyph.box_h - glyph.ofs_y;
        for (int row = 0; row < glyph.box_h; row++) {
            for (int col = 0; col < glyph.box_w; col++) {
                int bit = (row * glyph.box_w + col) * glyph.bpp;
                if (bitmap[bit / 8] & (0x80 >> (bit % 8))) {
                    pixel(band, left + col, top + row, color);
                }
            }
        }
        x += glyph.adv_w;
    }
}

#if IS_ENABLED(CONFIG_ZMK_BLE)
static enum profile_style read_profile(int index, bool active) {
    if (zmk_ble_profile_is_open(index)) {
        return active ? PROFILE_ACTIVE_OPEN : PROFILE_EMPTY;
    }
    if (zmk_ble_profile_is_connected(index)) {
        return active ? PROFILE_ACTIVE_CONNECTED : PROFILE_INACTIVE_CONNECTED;
    }
    return active ? PROFILE_ACTIVE_SAVED : PROFILE_SAVED;
}
#endif

static struct header_state read_header(void) {
    struct header_state state = {
        .usb = zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB,
    };
#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
    state.battery = MIN(zmk_battery_state_of_charge(), 100);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    state.charging = zmk_usb_is_powered();
#endif

    if (state.usb) {
        memset(state.profiles, PROFILE_MUTED, sizeof(state.profiles));
    }
#if IS_ENABLED(CONFIG_ZMK_BLE)
    else {
        state.active_profile = zmk_ble_active_profile_index();
        const int count = MIN(ZMK_BLE_PROFILE_COUNT, PROFILE_COUNT);
        for (int i = 0; i < count; i++) {
            state.profiles[i] = read_profile(i, i == state.active_profile);
        }
    }
#endif
    return state;
}

static void draw_profile(const struct band *band, int index, enum profile_style style) {
    const int x = 2 + index * 13;
    const int y = PROFILES_Y + 1;
    const lv_color_t ink = LVGL_FOREGROUND;
    const char label[] = {'1' + index, '\0'};

    switch (style) {
    case PROFILE_ACTIVE_CONNECTED:
        fill(band, x + 1, y, 10, 16, ink);
        fill(band, x, y + 1, 12, 14, ink);
        break;
    case PROFILE_ACTIVE_SAVED:
        frame(band, x, y, 12, 16);
        frame(band, x + 1, y + 2, 10, 12);
        break;
    case PROFILE_ACTIVE_OPEN:
        for (int offset = 0; offset < 12; offset += 3) {
            fill(band, x + offset, y, 2, 1, ink);
            fill(band, x + offset, y + 15, 2, 1, ink);
        }
        for (int offset = 3; offset < 15; offset += 3) {
            pixel(band, x, y + offset, ink);
            pixel(band, x + 11, y + offset, ink);
        }
        break;
    case PROFILE_SAVED:
    case PROFILE_INACTIVE_CONNECTED:
        frame(band, x, y, 12, 16);
        pixel(band, x + 5, y + 13, ink);
        if (style == PROFILE_INACTIVE_CONNECTED) {
            pixel(band, x + 7, y + 13, ink);
        }
        break;
    case PROFILE_MUTED:
        // Broken horizontal outlines recede on the 1-bit panel.
        fill(band, x + 2, y + 1, 3, 1, ink);
        fill(band, x + 7, y + 1, 3, 1, ink);
        fill(band, x + 2, y + 14, 3, 1, ink);
        fill(band, x + 7, y + 14, 3, 1, ink);
        break;
    case PROFILE_EMPTY:
        break;
    }
    text(band, x + 6, y + 4, &lv_font_unscii_8, label,
         style == PROFILE_ACTIVE_CONNECTED ? LVGL_BACKGROUND : ink);
}

static void draw_header(void) {
    const struct band *band = &compact.top;
    const struct header_state *state = &compact.header;
    const lv_color_t ink = LVGL_FOREGROUND;
    fill(band, 0, 0, WIDTH, band->height, LVGL_BACKGROUND);

    char percentage[5];
    snprintf(percentage, sizeof(percentage), "%u%%", (unsigned)state->battery);
    text(band, 17, 0, &lv_font_unscii_8, percentage, ink);
    frame(band, 1, 11, 33, 7);
    fill(band, 34, 13, 2, 3, ink);
    fill(band, 3, 13, (29 * state->battery + 50) / 100, 3, ink);

    if (state->charging) {
        fill(band, 39, 3, 2, 3, ink);
        fill(band, 38, 6, 5, 2, ink);
        fill(band, 40, 8, 2, 2, ink);
        pixel(band, 39, 10, ink);
    }
    frame(band, 43, 3, 25, 14);
    text(band, 55, 5, &lv_font_unscii_8, state->usb ? "USB" : "BT", ink);

    for (int i = 0; i < PROFILE_COUNT; i++) {
        draw_profile(band, i, state->profiles[i]);
    }
    lv_obj_invalidate(band->canvas);
}

static struct layer_state read_layers(zmk_keymap_layers_state_t active_layers) {
    struct layer_state state = {.active_row = UINT8_MAX};
    const int capacity = ZMK_KEYMAP_LAYERS_LEN;
    const zmk_keymap_layer_id_t default_layer = zmk_keymap_layer_default();
    int active = ZMK_KEYMAP_LAYER_ID_INVAL;
    int count = 0;
    // Resolve the event's active layer IDs against the current Studio order.
    for (; count < capacity; count++) {
        zmk_keymap_layer_id_t id = zmk_keymap_layer_index_to_id(count);
        if (id == ZMK_KEYMAP_LAYER_ID_INVAL) {
            break;
        }
        if (id == default_layer ||
            (active != ZMK_KEYMAP_LAYER_ID_INVAL && (active_layers & BIT(id)))) {
            active = count;
        }
    }
    if (count == 0) {
        return state;
    }

    const int first = CLAMP(active - LAYER_ROWS / 2, 0, MAX(0, count - LAYER_ROWS));
    for (int row = 0; row < LAYER_ROWS && first + row < count; row++) {
        const int index = first + row;
        zmk_keymap_layer_id_t id = zmk_keymap_layer_index_to_id(index);
        if (id == ZMK_KEYMAP_LAYER_ID_INVAL) {
            break;
        }

        const char *name = zmk_keymap_layer_name(id);
        if (name && *name) {
            for (int i = 0; i < LAYER_CHARS && name[i]; i++) {
                unsigned char c = name[i];
                state.names[row][i] = c >= 0x20 && c <= 0x7e ? c : '?';
            }
        } else {
            snprintf(state.names[row], sizeof(state.names[row]), "L%u", (unsigned)index);
        }

        if (index == active) {
            state.active_row = row;
        }
    }
    return state;
}

static void draw_layers(const struct band *band, int y, int first, int end) {
    for (int row = first; row < end && compact.layers.names[row][0]; row++, y += LAYER_HEIGHT) {
        const bool active = row == compact.layers.active_row;
        if (active) {
            fill(band, 1, y, WIDTH - 2, LAYER_HEIGHT - 1, LVGL_FOREGROUND);
        } else {
            fill(band, 1, y + LAYER_HEIGHT - 2, WIDTH - 2, 1, LVGL_FOREGROUND);
        }
        text(band, WIDTH / 2, y + 1, &lv_font_unscii_8, compact.layers.names[row],
             active ? LVGL_BACKGROUND : LVGL_FOREGROUND);
    }
}

static bool sample_wpm(void) {
    const int value = zmk_wpm_get_state();
    const uint8_t sample = CLAMP(value, 0, UINT8_MAX);
    bool changed = false;
    for (int i = 0; i < WPM_SAMPLES; i++) {
        changed |= compact.wpm[i] != sample;
    }
    compact.wpm[compact.next_sample] = sample;
    compact.next_sample = (compact.next_sample + 1) % WPM_SAMPLES;
    compact.last_sample = lv_tick_get();
    return changed;
}

static void draw_middle(void) {
    const struct band *band = &compact.middle;
    const lv_color_t ink = LVGL_FOREGROUND;
    fill(band, 0, 0, WIDTH, band->height, LVGL_BACKGROUND);

    int previous = 26 - compact.wpm[compact.next_sample] * 21 / UINT8_MAX;
    pixel(band, 3, previous, ink);
    for (int i = 1; i < WPM_SAMPLES; i++) {
        const int value = compact.wpm[(compact.next_sample + i) % WPM_SAMPLES];
        const int target = 26 - value * 21 / UINT8_MAX;
        const int start = previous;
        for (int step = 1; step <= 3; step++) {
            const int y = start + (target - start) * step / 3;
            const int top = MIN(y, previous);
            fill(band, 3 * i + step, top, 1, MAX(y, previous) - top + 1, ink);
            previous = y;
        }
    }

    char number[4];
    uint8_t latest = compact.wpm[(compact.next_sample + WPM_SAMPLES - 1) % WPM_SAMPLES];
    snprintf(number, sizeof(number), "%u", (unsigned)latest);
    text(band, 53, 1, &lv_font_montserrat_14, number, ink);
    text(band, 53, 18, &lv_font_unscii_8, "WPM", ink);
    fill(band, 1, WPM_HEIGHT - 1, WIDTH - 2, 1, ink);
    draw_layers(band, WPM_HEIGHT, 0, MIDDLE_ROWS);
    lv_obj_invalidate(band->canvas);
}

static void draw_lower(void) {
    const struct band *band = &compact.lower;
    fill(band, 0, 0, WIDTH, band->height, LVGL_BACKGROUND);
    draw_layers(band, 0, MIDDLE_ROWS, LAYER_ROWS);
    lv_obj_invalidate(band->canvas);
}

struct compact_status_state {
    struct header_state header;
    zmk_keymap_layers_state_t active_layers;
    bool initial;
};

static struct compact_status_state compact_status_get_state(const zmk_event_t *event) {
    return (struct compact_status_state){
        .header = read_header(),
        .active_layers = zmk_keymap_layer_state(),
        .initial = event == NULL,
    };
}

static bool update_layers(bool initial) {
    struct layer_state layers = read_layers(compact.active_layers);
    if (!initial && memcmp(&layers, &compact.layers, sizeof(layers)) == 0) {
        return false;
    }
    compact.layers = layers;
    draw_lower();
    return true;
}

static void compact_status_update(struct compact_status_state state) {
    if (!compact.mounted) {
        return;
    }
    if (state.initial || memcmp(&state.header, &compact.header, sizeof(state.header)) != 0) {
        compact.header = state.header;
        draw_header();
    }
    compact.active_layers = state.active_layers;
    if (update_layers(state.initial)) {
        draw_middle();
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_compact_status, struct compact_status_state, compact_status_update,
                            compact_status_get_state)
ZMK_SUBSCRIPTION(widget_compact_status, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(widget_compact_status, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_compact_status, zmk_ble_active_profile_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_BATTERY_REPORTING)
ZMK_SUBSCRIPTION(widget_compact_status, zmk_battery_state_changed);
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_compact_status, zmk_usb_conn_state_changed);
#endif

static void refresh(lv_timer_t *timer) {
    ARG_UNUSED(timer);
#if IS_ENABLED(CONFIG_ZMK_BLE)
    // ZMK emits connection events only for the active profile.
    if (!compact.header.usb) {
        bool profiles_changed = false;
        const int count = MIN(ZMK_BLE_PROFILE_COUNT, PROFILE_COUNT);
        for (int i = 0; i < count; i++) {
            if (i != compact.header.active_profile) {
                uint8_t style = read_profile(i, false);
                profiles_changed |= style != compact.header.profiles[i];
                compact.header.profiles[i] = style;
            }
        }
        if (profiles_changed) {
            draw_header();
        }
    }
#endif
    bool layers_changed = false;
#if IS_ENABLED(CONFIG_ZMK_STUDIO)
    // Studio can rename a layer without a layer-state event.
    layers_changed = update_layers(false);
#endif
    bool wpm_changed = lv_tick_elaps(compact.last_sample) >= 1000 && sample_wpm();
    if (layers_changed || wpm_changed) {
        draw_middle();
    }
}

static bool create_band(struct band *band, lv_obj_t *parent, lv_color_t *pixels, int y, int height) {
    lv_obj_t *canvas = lv_canvas_create(parent);
    if (!canvas) {
        return false;
    }
    lv_obj_remove_style_all(canvas);
    lv_obj_clear_flag(canvas, LV_OBJ_FLAG_SCROLLABLE);
    lv_canvas_set_buffer(canvas, pixels, height, WIDTH, LV_IMG_CF_TRUE_COLOR);
    lv_obj_set_pos(canvas, panel_x(y, height), 0);
    *band = (struct band){.canvas = canvas, .pixels = pixels, .height = height};
    return true;
}

#if MODIFIERS_HEIGHT || LOCKS_HEIGHT || RAW_HID_HEIGHT
static int mount_addons(lv_obj_t *parent) {
    lv_obj_t *slot = lv_obj_create(parent);
    if (!slot) {
        return -ENOMEM;
    }
    lv_obj_remove_style_all(slot);
    lv_obj_clear_flag(slot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(slot, ADDONS_HEIGHT, WIDTH);
    lv_obj_set_pos(slot, panel_x(ADDONS_Y, ADDONS_HEIGHT), 0);
    lv_obj_set_style_bg_color(slot, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slot, LV_OPA_COVER, LV_PART_MAIN);
    int rc = 0;

#if MODIFIERS_HEIGHT
    rc = zmk_widget_modifiers_status_init(&mod_widget, slot);
    if (rc == 0) {
        lv_obj_set_pos(zmk_widget_modifiers_status_obj(&mod_widget),
                       panel_x(0, MODIFIERS_HEIGHT) - panel_x(0, ADDONS_HEIGHT), 0);
    }
#endif
#if LOCKS_HEIGHT
    int hid_rc = zmk_widget_hid_indicators_status_init(&hid_widget, slot);
    if (hid_rc == 0) {
        lv_obj_set_pos(zmk_widget_hid_indicators_status_obj(&hid_widget),
                       panel_x(MODIFIERS_HEIGHT, LOCKS_HEIGHT) - panel_x(0, ADDONS_HEIGHT), 0);
    } else if (rc == 0) {
        rc = hid_rc;
    }
#endif
#if RAW_HID_HEIGHT
    int raw_hid_rc = sharp_mip_raw_hid_status_init(&raw_hid_widget, slot);
    if (raw_hid_rc == 0) {
        lv_obj_set_pos(sharp_mip_raw_hid_status_obj(&raw_hid_widget),
                       panel_x(MODIFIERS_HEIGHT + LOCKS_HEIGHT, RAW_HID_HEIGHT) -
                           panel_x(0, ADDONS_HEIGHT),
                       0);
    } else if (rc == 0) {
        rc = raw_hid_rc;
    }
#endif
    return rc;
}
#endif

static void delete_status(lv_event_t *event) {
    compact.mounted = false;
    lv_timer_t *timer = lv_event_get_user_data(event);
    if (timer) {
        lv_timer_del(timer);
    }
}

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
int sharp_mip_style_compact_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#else
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
#endif
    lv_obj_t *obj = lv_obj_create(parent);
    widget->obj = obj;
    if (!obj) {
        return -ENOMEM;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, HEIGHT, WIDTH);
    lv_obj_set_style_bg_color(obj, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);

    if (!create_band(&compact.top, obj, widget->cbuf, 0, ADDONS_Y) ||
        !create_band(&compact.middle, obj, widget->cbuf2, WPM_Y, LOWER_Y - WPM_Y) ||
        !create_band(&compact.lower, obj, widget->cbuf3, LOWER_Y, HEIGHT - LOWER_Y)) {
        lv_obj_clean(obj);
        return -ENOMEM;
    }

    int rc = 0;
#if MODIFIERS_HEIGHT || LOCKS_HEIGHT || RAW_HID_HEIGHT
    rc = mount_addons(obj);
#endif
    memset(compact.wpm, 0, sizeof(compact.wpm));
    compact.next_sample = 0;
    sample_wpm();

    // LVGL runs this timer on ZMK's display queue and pauses it while the panel is idle.
    lv_timer_t *timer = lv_timer_create(refresh, 250, NULL);
    lv_obj_add_event_cb(obj, delete_status, LV_EVENT_DELETE, timer);
    compact.mounted = true;
    widget_compact_status_init();
    return timer ? rc : -ENOMEM;
}

#if !IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
#endif
