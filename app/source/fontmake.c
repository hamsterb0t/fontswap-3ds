/* See fontmake.h. The letters of the Japanese/Western (std) font keep their cells, because the HOME Menu remembers text it has laid
 * out as places in the font's picture; Korean letters go into the cells of rare kanji. tools/inplace.py is the reference. */
#include "fontmake.h"
#include <stdlib.h>
#include <string.h>
#include "jis1.h"

#define NONE 0xFFFF
#define EXT 0x5C

typedef struct {
    const uint8_t *d;
    size_t n;
    unsigned cw, ch, base, sw, sh, ncol, nrow, nsheets, per;
    uint32_t ssize, sheets;
    uint8_t defw[3];
    uint16_t cmap[0x10000];
    uint8_t w[0x10000][3];
    uint8_t hasw[0x10000];
} Font;

static unsigned r16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t r32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static void w16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void w32(uint8_t *p, uint32_t v) { w16(p, v & 0xFFFF); w16(p + 2, v >> 16); }

static int font_open(Font *f, const uint8_t *d, size_t n) {
    memset(f, 0, sizeof *f);
    memset(f->cmap, 0xFF, sizeof f->cmap);
    f->d = d, f->n = n;
    if (n < 0x80 || n > 0x1000000 || memcmp(d, "CFNT\xFF\xFE", 6) || memcmp(d + 0x14, "FINF", 4)) return -1;
    memcpy(f->defw, d + 0x20, 3);
    uint32_t t = r32(d + 0x24);
    if (t < 8 || t > n - 0x18 || (t & 3) || memcmp(d + t - 8, "TGLP", 4)) return -1;
    const uint8_t *g = d + t;
    f->cw = g[0], f->ch = g[1], f->base = g[2];
    f->ssize = r32(g + 4), f->nsheets = r16(g + 8), f->ncol = r16(g + 12), f->nrow = r16(g + 14);
    f->sw = r16(g + 16), f->sh = r16(g + 18), f->sheets = r32(g + 20);
    f->per = f->ncol * f->nrow;
    if (r16(g + 10) != 11 || !f->cw || !f->ch || !f->per || f->sw > 1024 || f->sh > 1024 || (f->sw & 7) || (f->sh & 7)) return -1;
    if (f->ncol * (f->cw + 1) + 1 > f->sw + 1 || f->nrow * (f->ch + 1) + 1 > f->sh + 1) return -1;
    if (f->ssize != f->sw * f->sh / 2 || f->sheets > n || (uint64_t)f->ssize * f->nsheets > n - f->sheets) return -1;
    if (f->nsheets * f->per >= NONE) return -1;
    int guard = 0;
    for (uint32_t o = r32(d + 0x28); o; o = r32(d + o + 4)) {          /* widths */
        if (o > n - 8 || ++guard > 4096) return -1;
        unsigned s = r16(d + o), e = r16(d + o + 2);
        if (e < s || 3u * (e - s + 1) > n - o - 8) return -1;
        for (unsigned i = s; i <= e; i++) memcpy(f->w[i], d + o + 8 + 3 * (i - s), 3), f->hasw[i] = 1;
    }
    for (uint32_t o = r32(d + 0x2C); o; o = r32(d + o + 8)) {          /* letters */
        if (o > n - 16 || ++guard > 8192) return -1;
        unsigned s = r16(d + o), e = r16(d + o + 2), k = r16(d + o + 4);
        size_t left = n - o - 12;
        if (k == 0) {
            if (e < s) return -1;
            for (unsigned c = s; c <= e; c++) f->cmap[c] = (uint16_t)(r16(d + o + 12) + c - s);
        } else if (k == 1) {
            if (e < s || 2u * (e - s + 1) > left) return -1;
            for (unsigned c = s; c <= e; c++) { unsigned v = r16(d + o + 12 + 2 * (c - s)); if (v != NONE) f->cmap[c] = (uint16_t)v; }
        } else if (k == 2) {
            unsigned m = r16(d + o + 12);
            if (4u * m + 2 > left) return -1;
            for (unsigned i = 0; i < m; i++) { const uint8_t *p = d + o + 14 + 4 * i; if (r16(p + 2) != NONE) f->cmap[r16(p)] = (uint16_t)r16(p + 2); }
        } else return -1;
    }
    for (unsigned c = 0; c < 0x10000; c++) if (f->cmap[c] != NONE && f->cmap[c] >= f->nsheets * f->per) return -1;
    return 0;
}

