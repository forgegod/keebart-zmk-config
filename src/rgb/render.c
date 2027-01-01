/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Keebart */

#include "render.h"
#include "slots.h"
#include <math.h>
#include <string.h>
#include "coordinates.h"
#define TAU 6.28318530718f
static float clamp(float v) { return fminf(1, fmaxf(0, v)); }
static float wave(float v) {
    v -= floorf(v);
    return (sinf(v * TAU) + 1) * .5f;
}
static float fourth_power(float v) {
    float square = v * v;
    return square * square;
}
static float eighth_power(float v) {
    float fourth = fourth_power(v);
    return fourth * fourth;
}
static float angle(float x, float y) { return atan2f(y - .14f, x - .5f) / TAU; }
static float radius(float x, float y) { return hypotf(x - .5f, y - .14f); }
static uint8_t hue(float v) {
    v = fmodf(v, 256);
    if (v < 0)
        v += 256;
    return (unsigned)v;
}
static void hsv(uint8_t h, uint8_t s, uint8_t v, uint8_t out[3]) {
    if (!s) {
        memset(out, v, 3);
        return;
    }
    unsigned region = h * 6 / 255, rem = (h * 2 - region * 85) * 3;
    uint8_t p = (v * (255 - s)) >> 8, q = (v * (255 - ((s * rem) >> 8))) >> 8,
            t = (v * (255 - ((s * (255 - rem)) >> 8))) >> 8;
    switch (region) {
    case 0:
    case 6:
        out[0] = v;
        out[1] = t;
        out[2] = p;
        break;
    case 1:
        out[0] = q;
        out[1] = v;
        out[2] = p;
        break;
    case 2:
        out[0] = p;
        out[1] = v;
        out[2] = t;
        break;
    case 3:
        out[0] = p;
        out[1] = q;
        out[2] = v;
        break;
    case 4:
        out[0] = t;
        out[1] = p;
        out[2] = v;
        break;
    default:
        out[0] = v;
        out[1] = p;
        out[2] = q;
    }
}
void ks_render_press(struct ks_renderer *s, unsigned p, int64_t now) {
    if (p >= KS_KEYS)
        return;
    s->hits[s->next++ % 32] = (struct ks_hit){p, now + 1};
}
/* The original clock advances at .18 + speed / 180 turns per second.
 * Reduce in integer time before converting to float. At 32000 turns, the
 * 256-value hues and the twinkle step's 1000/256/128-value cycles all repeat. */
struct ks_phase ks_render_phase(const struct ks_effect *effect, int64_t elapsed) {
    static const uint64_t ticks_per_turn = 900000;
    uint64_t ticks = ((uint64_t)elapsed % (32000 * ticks_per_turn)) * (162 + 5 * effect->speed);
    unsigned hue_per_turn = 255;
    if (effect->id == 13) {
        hue_per_turn = 80;
    } else if (effect->id == 28) {
        hue_per_turn = 100;
    }

