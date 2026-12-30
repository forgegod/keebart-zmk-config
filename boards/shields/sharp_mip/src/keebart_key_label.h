/* SPDX-License-Identifier: MIT */

#pragma once

#include <stddef.h>
#include <stdint.h>

/* Both helpers NUL-terminate when capacity permits and ignore a NULL destination. */

/* Replace each nonprintable byte with '?' and treat a NULL source as empty. */
void keebart_copy_ascii_bounded(char *dst, size_t dst_size, const char *src);

/* Format a single HID usage. Unknown pairs yield an empty string. */
void keebart_format_key_label(uint16_t usage_page, uint32_t usage_id, char *out, size_t out_size);