/* pixel of a cell inside a sheet: 8x8 tiles, Morton order */
static uint32_t texel(const Font *f, unsigned slot, unsigned x, unsigned y) {
    x += slot % f->ncol * (f->cw + 1) + 1;
    y += slot / f->ncol * (f->ch + 1) + 1;
    return ((y >> 3) * (f->sw >> 3) + (x >> 3)) * 64 + ((x & 1) | (x >> 1 & 1) << 2 | (x >> 2 & 1) << 4 | (y & 1) << 1 | (y >> 1 & 1) << 3 | (y >> 2 & 1) << 5);
}
static unsigned pixel(const Font *f, unsigned cell, unsigned x, unsigned y) {
    uint32_t t = texel(f, cell % f->per, x, y);
    unsigned b = f->d[f->sheets + cell / f->per * f->ssize + (t >> 1)];
    return t & 1 ? b >> 4 : b & 15;
}
static const uint8_t *width(const Font *f, unsigned cell) { return f->hasw[cell] ? f->w[cell] : f->defw; }

/* the Korean letter c at the place (x, y) of a std cell: the baselines are brought together */
static unsigned placed(const Font *f, const Font *k, unsigned cell, unsigned x, unsigned y) {
    int sy = (int)y + (int)k->base - (int)f->base;
    return sy >= 0 && sy < (int)k->ch && x < k->cw ? pixel(k, cell, x, (unsigned)sy) : 0;
}

static int is_han(unsigned c) { return (c >= 0x3400 && c <= 0x4DBF) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF); }
static int is_jis1(unsigned c) { return c >= 0x4E00 && c <= 0x9FFF && (JIS1[(c - 0x4E00) >> 3] >> ((c - 0x4E00) & 7) & 1); }
/* kana, Greek, Cyrillic: Korean games hardly use them, they share the std cell */
static int is_shared(unsigned c) { return (c >= 0x3040 && c <= 0x30FF) || (c >= 0x31F0 && c <= 0x31FF) || (c >= 0xFF66 && c <= 0xFF9F) || (c >= 0x370 && c <= 0x4FF); }

/* ---- CMAP sections of the smallest total size (tools/cfnt.py cmap_plan) */
typedef struct { uint32_t a, b; } Run;                          /* indexes into codes[] */
typedef struct { uint32_t cost; uint8_t kind; uint32_t from; } Step; /* kind 0 scan, 1 direct, 2 table */
typedef struct { uint8_t *out; size_t cap, n; int bad; } Buf;
static uint8_t *room(Buf *b, size_t n) {
    if (b->bad || n > b->cap - b->n) { b->bad = 1; return NULL; }
    uint8_t *p = b->out + b->n;
    memset(p, 0, n);
    b->n += n;
    return p;
}