    return (struct ks_phase){
        .turn = (ticks % ticks_per_turn) / (float)ticks_per_turn,
        .hue = ((ticks * hue_per_turn) % (256 * ticks_per_turn)) / (float)ticks_per_turn,
        .twinkle_steps = ((ticks / ticks_per_turn) * 2) % 32000,
    };
}
void ks_render_pixel(const struct ks_renderer *r, const struct ks_effect *c, unsigned p,
                     int64_t now, const struct ks_phase *phase, uint8_t out[3]) {
    unsigned id = c->id;
    float speed = c->speed, h = c->hue, v = c->brightness;
    uint8_t s = c->saturation;
    float x = xy[p][0] / 224.f, y = xy[p][1] / 224.f, t = phase->turn;
    if (id < 2) {
        memset(out, 0, 3);
        return;
    }
    if (KEEBART_RGB_IS_REACTIVE(id)) {
        float strength = 0, chosen_dy = 0, chosen_age = 0, chosen_distance = 0;
        bool multi = id == 29 || id == 34 || id == 36 || id == 38 || id == 40 || id == 42;
        for (unsigned n = 0; n < (multi ? 32U : 1U); n++) {
            struct ks_hit hit = r->hits[(r->next + 31 - n) % 32];
            if (!hit.at)
                continue;
            float age = (now - (hit.at - 1)) * .001f * (.65f + speed / 200.f);
            if (age < 0 || age > 4)
                continue;
            float dx = x - xy[hit.position][0] / 224.f, dy = y - xy[hit.position][1] / 224.f,
                  d = hypotf(dx, dy), fade = clamp(1 - age / 1.8f), a = 0;
            switch (id) {
            case 29:
                a = expf(-age / 1.2f) * expf(-d * d / .006f);
                break;
            case 31:
            case 32:
                a = p == hit.position ? fade : 0;
                break;
            case 33:
            case 34:
                a = clamp(1 - d / .32f) * fade;
                break;
            case 35:
            case 36:
                a = clamp(1 - fminf(fabsf(dx), fabsf(dy)) / .035f) * clamp(1 - d / .65f) * fade;
                break;
            case 37:
            case 38:
                a = clamp(1 - fminf(fabsf(dx), fabsf(dy)) / .035f) *
                    clamp(1 - fabsf(d - age * .45f) / .12f) * fade;
                break;
            default:
                a = clamp(1 - fabsf(d - age * .45f) / .07f) * fade;
            }
            if (id == 29)
                strength += a;
            else if (a > strength) {
                strength = a;
                chosen_dy = dy;
                chosen_age = age;
                chosen_distance = d;
            }
        }
        if (id == 29) {
            strength = clamp(strength);
            h = fmaxf(0, 85 - strength * 85);
            s = 255;
        }
        if (id == 32)
            h += chosen_age * 25;
        if (id == 37 || id == 38)
            h += chosen_dy * 200;
        if (id == 39 || id == 40) {
            h = chosen_distance * 510 - chosen_age * 90;
            s = 255;
        }
        v *= clamp(strength);
    } else {
        switch (id) {
        case 2:
            break;
        case 3:
            if (p >= 40)
                h += speed;
            break;
        case 4:
            h += y * speed * 3.5f;
            break;
        case 5:
            h += x * speed;
            break;
        case 6:
            v *= wave(t);
            break;
        case 7:
            s = 255 * wave(x - t);
            break;
        case 8:
            v *= wave(x - t);
            break;
        case 9:
            s = 255 * wave(angle(x, y) - t);
            break;
        case 10:
            v *= wave(angle(x, y) - t);
            break;
        case 11:
            s = 255 * wave(angle(x, y) + radius(x, y) * 3 - t);
            break;
        case 12:
            v *= wave(angle(x, y) + radius(x, y) * 3 - t);
            break;
        case 13:
            h = phase->hue;
            break;
        case 14:
            h = x * 255 - phase->hue;
            break;
        case 15:
            h = y * 3.5f * 255 - phase->hue;
            break;
        case 16:
            h = (fabsf(x - .5f) + y) * 255 - phase->hue;
            break;
        case 17:
            h = radius(x, y) * 255 - phase->hue;
            break;
        case 18:
            h = fminf(hypotf(x - .25f, y - .14f), hypotf(x - .75f, y - .14f)) * 255 - phase->hue;
            break;
        case 19:
            h = angle(x, y) * 255 - phase->hue;
            break;
        case 20:
            h = (angle(x, y) + radius(x, y) * 3) * 255 - phase->hue;
            break;
        case 21:
            v *= fourth_power(wave(angle(x, y) * 2 - t));
            break;
        case 22: {
            float a = angle(x, y);
            h += a * 255 - phase->hue;
            v *= fourth_power(wave(a * 2 - t));
            break;
        }
        case 23:
            h = atan2f(y - .14f, x < .5f ? x - .25f : x - .75f) / TAU * 255 - phase->hue;
            break;
        case 24:
        case 25:
        case 43:
        case 44: {
            unsigned cell = (unsigned)(x * 13) + 17 * (unsigned)(y * 14);
            unsigned step = phase->twinkle_steps + (unsigned)(t * 2 + cell * .618f);
            unsigned shimmer = (cell * 381 + step * 173) % 1000;
            v *= eighth_power(wave(shimmer / 1000.f));
            if (id == 25 || id == 43) {
                h = (step * 73 + cell * 29) % 256;
                if (id == 43)
                    s = 127 + (step * 37 + cell * 11) % 128;
            }
            if (id == 44)
                v *= wave(x * 8 + y * 12 - t);
            break;
        }
        case 26:
            h += wave(t) * 80;
            break;
        case 27:
            h += wave(t + x) * 100;
            break;
        case 28:
            h += x * 100 - phase->hue;
            break;
        case 30:
            h = 85;
            s = 255;
            v *= eighth_power(wave(y * 3.5f - t + x * 3));
            break;
        default:
            memset(out, 0, 3);
            return;
        }
    }
    hsv(hue(h), s, (uint8_t)v, out);
}
