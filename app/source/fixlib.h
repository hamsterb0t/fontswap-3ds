/* The parts of the self-repair (fontfix.c) that need no console. Plain C: also built by tests/test_fixlib.c. */
#pragma once
#include <stddef.h>
#include <stdint.h>

void fx_sha256(const uint8_t *d, size_t n, uint8_t out[32]);

/* A font file that is whole: "CFNT", and not shorter than its header says. Bytes after the end do no harm (the plugin takes
 * such a file, too), and it may be the user's own font. head: its first 16 bytes. */
int fx_cfnt_ok(const uint8_t head[16], size_t filesize);

/* LZ11 -> malloc'd data, NULL = damaged or no memory */
uint8_t *fx_lz11(const uint8_t *d, size_t n, size_t *size);

/* First part of a CIA file made of the server's ticket and title list (one content). Returns its size, 0 = unexpected files. */
#define FX_CIA_HEAD 0x3900 /* 0x2DC0 + 0xB34, rounded up to 0x40 */
size_t fx_cia_head(uint8_t out[FX_CIA_HEAD], const uint8_t *tmd, size_t ntmd, const uint8_t *cetk, size_t ncetk, uint64_t tid, unsigned version,
                   uint32_t *id, uint64_t *size);

/* "key = 0" or "key = 1" in Luma3DS's config.ini: that value, and where its digit is. -1 = not there, or something else. */
int fx_ini_flag(const char *text, size_t n, const char *key, size_t *at);
