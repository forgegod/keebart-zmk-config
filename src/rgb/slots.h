/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdint.h>

#define KEEBART_RGB_SLOT_COUNT 4
#define KEEBART_RGB_EFFECT_COUNT 45
#define KEEBART_RGB_IS_REACTIVE(id) ((id) == 29 || ((id) >= 31 && (id) <= 42))

uint8_t keebart_rgb_slot_effect(unsigned slot);
const char *keebart_rgb_slot_label(unsigned slot);
const char *keebart_rgb_effect_label(unsigned effect);
uint8_t keebart_rgb_brightness(unsigned level, unsigned minimum, unsigned maximum);
uint8_t keebart_rgb_speed(unsigned speed);
