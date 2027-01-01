/* SPDX-License-Identifier: MIT */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "render.h"
#include "slots.h"

static void test_slots(void) {
    const unsigned configured[] = {4, 29, 0, 14};
    for (unsigned slot = 0; slot < KEEBART_RGB_SLOT_COUNT; slot++) {
        assert(keebart_rgb_slot_effect(slot) == configured[slot]);
        assert(strcmp(keebart_rgb_slot_label(slot),
                      keebart_rgb_effect_label(configured[slot])) == 0);
    }
    assert(strcmp(keebart_rgb_slot_label(0), "GRAD Y") == 0);
    assert(strcmp(keebart_rgb_slot_label(3), "CYC X") == 0);
    assert(strcmp(keebart_rgb_slot_label(4), "OFF") == 0);

    for (unsigned id = 0; id < KEEBART_RGB_EFFECT_COUNT; id++) {
        const char *label = keebart_rgb_effect_label(id);
        /* Eight 8-pixel characters fit the 68-pixel overlay. */
        assert(strlen(label) > 0 && strlen(label) <= 8);
        assert(strspn(label, "ABCDEFGHIJKLMNOPQRSTUVWXYZ ") == strlen(label));
    }
}

static void test_scaling(void) {
    assert(keebart_rgb_brightness(0, 0, 100) == 0);
    assert(keebart_rgb_brightness(100, 0, 100) == 255);
    assert(keebart_rgb_brightness(0, 5, 30) == 12);
    assert(keebart_rgb_brightness(50, 5, 30) == 43);
    assert(keebart_rgb_brightness(100, 5, 30) == 76);
    assert(keebart_rgb_brightness(85, 30, 30) == 76);
    assert(keebart_rgb_brightness(100, 0, 0) == 0);

    const uint8_t expected[] = {0, 64, 128, 191, 255};
    for (unsigned speed = 1; speed <= 5; speed++) {
        assert(keebart_rgb_speed(speed) == expected[speed - 1]);
    }
}

static void test_geometry(void) {
    bool seen[KS_KEYS] = {false};
    for (unsigned i = 0; i < KS_KEYS; i++) {
        unsigned position = ks_led_positions[i];
        assert(position < KS_KEYS && !seen[position]);
        seen[position] = true;
    }
    for (unsigned i = 0; i < KS_HALF_LEDS; i++) {
        assert(ksh_led(false, i) == i);
    }
    assert(ksh_led(false, KS_HALF_LEDS) == KS_NO_LED);

#if !defined(KEEBART_RGB_GEOMETRY_SOFLE)
    for (unsigned i = 0; i < KS_HALF_LEDS; i++) {
        unsigned expected = i < 18 ? i : i + 3;
        assert(ksh_led(true, i) == (expected < KS_HALF_LEDS ? expected : KS_NO_LED));
    }
#endif
}

static void render_at(const struct ks_renderer *renderer, const struct ks_effect *effect,
                      unsigned position, int64_t now, uint8_t rgb[3]) {
    const struct ks_phase phase = ks_render_phase(effect, now);
    ks_render_pixel(renderer, effect, position, now, &phase, rgb);
}

static void test_renderer(void) {
    const uint8_t off[3] = {0};
    uint8_t left[3], right[3];
    struct ks_renderer renderer = {0};
    struct ks_effect effect = {.id = 31, .brightness = 76, .saturation = 255, .speed = 128};
    unsigned position = ks_led_positions[0];

    render_at(&renderer, &effect, position, 0, left);
    assert(memcmp(left, off, sizeof(left)) == 0);
    ks_render_press(&renderer, KS_KEYS, 0);
    assert(renderer.next == 0);
    ks_render_press(&renderer, position, 0);
    render_at(&renderer, &effect, position, 0, left);
    assert(left[0] == 76);
    render_at(&renderer, &effect, ks_led_positions[KS_HALF_LEDS], 0, right);
    assert(memcmp(right, off, sizeof(right)) == 0);
    render_at(&renderer, &effect, position, 5000, left);
    assert(memcmp(left, off, sizeof(left)) == 0);

    effect.id = 14;
    render_at(&renderer, &effect, position, 500, left);
    render_at(&renderer, &effect, ks_led_positions[KS_HALF_LEDS], 500, right);
    assert(memcmp(left, right, sizeof(left)) != 0);

    for (unsigned id = 0; id < KEEBART_RGB_EFFECT_COUNT; id++) {
        effect.id = id;
        for (unsigned p = 0; p < KS_KEYS; p++) {
            for (int64_t elapsed = 0; elapsed <= 2000; elapsed += 50) {
                render_at(&renderer, &effect, p, elapsed, left);
                for (unsigned channel = 0; channel < 3; channel++) {
                    assert(left[channel] <= effect.brightness);
                }
            }
        }
    }
}

static void test_long_uptime(void) {
    const int64_t elapsed_ms[] = {300000, 1500000000};
    /* This elapsed period includes a whole number of each effect's color,
     * wave and twinkle cycles at all stock speeds. */
    const int64_t period_ms = INT64_C(28800000000);
    struct ks_effect effect = {.id = 6, .brightness = 76, .speed = 128};
    uint8_t pixel[3], repeated[3];

    render_at(NULL, &effect, 0, elapsed_ms[0], pixel);
    assert(pixel[0] >= 69 && pixel[0] <= 71);
    render_at(NULL, &effect, 0, elapsed_ms[1], pixel);
    assert(pixel[0] >= 4 && pixel[0] <= 6);
    render_at(NULL, &effect, 0, elapsed_ms[1] + 50, repeated);
    assert(repeated[0] < pixel[0]);

    for (unsigned speed = 1; speed <= 5; speed++) {
        effect.speed = keebart_rgb_speed(speed);
        effect.hue = 151;
        effect.saturation = 255;
        for (unsigned id = 2; id < KEEBART_RGB_EFFECT_COUNT; id++) {
            if (KEEBART_RGB_IS_REACTIVE(id)) {
                continue;
            }
            effect.id = id;
            for (unsigned i = 0; i < sizeof(elapsed_ms) / sizeof(*elapsed_ms); i++) {
                int64_t elapsed = elapsed_ms[i];
                struct ks_phase phase = ks_render_phase(&effect, elapsed);
                struct ks_phase later = ks_render_phase(&effect, elapsed + period_ms);
                assert(phase.turn >= 0.f && phase.turn < 1.f);
                assert(phase.hue >= 0.f && phase.hue < 256.f);
                assert(phase.turn != ks_render_phase(&effect, elapsed + 1).turn);
                for (unsigned position = 0; position < KS_KEYS; position++) {
                    ks_render_pixel(NULL, &effect, position, elapsed, &phase, pixel);
                    ks_render_pixel(NULL, &effect, position, elapsed + period_ms, &later, repeated);
                    assert(memcmp(pixel, repeated, sizeof(pixel)) == 0);
                    assert(pixel[0] <= effect.brightness && pixel[1] <= effect.brightness &&
                           pixel[2] <= effect.brightness);
                }
            }
        }
    }
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--catalog") == 0) {
        for (unsigned id = 0; id < KEEBART_RGB_EFFECT_COUNT; id++) {
            printf("%u\t%s\t%d\n", id, keebart_rgb_effect_label(id), KEEBART_RGB_IS_REACTIVE(id));
        }
        return 0;
    }
    test_slots();
    test_scaling();
    test_geometry();
    test_renderer();
    test_long_uptime();
    puts("Spatial RGB host checks passed");
    return 0;
}