static int cmap_write(Buf *o, const uint16_t *map) {
    uint16_t *codes = malloc(0x10000 * 2);
    Run *runs = malloc(0x8000 * sizeof *runs);
    Step *st = malloc(0x8001 * sizeof *st);
    uint8_t *inscan = calloc(0x8000, 1);
    uint32_t *plan = malloc(0x8000 * sizeof *plan);             /* steps, last first */
    int rc = -1;
    size_t nc = 0, nr = 0, np = 0, nscan = 0, last = 0;
    if (!codes || !runs || !st || !inscan || !plan) goto end;
    for (unsigned c = 0; c < 0x10000; c++) if (map[c] != NONE) codes[nc++] = (uint16_t)c;
    for (size_t i = 0; i < nc;) {
        size_t j = i;
        while (j + 1 < nc && codes[j + 1] == codes[j] + 1) j++;
        runs[nr].a = (uint32_t)i, runs[nr++].b = (uint32_t)j;
        i = j + 1;
    }
    if (!nr) goto end;
    st[0].cost = 0;
    for (size_t k = 0; k < nr; k++) {
        uint32_t len = runs[k].b - runs[k].a + 1;
        Step *s = &st[k + 1];
        s->cost = st[k].cost + 4 * len, s->kind = 0, s->from = (uint32_t)k;
        if (st[k].cost + 24 < s->cost) s->cost = st[k].cost + 24, s->kind = 1;
        for (size_t i = k > 64 ? k - 64 : 0; i < k; i++) {
            uint32_t span = (uint32_t)codes[runs[k].b] - codes[runs[i].a] + 1, cost = st[i].cost + 20 + (2 * span + 3) / 4 * 4;
            if (cost < s->cost) s->cost = cost, s->kind = 2, s->from = (uint32_t)i;
        }
    }
    for (size_t k = nr; k; k = st[k].from) plan[np++] = (uint32_t)k;
    for (size_t q = np; q--;) {                                  /* scan letters go into one section at the end */
        const Step *s = &st[plan[q]];
        uint32_t a = runs[s->from].a, b = runs[plan[q] - 1].b, first = codes[a], end = codes[b], n = end - first + 1;
        if (s->kind == 0) { inscan[s->from] = 1; nscan += b - a + 1; continue; }
        int direct = s->kind == 1;
        for (uint32_t i = 0; direct && i < n; i++) direct = map[first + i] == map[first] + i;
        size_t len = 8 + 12 + (direct ? 4 : (2 * n + 3) / 4 * 4), at = o->n;
        uint8_t *p = room(o, len);
        if (!p) goto end;
        memcpy(p, "CMAP", 4);
        w32(p + 4, (uint32_t)len);
        w16(p + 8, first), w16(p + 10, end), w16(p + 12, direct ? 0 : 1);
        if (direct) w16(p + 20, map[first]);
        else for (uint32_t i = 0; i < n; i++) w16(p + 20 + 2 * i, map[first + i]);
        if (last) w32(o->out + last + 8, (uint32_t)at + 8);
        last = at + 8;
    }
    if (nscan) {
        size_t len = 8 + 12 + (2 + 4 * nscan + 3) / 4 * 4, at = o->n;
        uint8_t *p = room(o, len);
        if (!p) goto end;
        memcpy(p, "CMAP", 4);
        w32(p + 4, (uint32_t)len);
        w16(p + 10, 0xFFFF), w16(p + 12, 2), w16(p + 20, (unsigned)nscan);
        p += 22;
        for (size_t k = 0; k < nr; k++)
            for (uint32_t i = runs[k].a; inscan[k] && i <= runs[k].b; i++, p += 4) w16(p, codes[i]), w16(p + 2, map[codes[i]]);
        if (last) w32(o->out + last + 8, (uint32_t)at + 8);
    }
    rc = 0;
end:
    free(codes), free(runs), free(st), free(inscan), free(plan);
    return rc;
}

typedef struct { uint16_t home[0x10000], game[0x10000], cell_of[0x10000], users[0x10000]; uint8_t gone[0x10000], isfree[0x10000]; Font f, k; } Work;

