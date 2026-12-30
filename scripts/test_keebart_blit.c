/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include "keebart_preset_common.h"

int main(void) {
    uint8_t fb[KSM_FB_BYTES] = {0};
    for (unsigned y = 0; y < KSM_HEIGHT; y++) {
        for (unsigned x = 0; x < KSM_WIDTH; x++) {
            ksm_px(fb, x, y, (x * 3 + y * 7) % 13 < 5);
        }
    }

    for (unsigned flags = 0; flags < 4; flags++) {
        bool rotated = flags & 1;
        bool inverted = flags & 2;
        uint8_t rows[KSM_WIDTH][KEEBART_ROW_BYTES] = {0};
        for (unsigned line = 0; line < KSM_WIDTH; line++) {
            assert(keebart_blit_row(rows[line], fb, line, rotated, inverted));
            assert(!keebart_blit_row(rows[line], fb, line, rotated, inverted));
        }
        for (unsigned y = 0; y < KSM_HEIGHT; y++) {
            for (unsigned x = 0; x < KSM_WIDTH; x++) {
                unsigned row = rotated ? 67 - x : x;
                unsigned col = rotated ? y : 159 - y;
                bool pixel = rows[row][col / 8] & (0x80 >> (col % 8));
                assert(pixel == (ksm_get_px(fb, x, y) != inverted));
            }
        }
        ksm_px(fb, 5, 10, !ksm_get_px(fb, 5, 10));
        for (unsigned line = 0; line < KSM_WIDTH; line++) {
            bool changed = keebart_blit_row(rows[line], fb, line, rotated, inverted);
            assert(changed == (line == (rotated ? 62 : 5)));
        }
    }
    ksm_state_t state = {0};
    keebart_position(&state, 46, 8);
    assert(state.last_key_column == 6 && state.last_key_row == 1);
    keebart_position(&state, 40, 6);
    assert(state.last_key_column == KSM_POSITION_NONE);
    keebart_position(&state, 60, 59);
    assert(state.last_key_column == 10 && state.last_key_row == 4);
    keebart_position(&state, 36, 0);
    assert(state.last_key_column == 1 && state.last_key_row == 1);
    keebart_position(&state, 42, 42);
    assert(state.last_key_row == KSM_POSITION_NONE);
    assert(keebart_mods(0x81) == (KSM_MOD_CTRL | KSM_MOD_GUI));
    assert(keebart_mods(0x22) == KSM_MOD_SHIFT);
}
