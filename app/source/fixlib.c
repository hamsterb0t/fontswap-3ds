/* See fixlib.h. The SHA-256, LZ11 and CIA parts are the ones of 3ds-kor-feature-unlock (source/kit.c). */
#include "fixlib.h"
#include <stdlib.h>
#include <string.h>

static uint32_t b32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint32_t r32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void w32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> 8 * i); }

static uint32_t ror(uint32_t x, int n) { return x >> n | x << (32 - n); }
static void block(uint32_t *h, const uint8_t *p) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74,
        0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d,
        0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e,
        0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
        0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64], s[8];
    for (int i = 0; i < 16; i++) w[i] = b32(p + 4 * i);
    for (int i = 16; i < 64; i++)
        w[i] = w[i - 16] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(s, h, sizeof s);
    for (int i = 0; i < 64; i++) {
        uint32_t a = s[7] + (ror(s[4], 6) ^ ror(s[4], 11) ^ ror(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i];
        uint32_t b = (ror(s[0], 2) ^ ror(s[0], 13) ^ ror(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        memmove(s + 1, s, 28);
        s[4] += a, s[0] = a + b;
    }
    for (int i = 0; i < 8; i++) h[i] += s[i];
}

void fx_sha256(const uint8_t *d, size_t n, uint8_t out[32]) {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t t[128] = {0};
    size_t i = 0, r;
    for (; i + 64 <= n; i += 64) block(h, d + i);
    r = n - i;
    if (r) memcpy(t, d + i, r);
    t[r] = 0x80;
    size_t end = r < 56 ? 64 : 128;
    uint64_t bits = (uint64_t)n * 8;
    for (int k = 0; k < 8; k++) t[end - 1 - (size_t)k] = (uint8_t)(bits >> 8 * k);
    block(h, t);
    if (end == 128) block(h, t + 64);
    for (int k = 0; k < 32; k++) out[k] = (uint8_t)(h[k / 4] >> (24 - 8 * (k % 4)));
}

int fx_cfnt_ok(const uint8_t head[16], size_t filesize) {
    return !memcmp(head, "CFNT", 4) && r32(head + 12) > 0x80 && r32(head + 12) <= filesize;
}

uint8_t *fx_lz11(const uint8_t *d, size_t n, size_t *size) {
    if (n < 4 || d[0] != 0x11) return NULL;
    size_t m = r32(d) >> 8, p = 4, o = 0;
    if (!m) { if (n < 8) return NULL; m = r32(d + 4), p = 8; }
    if (!m || m > 0x1000000) return NULL;
    uint8_t *b = malloc(m);
    if (!b) return NULL;
    while (o < m) {
        if (p >= n) goto bad;
        unsigned f = d[p++];
        for (int i = 0; i < 8 && o < m; i++, f <<= 1) {
            if (p >= n) goto bad;
            if (!(f & 0x80)) { b[o++] = d[p++]; continue; }
            unsigned t = d[p] >> 4;
            size_t len, dist;
            if (n - p < (t == 0 ? 3u : t == 1 ? 4u : 2u)) goto bad;
            if (t == 0) len = (size_t)((d[p] & 15) << 4 | d[p + 1] >> 4) + 0x11, dist = (size_t)((d[p + 1] & 15) << 8 | d[p + 2]), p += 3;
            else if (t == 1) len = (size_t)((d[p] & 15) << 12 | d[p + 1] << 4 | d[p + 2] >> 4) + 0x111, dist = (size_t)((d[p + 2] & 15) << 8 | d[p + 3]), p += 4;
            else len = t + 1, dist = (size_t)((d[p] & 15) << 8 | d[p + 1]), p += 2;
            if (dist >= o || len > m - o) goto bad;
            while (len--) b[o] = b[o - dist - 1], o++;
        }
    }
    *size = m;
    return b;
bad:
    free(b);
    return NULL;
}

size_t fx_cia_head(uint8_t out[FX_CIA_HEAD], const uint8_t *tmd, size_t ntmd, const uint8_t *cetk, size_t ncetk, uint64_t tid, unsigned version,
                   uint32_t *id, uint64_t *size) {
    /* both start with a RSA-2048 signature (0x140 bytes) and end with certificates: CP or XS (0x300), CA (0x400).
     * The title list has 0x30 bytes for each content, from 0xB04; the fonts have one content. */
    const size_t lt = 0xB34;
    if (ntmd != lt + 0x700 || ncetk != 0x350 + 0x700 || b32(tmd) != 0x10004 || b32(cetk) != 0x10004) return 0;
    if ((tmd[0x1DE] << 8 | tmd[0x1DF]) != 1) return 0;
    if (((uint64_t)b32(tmd + 0x18C) << 32 | b32(tmd + 0x190)) != tid || ((uint64_t)b32(cetk + 0x1DC) << 32 | b32(cetk + 0x1E0)) != tid) return 0;
    if ((unsigned)(tmd[0x1DC] << 8 | tmd[0x1DD]) != version || (tmd[0xB08] << 8 | tmd[0xB09]) != 0) return 0;
    memset(out, 0, FX_CIA_HEAD);
    *id = b32(tmd + 0xB04), *size = (uint64_t)b32(tmd + 0xB0C) << 32 | b32(tmd + 0xB10);
    out[32] = 0x80;
    w32(out, 0x2020), w32(out + 8, 0xA00), w32(out + 12, 0x350), w32(out + 16, (uint32_t)lt);
    w32(out + 24, (uint32_t)*size), w32(out + 28, (uint32_t)(*size >> 32));
    memcpy(out + 0x2040, cetk + 0x650, 0x400), memcpy(out + 0x2440, cetk + 0x350, 0x300), memcpy(out + 0x2740, tmd + lt, 0x300);
    memcpy(out + 0x2A40, cetk, 0x350);
    memcpy(out + 0x2DC0, tmd, lt);
    return (0x2DC0 + lt + 0x3F) & ~(size_t)0x3F;
}

int fx_ini_flag(const char *text, size_t n, const char *key, size_t *at) {
    size_t k = strlen(key);
    for (size_t i = 0; i < n;) {
        size_t e = i, p = i;
        while (e < n && text[e] != '\n') e++;
        while (p < e && (text[p] == ' ' || text[p] == '\t')) p++;
        if (e - p > k && !memcmp(text + p, key, k)) {
            p += k;
            while (p < e && (text[p] == ' ' || text[p] == '\t')) p++;
            if (p < e && text[p] == '=') {
                p++;
                while (p < e && (text[p] == ' ' || text[p] == '\t')) p++;
                size_t q = p + 1;
                while (q < e && (text[q] == ' ' || text[q] == '\t' || text[q] == '\r')) q++;
                if (p < e && (text[p] == '0' || text[p] == '1') && (q >= e || text[q] == ';')) { *at = p; return text[p] - '0'; }
                return -1;
            }
        }
        i = e + 1;
    }
    return -1;
}
