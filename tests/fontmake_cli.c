/* fontmake_cli STD KR OUT_DUAL OUT_UNI: the app's font maker on the PC. With files of the stock fonts the result must be the one of
 * tools/inplace.py byte for byte (tests/test_fontmake.py). "fuzz N" as a fifth argument: damaged input must never crash. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/source/fontmake.h"

static uint8_t *load(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb");
    if (!f) exit(2);
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    rewind(f);
    uint8_t *b = malloc(*n);
    if (!b || fread(b, 1, *n, f) != *n) exit(2);
    fclose(f);
    return b;
}

int main(int c, char **v) {
    if (c < 5) return 2;
    size_t sn, kn, n;
    uint8_t *s = load(v[1], &sn), *k = load(v[2], &kn), *o = malloc(FONTMAKE_LIMIT);
    for (int dual = 1; dual >= 0; dual--) {
        int rc = fontmake(s, sn, k, kn, dual, o, FONTMAKE_LIMIT, &n);
        printf("%s rc %d size %lu\n", dual ? "dual" : "uni", rc, (unsigned long)n);
        FILE *f = fopen(v[4 - dual], "wb");
        if (rc || !f || fwrite(o, 1, n, f) != n || fclose(f)) return 1;
        /* in the std buffer itself, as the app does it: the same bytes */
        uint8_t *p = malloc(FONTMAKE_LIMIT);
        size_t m = 0;
        if (!p || sn > FONTMAKE_LIMIT) return 1;
        memcpy(p, s, sn);
        if (fontmake(p, sn, k, kn, dual, p, FONTMAKE_LIMIT, &m) || m != n || memcmp(p, o, n)) return 1;
        free(p);
    }
    unsigned x = 12345, made = 0, runs = c > 5 ? (unsigned)atoi(v[5]) : 0;
    for (unsigned i = 0; i < runs; i++) {
        uint8_t *t = i & 1 ? k : s, old[4];
        size_t tn = i & 1 ? kn : sn, pos[4];
        for (int j = 0; j < 4; j++) {     /* headers and tables, where damage matters */
            x = x * 1103515245u + 12345u;
            size_t q = x >> 8;
            pos[j] = q & 1 ? q % 0x80 : tn - 1 - q % 60000;
            old[j] = t[pos[j]];
            t[pos[j]] = (uint8_t)(x >> 3);
        }
        made += !fontmake(s, i % 7 ? sn : sn - x % sn, k, kn, i >> 1 & 1, o, FONTMAKE_LIMIT, &n);
        for (int j = 4; j--;) t[pos[j]] = old[j];
    }
    if (runs) printf("fuzz: %u runs, %u made a font\n", runs, made);
    free(s), free(k), free(o);
    return 0;
}
