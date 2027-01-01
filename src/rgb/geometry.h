/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Keebart */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#if defined(KEEBART_RGB_GEOMETRY_SOFLE)
#define KS_KEYS 60
#elif defined(KEEBART_RGB_GEOMETRY_PIANTOR)
#define KS_KEYS 42
#elif defined(KEEBART_RGB_GEOMETRY_CORNE)
#define KS_KEYS 46
#else
#error "Keebart spatial RGB requires a board geometry"
#endif

#define KS_HALF_LEDS (KS_KEYS / 2)
#define KS_NO_LED UINT8_MAX

/* Five-column chains drop the three outer-column LEDs after LED 17. */
static inline uint8_t ksh_led(bool compact, unsigned index) {
    unsigned count = KS_HALF_LEDS - (compact ? 3 : 0);
    if (index >= count) {
        return KS_NO_LED;
    }
    return compact && index >= 18 ? index + 3 : index;
}
