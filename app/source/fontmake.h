/* Korean + Japanese/Western font made on the console itself from its own two stock fonts (port of tools/inplace.py, same bytes).
 * Plain C, no libctru: also built by tests/fontmake_cli.c. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define FONTMAKE_LIMIT (0x332000u - 0x80u) /* the shared font block without its header */

/* std, kr: decompressed stock fonts (CFNT). dual 1 = dual_std_kr.bcfnt (two views, automatic mode), 0 = uni_std_kr.bcfnt (unified).
 * out: cap bytes, FONTMAKE_LIMIT is always enough; may be std itself (a buffer of cap bytes), which saves its size. Returns 0 and the size, or a negative error (nothing usable in out):
 * -1 std is no font or its pictures are not A4, -2 no memory, -3 too few cells, -4 too big, -5 kr is no font.
 * kr may be another font than the stock one: other line height, letter size, picture format or order of the parts. */
int fontmake(const uint8_t *std, size_t stdlen, const uint8_t *kr, size_t krlen, int dual, uint8_t *out, size_t cap, size_t *outlen);

int fontmake_check(const uint8_t *font, size_t n); /* 0 = a whole font: header, pictures and tables can be read */

/* The plugin takes only fonts with the parts where stock fonts have them. fontmake_usual: 0 = this one needs fontmake_plain,
 * which moves them (in buf of cap bytes, pictures unchanged). */
int fontmake_usual(const uint8_t *font, size_t n);
int fontmake_plain(uint8_t *buf, size_t n, size_t cap, size_t *outlen);
