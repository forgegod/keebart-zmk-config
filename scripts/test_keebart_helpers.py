#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile and run the Sharp MIP helper tests without a firmware build."""

import subprocess
import tempfile
from pathlib import Path

SHIELD = Path(__file__).resolve().parents[1] / "boards/shields/sharp_mip"
SRC = SHIELD / "src"

HARNESS = r"""
/* SPDX-License-Identifier: MIT */
#include "keebart_key_label.h"
#include "keebart_anim_cadence.h"
#include "status.h"

#include <assert.h>
#include <string.h>

static void test_ascii(void) {
    keebart_copy_ascii_bounded(NULL, 4, "Base");
    char out[24];
    keebart_copy_ascii_bounded(out, sizeof(out), " ~\x1f\t\x7f\x80\xffZ");
    assert(strcmp(out, " ~?????Z") == 0);
    keebart_copy_ascii_bounded(out, sizeof(out), "");
    assert(out[0] == '\0');
    out[0] = 'x';
    keebart_copy_ascii_bounded(out, sizeof(out), NULL);
    assert(out[0] == '\0');

    char guard[] = "!xxxxx!";
    keebart_copy_ascii_bounded(guard + 1, 0, "Layer");
    assert(strcmp(guard, "!xxxxx!") == 0);
    keebart_copy_ascii_bounded(guard + 1, 1, "Layer");
    assert(guard[1] == '\0' && guard[2] == 'x');
    keebart_copy_ascii_bounded(guard + 1, 5, "Layer");
    assert(strcmp(guard + 1, "Laye") == 0);
    assert(guard[0] == '!' && guard[6] == '!');
}

static void check_label(uint16_t page, uint32_t id, const char *expected) {
    const size_t capacities[] = {0, 1, 2, 3, 4, 5, 24};
    for (size_t i = 0; i < sizeof(capacities) / sizeof(capacities[0]); i++) {
        size_t size = capacities[i];
        char guard[26];
        memset(guard, '!', sizeof(guard));
        char *out = guard + 1;
        keebart_format_key_label(page, id, out, size);
        assert(guard[0] == '!' && out[size] == '!');
        if (size > 0) {
            size_t len = strlen(expected);
            if (len >= size) {
                len = size - 1;
            }
            assert(memcmp(out, expected, len) == 0 && out[len] == '\0');
        }
    }
}

static void test_labels(void) {
    keebart_format_key_label(0x07, 0x04, NULL, 4);
    for (unsigned i = 0; i < 26; i++) {
        char letter[] = {(char)('A' + i), '\0'};
        check_label(0x07, 0x04 + i, letter);
    }
    for (unsigned i = 0; i < 10; i++) {
        char digit[] = {(char)('0' + i), '\0'};
        check_label(0x07, i == 0 ? 0x27 : 0x1e + i - 1, digit);
    }

    static const struct {
        uint32_t id;
        const char *label;
    } keys[] = {
        {0x28, "ENT"}, {0x29, "ESC"}, {0x2a, "BSPC"}, {0x2b, "TAB"}, {0x2c, "SPC"},
        {0x2d, "-"}, {0x2e, "="}, {0x2f, "["}, {0x30, "]"}, {0x31, "\\"},
        {0x33, ";"}, {0x34, "'"}, {0x35, "\x60"}, {0x36, ","}, {0x37, "."}, {0x38, "/"},
        {0x39, "CAPS"}, {0x3a, "F1"}, {0x3b, "F2"}, {0x3c, "F3"}, {0x3d, "F4"},
        {0x3e, "F5"}, {0x3f, "F6"}, {0x40, "F7"}, {0x41, "F8"}, {0x42, "F9"},
        {0x43, "F10"}, {0x44, "F11"}, {0x45, "F12"},
        {0x4a, "HOME"}, {0x4b, "PGUP"}, {0x4c, "DEL"}, {0x4d, "END"}, {0x4e, "PGDN"},
        {0x4f, "RGHT"}, {0x50, "LEFT"}, {0x51, "DOWN"}, {0x52, "UP"},
        {0xe0, "LCTL"}, {0xe1, "LSFT"}, {0xe2, "LALT"}, {0xe3, "LGUI"},
        {0xe4, "RCTL"}, {0xe5, "RSFT"}, {0xe6, "RALT"}, {0xe7, "RGUI"},
    };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        check_label(0x07, keys[i].id, keys[i].label);
    }

    check_label(0x0c, 0xb0, "PLAY");
    check_label(0x0c, 0xcd, "PLAY");
    check_label(0x0c, 0xb5, "NEXT");
    check_label(0x0c, 0xb6, "PREV");
    check_label(0x0c, 0xe2, "MUTE");
    check_label(0x0c, 0xe9, "VOL+");
    check_label(0x0c, 0xea, "VOL-");
    check_label(0x0c, 0x04, "");
    check_label(0x07, 0x03, "");
    check_label(0x07, 0x32, "");
    check_label(0x07, 0x46, "");
    check_label(0x07, 0xe8, "");
    check_label(0x07, 0x10004, "");
    check_label(0x0107, 0x04, "");
}

static void test_cadence(void) {
    assert(keebart_elapsed_ms(42, 42) == 0);
    assert(keebart_elapsed_ms(6042, 42) == 6000);
    assert(keebart_elapsed_ms(0, UINT32_MAX) == 1);
    assert(keebart_elapsed_ms(9000, UINT32_MAX - 999) == 10000);

    static const struct {
        uint32_t idle_ms;
        uint32_t balanced_active_ms;
    } cases[] = {
        {0, 100}, {9999, 100}, {10000, 500}, {59999, 500}, {60000, 0}, {UINT32_MAX, 0},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        uint32_t t = cases[i].idle_ms;
        for (int blank = 0; blank <= 1; blank++) {
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_EVENTS, KEEBART_ACT_ACTIVE, t, blank) == 0);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_EVENTS, KEEBART_ACT_IDLE, t, blank) == 0);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_EVENTS, KEEBART_ACT_SLEEP, t, blank) == 0);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_BALANCED, KEEBART_ACT_ACTIVE, t, blank)
                   == cases[i].balanced_active_ms);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_BALANCED, KEEBART_ACT_IDLE, t, blank) == 0);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_BALANCED, KEEBART_ACT_SLEEP, t, blank) == 0);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_ALWAYS, KEEBART_ACT_ACTIVE, t, blank) == 100);
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_ALWAYS, KEEBART_ACT_IDLE, t, blank)
                   == (blank ? 0u : 100u));
            assert(keebart_anim_next_delay_ms(KEEBART_ANIM_ALWAYS, KEEBART_ACT_SLEEP, t, blank) == 0);
        }
    }
}

static const char *warnings[4];
static size_t warning_lengths[4];
static size_t warning_count;

static void record_warning(const char *token, size_t len) {
    assert(warning_count < sizeof(warnings) / sizeof(warnings[0]));
    warnings[warning_count] = token;
    warning_lengths[warning_count++] = len;
}

static void test_cycle_order(void) {
    static const char *const central[] = {
        "default", "strata", "compact", "wpm_gauge", "battery_minimal", "bold_type",
    };
    static const char *const peripheral[] = {"balloon", "mountain", "urchin_loop"};
    uint8_t bounded[] = {99, 0, 0, 0, 0, 0, 0, 99};
    uint8_t *cycle = bounded + 1;

    uint8_t count = sharp_mip_cycle_build("", central, 6, 0x3f, cycle, record_warning);
    assert(count == 6 && warning_count == 0);
    assert(memcmp(cycle, (uint8_t[]){0, 1, 2, 3, 4, 5}, count) == 0);
    count = sharp_mip_cycle_build("", peripheral, 3, 0x03, cycle, record_warning);
    assert(count == 2 && cycle[0] == 0 && cycle[1] == 1 && warning_count == 0);

    const char custom[] = " \tcompact\r , strata, compact,default_extra, ,BOLD_TYPE,\vbold_type\n";
    count = sharp_mip_cycle_build(custom, central, 6, 0x35, cycle, record_warning);
    assert(count == 4 && warning_count == 3);
    assert(memcmp(cycle, (uint8_t[]){2, 5, 0, 4}, count) == 0);
    assert(warning_lengths[0] == 6 && memcmp(warnings[0], "strata", 6) == 0);
    assert(warning_lengths[1] == 13 && memcmp(warnings[1], "default_extra", 13) == 0);
    assert(warning_lengths[2] == 9 && memcmp(warnings[2], "BOLD_TYPE", 9) == 0);
    assert(bounded[0] == 99 && bounded[7] == 99);

    uint8_t next = 99;
    assert(sharp_mip_cycle_next(cycle, count, 0, &next) && next == 4);
    assert(sharp_mip_cycle_next(cycle, count, 4, &next) && next == 2);
    assert(!sharp_mip_cycle_next(cycle, count, 3, &next) && next == 2);

    warning_count = 0;
    count = sharp_mip_cycle_build(",urchin_loop,mountain,urchin_loop,balloon,", peripheral, 3,
                                  0x06, cycle, record_warning);
    assert(count == 2 && cycle[0] == 2 && cycle[1] == 1 && warning_count == 1);
    assert(warning_lengths[0] == 7 && memcmp(warnings[0], "balloon", 7) == 0);
    assert(sharp_mip_cycle_next(cycle, count, 2, &next) && next == 1);
    assert(sharp_mip_cycle_next(cycle, count, 1, &next) && next == 2);

    count = sharp_mip_cycle_build("", peripheral, 3, 0x04, cycle, record_warning);
    assert(count == 1 && cycle[0] == 2 && !sharp_mip_cycle_next(cycle, count, 2, &next));
    count = sharp_mip_cycle_build("", peripheral, 3, 0, cycle, record_warning);
    assert(count == 0 && !sharp_mip_cycle_next(cycle, count, 2, &next) && next == 2);
}

static void test_cycle_settings(void) {
    const uint8_t legacy[] = {2};
    assert(sharp_mip_cycle_restore_valid(legacy, sizeof(legacy), 0, 0x07));
    assert(!sharp_mip_cycle_restore_valid(legacy, sizeof(legacy), 0, 0x03));

    const uint8_t central[] = {4, 0};
    assert(sharp_mip_cycle_restore_valid(central, sizeof(central), 0, 0x35));
    assert(!sharp_mip_cycle_restore_valid(central, sizeof(central), 2, 0x35));
    assert(!sharp_mip_cycle_restore_valid(central, sizeof(central), 0, 0x25));

    const uint8_t random_boot[] = {2, UINT8_MAX};
    assert(sharp_mip_cycle_restore_valid(random_boot, sizeof(random_boot), UINT8_MAX, 0x07));
    assert(!sharp_mip_cycle_restore_valid(random_boot, sizeof(random_boot), 0, 0x07));
    assert(!sharp_mip_cycle_restore_valid(random_boot, sizeof(random_boot), 1, 0x07));
    assert(!sharp_mip_cycle_restore_valid(random_boot, sizeof(random_boot), UINT8_MAX, 0x03));
    assert(!sharp_mip_cycle_restore_valid(random_boot, 0, UINT8_MAX, 0x07));
    assert(!sharp_mip_cycle_restore_valid(random_boot, 3, UINT8_MAX, 0x07));
    assert(!sharp_mip_cycle_restore_valid((uint8_t[]){UINT8_MAX}, 1, 0, 0xff));
}

int main(void) {
    test_ascii();
    test_labels();
    test_cadence();
    test_cycle_order();
    test_cycle_settings();
    return 0;
}
"""


def main():
    with tempfile.TemporaryDirectory() as tmp:
        harness = Path(tmp) / "test.c"
        binary = Path(tmp) / "test"
        harness.write_text(HARNESS, encoding="ascii")
        subprocess.run(
            [
                "cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
                "-DCONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH=1", "-I", SHIELD / "widgets",
                "-I", SRC, SRC / "keebart_key_label.c", harness, "-o", binary,
            ],
            check=True,
        )
        subprocess.run([binary], check=True, cwd=tmp)
    print("All Keebart helper assertions passed.")


if __name__ == "__main__":
    main()
