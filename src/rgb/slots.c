/* SPDX-License-Identifier: MIT */

#include "slots.h"

static const uint8_t effects[KEEBART_RGB_SLOT_COUNT] = {
    CONFIG_KEEBART_RGB_SLOT_0, CONFIG_KEEBART_RGB_SLOT_1,
    CONFIG_KEEBART_RGB_SLOT_2, CONFIG_KEEBART_RGB_SLOT_3,
};

static const char labels[KEEBART_RGB_EFFECT_COUNT][10] = {
    [0] = "OFF",
    [1] = "NONE",
    [2] = "SOLID",
    [3] = "ACCENT",
    [4] = "GRAD Y",
    [5] = "GRAD X",
    [6] = "BREATHE",
    [7] = "BAND S",
    [8] = "BAND V",
    [9] = "PIN S",
    [10] = "PIN V",
    [11] = "SPIRL S",
    [12] = "SPIRL V",
    [13] = "CYC ALL",
    [14] = "CYC X",
    [15] = "CYC Y",
    [16] = "CYC OUT",
    [17] = "CYC RAD",
    [18] = "CYC DUAL",
    [19] = "PINWHEEL",
    [20] = "SPIRAL",
    [21] = "BEACON",
    [22] = "RAIN BCN",
    [23] = "DUAL PIN",
    [24] = "TWINKLE",
    [25] = "C TWINKL",
    [26] = "HUE WAVE",
    [27] = "HUE PULS",
    [28] = "HUE FLOW",
    [29] = "HEATMAP",
    [30] = "RAIN",
    [31] = "REACT",
    [32] = "REACT H",
    [33] = "WIDE",
    [34] = "M WIDE",
    [35] = "CROSS",
    [36] = "M CROSS",
    [37] = "NEXUS",
    [38] = "M NEXUS",
    [39] = "SPLASH",
    [40] = "M SPLASH",
    [41] = "SOL SPL",
    [42] = "M SOL SP",
    [43] = "JELLY BN",
    [44] = "SHIMMER",
};

uint8_t keebart_rgb_slot_effect(unsigned slot) {
    return slot < KEEBART_RGB_SLOT_COUNT ? effects[slot] : 0;
}

const char *keebart_rgb_effect_label(unsigned effect) {
    return effect < KEEBART_RGB_EFFECT_COUNT ? labels[effect] : labels[0];
}

const char *keebart_rgb_slot_label(unsigned slot) {
    return keebart_rgb_effect_label(keebart_rgb_slot_effect(slot));
}

uint8_t keebart_rgb_brightness(unsigned level, unsigned minimum, unsigned maximum) {
    /* Map stock 0..100 to the configured interval, then convert to PWM. */
    unsigned percent = minimum + (maximum - minimum) * level / 100;
    return percent * UINT8_MAX / 100;
}

uint8_t keebart_rgb_speed(unsigned speed) {
    return ((speed - 1) * UINT8_MAX + 2) / 4;
}
