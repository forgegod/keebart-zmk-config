/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Keebart */

#pragma once

#include "geometry.h"

struct ks_hit {
    uint8_t position;
    int64_t at;
};

struct ks_renderer {
    struct ks_hit hits[32];
    unsigned next;
};

struct ks_effect {
    uint8_t id;
    uint8_t speed;
    uint8_t hue;
    uint8_t saturation;
    uint8_t brightness;
};

struct ks_phase {
    float turn;
    float hue;
    uint16_t twinkle_steps;
};

struct ks_phase ks_render_phase(const struct ks_effect *effect, int64_t elapsed);
void ks_render_press(struct ks_renderer *renderer, unsigned position, int64_t now);
void ks_render_pixel(const struct ks_renderer *renderer, const struct ks_effect *effect,
                     unsigned position, int64_t now, const struct ks_phase *phase, uint8_t rgb[3]);
extern const uint8_t ks_led_positions[KS_KEYS];
