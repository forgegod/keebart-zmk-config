/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

#if defined(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH) || defined(CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH)
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static inline bool sharp_mip_cycle_enabled(uint8_t mask, uint8_t id) {
    return id < 8U && (mask & (1U << id)) != 0;
}

static inline uint8_t sharp_mip_cycle_build(const char *order, const char *const tokens[],
                                            uint8_t capacity, uint8_t enabled, uint8_t cycle[],
                                            void (*warn)(const char *, size_t)) {
    static const char whitespace[] = " \t\n\v\f\r";
    uint8_t added = 0;
    uint8_t count = 0;

    while (*order) {
        const char *end = order + strcspn(order, ",");
        const char *token = order;
        size_t len = end - order;
        while (len && strchr(whitespace, *token)) {
            token++;
            len--;
        }
        while (len && strchr(whitespace, token[len - 1])) {
            len--;
        }

        if (len) {
            uint8_t id = 0;
            while (id < capacity &&
                   (strlen(tokens[id]) != len || memcmp(tokens[id], token, len) != 0)) {
                id++;
            }
            if (id == capacity || !sharp_mip_cycle_enabled(enabled, id)) {
                warn(token, len);
            } else if (!sharp_mip_cycle_enabled(added, id)) {
                cycle[count++] = id;
                added |= 1U << id;
            }
        }
        order = *end ? end + 1 : end;
    }

    for (uint8_t id = 0; id < capacity; id++) {
        if (sharp_mip_cycle_enabled(enabled & ~added, id)) {
            cycle[count++] = id;
        }
    }
    return count;
}

static inline bool sharp_mip_cycle_next(const uint8_t cycle[], uint8_t count, uint8_t current,
                                        uint8_t *next) {
    if (count < 2) {
        return false;
    }
    for (uint8_t i = 0; i < count; i++) {
        if (cycle[i] == current) {
            *next = cycle[(i + 1U) % count];
            return true;
        }
    }
    return false;
}

static inline bool sharp_mip_cycle_restore_valid(const uint8_t record[], size_t len,
                                                 uint8_t boot_preset, uint8_t enabled) {
    return (len == 1 || (len == 2 && record[1] == boot_preset)) &&
           sharp_mip_cycle_enabled(enabled, record[0]);
}
#endif

#if defined(CONFIG_SHARP_MIP_WIDGET_STATUS) &&                                                    \
    (!defined(CONFIG_ZMK_SPLIT) || defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))
#include <lvgl.h>
#include <zephyr/kernel.h>
#include "util.h"

struct zmk_widget_status {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_color_t cbuf[CANVAS_SIZE * CANVAS_SIZE];
    lv_color_t cbuf2[CANVAS_SIZE * CANVAS_SIZE];
    lv_color_t cbuf3[CANVAS_SIZE * CANVAS_SIZE];
    struct status_state state;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);

#if IS_ENABLED(CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH)
enum sharp_mip_central_style {
    SHARP_MIP_CENTRAL_STYLE_ID_DEFAULT = 0,
    SHARP_MIP_CENTRAL_STYLE_ID_STRATA,
    SHARP_MIP_CENTRAL_STYLE_ID_COMPACT,
    SHARP_MIP_CENTRAL_STYLE_ID_WPM_GAUGE,
    SHARP_MIP_CENTRAL_STYLE_ID_BATTERY_MINIMAL,
    SHARP_MIP_CENTRAL_STYLE_ID_BOLD_TYPE,
    SHARP_MIP_CENTRAL_STYLE_COUNT,
};

int sharp_mip_style_default_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_strata_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_compact_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_wpm_gauge_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_battery_minimal_init(struct zmk_widget_status *widget, lv_obj_t *parent);
int sharp_mip_style_bold_type_init(struct zmk_widget_status *widget, lv_obj_t *parent);

int sharp_mip_central_style_next(void);
#endif
#endif
