/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/sys/util.h>

#define SHARP_MIP_RAW_HID_REPORT_SIZE 32
#define SHARP_MIP_RAW_HID_LAYOUT_SIZE 9

enum sharp_mip_raw_hid_field {
    SHARP_MIP_RAW_HID_HAS_TIME = BIT(0),
    SHARP_MIP_RAW_HID_HAS_VOLUME = BIT(1),
    SHARP_MIP_RAW_HID_HAS_LAYOUT = BIT(2),
    SHARP_MIP_RAW_HID_HAS_WEATHER = BIT(3),
    SHARP_MIP_RAW_HID_HAS_PLAYBACK = BIT(4),
};

struct sharp_mip_raw_hid_state {
    bool connected;
    uint8_t fields;
    uint8_t hour;
    uint8_t minute;
    uint8_t volume;
    uint8_t layout_index;
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT)
    char layout[SHARP_MIP_RAW_HID_LAYOUT_SIZE];
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER)
    int8_t temperature;
#endif
#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA)
    char artist[31];
    char title[31];
    char compact_media[9];
    uint16_t duration;
    uint16_t position;
    uint8_t playback_status;
#endif
};

/* Update one field of a caller-owned state. A rejected report leaves it untouched. */
bool sharp_mip_raw_hid_parse_report(struct sharp_mip_raw_hid_state *state, const uint8_t *buf,
                                    size_t len);

/* Copy the current session, or a zeroed state when USB or the host stream is unavailable. */
void sharp_mip_raw_hid_get_snapshot(struct sharp_mip_raw_hid_state *out);