int fontmake(const uint8_t *std, size_t stdlen, const uint8_t *kr, size_t krlen, int dual, uint8_t *out, size_t cap, size_t *outlen) {
    *outlen = 0;
    Work *w = malloc(sizeof *w);
    if (!w) return -2;
    Font *f = &w->f, *k = &w->k;
    int rc = -1;
    if (font_open(f, std, stdlen) || font_open(k, kr, krlen)) goto end;
    if (r32(std + 0x24) != 0x3C || f->sheets != 0x80) goto end;
    for (unsigned i = EXT; i < 0x80; i++) if (std[i]) goto end;
    if (std[0x1D] != kr[0x1D] || memcmp(std + 0x30, kr + 0x30, 3)) goto end; /* line feed, height, width, ascent: one header for both */
    unsigned cells = f->nsheets * f->per;
    memset(w->users, 0, sizeof w->users);
    memset(w->gone, 0, sizeof w->gone);
    memset(w->isfree, 0, sizeof w->isfree);
    memset(w->cell_of, 0xFF, sizeof w->cell_of);
    for (unsigned c = 0; c < 0x10000; c++) if (f->cmap[c] != NONE) w->users[f->cmap[c]]++;

    /* which Korean letters need a cell of their own */
    unsigned need = 0, spare = 0;
    for (unsigned c = 0; c < 0x10000; c++) {
        if (k->cmap[c] == NONE) continue;
        if (f->cmap[c] != NONE) {
            if (!dual || is_shared(c)) continue;
            int same = !memcmp(width(k, k->cmap[c]), width(f, f->cmap[c]), 3);
            for (unsigned y = 0; same && y < f->ch; y++)
                for (unsigned x = 0; same && x < f->cw; x++) same = placed(f, k, k->cmap[c], x, y) == pixel(f, f->cmap[c], x, y);
            if (same) continue;
        }
        w->cell_of[c] = 0;
        need++;
    }
    for (unsigned i = 0; i < cells; i++) if (!w->users[i]) w->isfree[i] = 1, spare++;

    /* not enough unused cells: kanji go, rare ones (outside JIS level 1) first, in the order of their cells */
    for (int common = 0; common < 2 && spare < need; common++) {
        uint16_t *owner = w->home; /* not used yet */
        memset(owner, 0, sizeof w->home);
        for (unsigned c = 0; c < 0x10000; c++)
            if (f->cmap[c] != NONE && is_han(c) && is_jis1(c) == common && w->users[f->cmap[c]] == 1) owner[f->cmap[c]] = (uint16_t)c;
        for (unsigned i = 0; i < cells && spare < need; i++) if (owner[i]) w->gone[owner[i]] = 1, w->isfree[i] = 1, spare++;
    }
    if (spare < need) { rc = -3; goto end; }

    size_t at = (stdlen + 3) & ~(size_t)3;
    if (at + 16 + 3 * (size_t)cells + 3 > cap) { rc = -4; goto end; }
    if (out != std) memcpy(out, std, stdlen); /* in place: nothing below reads std's pixels any more */
    memset(out + stdlen, 0, at - stdlen);
    for (unsigned c = 0, i = 0; c < 0x10000; c++) {
        if (w->cell_of[c] == NONE) continue;
        while (!w->isfree[i]) i++;
        unsigned src = k->cmap[c], slot = i % f->per;
        uint8_t *sheet = out + 0x80 + i / f->per * f->ssize;
        for (unsigned y = 0; y < f->ch; y++)
            for (unsigned x = 0; x < f->cw; x++) {
                uint32_t t = texel(f, slot, x, y);
                unsigned v = placed(f, k, src, x, y);
                uint8_t *b = sheet + (t >> 1);
                *b = (uint8_t)(t & 1 ? (*b & 0x0F) | v << 4 : (*b & 0xF0) | v);
            }
        memcpy(f->w[i], width(k, src), 3);
        f->hasw[i] = 1;
        w->cell_of[c] = (uint16_t)i++;
    }
    for (unsigned c = 0; c < 0x10000; c++) {
        w->home[c] = f->cmap[c] == NONE ? w->cell_of[c] : w->gone[c] ? NONE : f->cmap[c];
        w->game[c] = k->cmap[c] == NONE ? w->home[c] : w->cell_of[c] != NONE ? w->cell_of[c] : f->cmap[c];
    }

    Buf b = {out, cap, at, 0};
    size_t len = 8 + 8 + ((size_t)cells * 3 + 3) / 4 * 4;
    uint8_t *p = room(&b, len);
    if (!p) { rc = -4; goto end; }
    memcpy(p, "CWDH", 4);
    w32(p + 4, (uint32_t)len);
    w16(p + 10, cells - 1);
    for (unsigned i = 0; i < cells; i++) memcpy(p + 16 + 3 * i, width(f, i), 3);
    uint32_t hm = (uint32_t)b.n + 8, gm = hm;
    rc = cmap_write(&b, w->home);
    if (!rc && dual) gm = (uint32_t)b.n + 8, rc = cmap_write(&b, w->game);
    if (rc) { rc = b.bad ? -4 : -2; goto end; }
    memcpy(out + EXT, "FSV1", 4);
    w32(out + EXT + 4, (uint32_t)at), w32(out + EXT + 8, (uint32_t)at + 8), w32(out + EXT + 12, hm);
    w32(out + EXT + 16, (uint32_t)at + 8), w32(out + EXT + 20, gm);
    w32(out + 0x28, (uint32_t)at + 8), w32(out + 0x2C, hm);
    w32(out + 0x0C, (uint32_t)b.n);
    if (b.n > FONTMAKE_LIMIT) { rc = -4; goto end; }
    *outlen = b.n;
end:
    free(w);
    return rc;
}
