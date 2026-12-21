/* Korean + Japanese/Western font made on the console itself from its own two stock fonts (port of tools/inplace.py, same bytes).
 * Plain C, no libctru: also built by tests/fontmake_cli.c. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define FONTMAKE_LIMIT (0x332000u - 0x80u) /* the shared font block without its header */

/* std, kr: decompressed stock fonts (CFNT). dual 1 = dual_std_kr.bcfnt (two views, automatic mode), 0 = uni_std_kr.bcfnt (unified).
 * out: cap bytes, FONTMAKE_LIMIT is always enough; may be std itself (a buffer of cap bytes), which saves its size. Returns 0 and the size, or a negative error (nothing usable in out). */
int fontmake(const uint8_t *std, size_t stdlen, const uint8_t *kr, size_t krlen, int dual, uint8_t *out, size_t cap, size_t *outlen);
