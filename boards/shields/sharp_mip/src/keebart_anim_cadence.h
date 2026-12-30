/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stdint.h>

enum keebart_anim_mode {
    KEEBART_ANIM_EVENTS,
    KEEBART_ANIM_BALANCED,
    KEEBART_ANIM_ALWAYS,
};

enum keebart_activity_level {
    KEEBART_ACT_ACTIVE,
    KEEBART_ACT_IDLE,
    KEEBART_ACT_SLEEP,
};

/* Unsigned subtraction tolerates rollover for intervals shorter than 2^32 ms. */
static inline uint32_t keebart_elapsed_ms(uint32_t now_ms, uint32_t last_ms) {
    return now_ms - last_ms;
}

/* A zero delay means wait for an event without arming a timer. */
static inline uint32_t keebart_anim_next_delay_ms(enum keebart_anim_mode mode,
                                                  enum keebart_activity_level activity,
                                                  uint32_t idle_ms, bool blank_on_idle) {
    switch (mode) {
    case KEEBART_ANIM_ALWAYS:
        if (activity == KEEBART_ACT_ACTIVE || (activity == KEEBART_ACT_IDLE && !blank_on_idle)) {
            return 100u;
        }
        return 0u;
    case KEEBART_ANIM_BALANCED:
        if (activity != KEEBART_ACT_ACTIVE || idle_ms >= 60000u) {
            return 0u;
        }
        return idle_ms < 10000u ? 100u : 500u;
    case KEEBART_ANIM_EVENTS:
    default:
        return 0u;
    }
}
