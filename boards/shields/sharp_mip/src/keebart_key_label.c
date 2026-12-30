/* SPDX-License-Identifier: MIT */

#include "keebart_key_label.h"

void keebart_copy_ascii_bounded(char *dst, size_t dst_size, const char *src) {
    if (dst == NULL || dst_size == 0) {
        return;
    }

    size_t i = 0;
    while (i < dst_size - 1 && src != NULL && src[i] != '\0') {
        unsigned char byte = (unsigned char)src[i];
        dst[i] = byte >= 0x20 && byte <= 0x7e ? (char)byte : '?';
        i++;
    }
    dst[i] = '\0';
}

static const char *keyboard_label(uint32_t id) {
    static const char keys[][5] = {
        /* 0x28 */ "ENT", "ESC", "BSPC", "TAB", "SPC",
        /* 0x2d */ "-", "=", "[", "]", "\\", "", ";", "'", "`", ",", ".", "/",
        /* 0x39 */ "CAPS", "F1", "F2", "F3", "F4", "F5", "F6",
        /* 0x40 */ "F7", "F8", "F9", "F10", "F11", "F12",
    };
    static const char navigation[][5] = {
        "HOME", "PGUP", "DEL", "END", "PGDN", "RGHT", "LEFT", "DOWN", "UP",
    };
    static const char modifiers[][5] = {
        "LCTL", "LSFT", "LALT", "LGUI", "RCTL", "RSFT", "RALT", "RGUI",
    };

    if (id >= 0x28 && id <= 0x45) {
        return keys[id - 0x28];
    }
    if (id >= 0x4a && id <= 0x52) {
        return navigation[id - 0x4a];
    }
    if (id >= 0xe0 && id <= 0xe7) {
        return modifiers[id - 0xe0];
    }
    return "";
}

static const char *consumer_label(uint32_t id) {
    switch (id) {
    case 0xb0: /* Play */
    case 0xcd: /* Play/Pause */
        return "PLAY";
    case 0xb5:
        return "NEXT";
    case 0xb6:
        return "PREV";
    case 0xe2:
        return "MUTE";
    case 0xe9:
        return "VOL+";
    case 0xea:
        return "VOL-";
    default:
        return "";
    }
}

void keebart_format_key_label(uint16_t usage_page, uint32_t usage_id, char *out, size_t out_size) {
    const char *label = "";
    char symbol[2] = {0};

    if (usage_page == 0x07) {
        if (usage_id >= 0x04 && usage_id <= 0x27) {
            symbol[0] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890"[usage_id - 0x04];
            label = symbol;
        } else {
            label = keyboard_label(usage_id);
        }
    } else if (usage_page == 0x0c) {
        label = consumer_label(usage_id);
    }
    keebart_copy_ascii_bounded(out, out_size, label);
}
