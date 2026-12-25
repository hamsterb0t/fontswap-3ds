/* See fontmake.h. The letters of the Japanese/Western (std) font keep their cells, because the HOME Menu remembers text it has laid
 * out as places in the font's picture; Korean letters go into the cells of rare kanji. tools/inplace.py is the reference. */
#include "fontmake.h"
#include <stdlib.h>
#include <string.h>
#include "jis1.h"
#include "ks1001.h"

#define NONE 0xFFFF
#define EXT 0x5C

typedef struct {
    const uint8_t *d;
    size_t n;
    unsigned cw, ch, base, sw, sh, ncol, nrow, nsheets, per, fmt;
    int damaged;                                                /* tables cut off: the letters read so far are used */
    unsigned num, den;                                          /* size of its letters against the cells they go to, 0 = the same */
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

/* bits per pixel of the picture formats: RGBA8 RGB8 RGBA5551 RGB565 RGBA4 LA8 HILO8 L8 A8 LA4 L4 A4. Stock fonts have A4 (11);
 * the font of a console may have been replaced by one in another format. */
static const uint8_t BPP[12] = {32, 24, 16, 16, 16, 16, 16, 8, 8, 8, 4, 4};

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
    f->ssize = r32(g + 4), f->nsheets = r16(g + 8), f->fmt = r16(g + 10), f->ncol = r16(g + 12), f->nrow = r16(g + 14);
    f->sw = r16(g + 16), f->sh = r16(g + 18), f->sheets = r32(g + 20);
    f->per = f->ncol * f->nrow;
    if (f->fmt > 11 || !f->cw || !f->ch || !f->per || f->sw > 1024 || f->sh > 1024 || (f->sw & 7) || (f->sh & 7)) return -1;
    if (f->ncol * (f->cw + 1) + 1 > f->sw + 1 || f->nrow * (f->ch + 1) + 1 > f->sh + 1) return -1;
    if (f->ssize != f->sw * f->sh * BPP[f->fmt] / 8 || f->sheets > n || (uint64_t)f->ssize * f->nsheets > n - f->sheets) return -1;
    if (f->nsheets * f->per >= NONE) return -1;
    int guard = 0, letters = 0;
    for (uint32_t o = r32(d + 0x28); o; o = r32(d + o + 4)) {          /* widths */
        if (o > n - 8 || ++guard > 4096) { f->damaged = 1; break; }
        unsigned s = r16(d + o), e = r16(d + o + 2);
        if (e < s || 3u * (e - s + 1) > n - o - 8) { f->damaged = 1; break; }
        for (unsigned i = s; i <= e; i++) memcpy(f->w[i], d + o + 8 + 3 * (i - s), 3), f->hasw[i] = 1;
    }
    guard = 0;
    for (uint32_t o = r32(d + 0x2C); o; o = r32(d + o + 8)) {          /* letters */
        if (o > n - 16 || ++guard > 8192) { f->damaged = 1; break; }
        unsigned s = r16(d + o), e = r16(d + o + 2), k = r16(d + o + 4), m = k == 2 ? r16(d + o + 12) : 0;
        size_t left = n - o - 12;
        if (k > 2 || (k < 2 && e < s) || (k == 1 && 2u * (e - s + 1) > left) || (k == 2 && 4u * m + 2 > left)) { f->damaged = 1; break; }
        if (k == 0) for (unsigned c = s; c <= e; c++) f->cmap[c] = (uint16_t)(r16(d + o + 12) + c - s);
        if (k == 1) for (unsigned c = s; c <= e; c++) { unsigned v = r16(d + o + 12 + 2 * (c - s)); if (v != NONE) f->cmap[c] = (uint16_t)v; }
        for (unsigned i = 0; i < m; i++) { const uint8_t *p = d + o + 14 + 4 * i; if (r16(p + 2) != NONE) f->cmap[r16(p)] = (uint16_t)r16(p + 2); }
    }
    for (unsigned c = 0; c < 0x10000; c++) {
        if (f->cmap[c] != NONE && f->cmap[c] >= f->nsheets * f->per) f->cmap[c] = NONE; /* a cell that is not there */
        letters += f->cmap[c] != NONE;
    }
    return letters ? 0 : -1;
}

int fontmake_check(const uint8_t *d, size_t n) {
    Font *f = malloc(sizeof *f);
    if (!f) return -2;
    int rc = font_open(f, d, n) || f->damaged ? -1 : 0;
    free(f);
    return rc;
}

/* pixel of a cell inside a sheet: 8x8 tiles, Morton order */
static uint32_t texel(const Font *f, unsigned slot, unsigned x, unsigned y) {
    x += slot % f->ncol * (f->cw + 1) + 1;
    y += slot / f->ncol * (f->ch + 1) + 1;
    return ((y >> 3) * (f->sw >> 3) + (x >> 3)) * 64 + ((x & 1) | (x >> 1 & 1) << 2 | (x >> 2 & 1) << 4 | (y & 1) << 1 | (y >> 1 & 1) << 3 | (y >> 2 & 1) << 5);
}
/* 0..15 */
static unsigned pixel(const Font *f, unsigned cell, unsigned x, unsigned y) {
    uint32_t t = texel(f, cell % f->per, x, y);
    const uint8_t *p = f->d + f->sheets + cell / f->per * f->ssize;
    if (f->fmt >= 10) return t & 1 ? p[t >> 1] >> 4 : p[t >> 1] & 15; /* L4 A4 */
    p += t * (BPP[f->fmt] / 8);
    switch (f->fmt) {
        case 7: case 8: return p[0] >> 4;                       /* L8 A8 */
        case 9: case 4: return p[0] & 15;                       /* LA4 RGBA4: alpha is below */
        case 2: return p[0] & 1 ? 15 : 0;                       /* RGBA5551 */
        case 3: return p[1] >> 4;                               /* RGB565: red */
        default: return p[0] >> 4;                              /* LA8 RGBA8: alpha is first; RGB8, HILO8 */
    }
}
static const uint8_t *width(const Font *f, unsigned cell) { return f->hasw[cell] ? f->w[cell] : f->defw; }

/* letters made for clearly larger cells are made smaller, widths too, instead of losing their edges */
static int floordiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static void fit(Font *k, const Font *f) {
    if (k->cw <= f->cw + 2 && k->ch <= f->ch + 2) return;
    int wide = k->cw * f->ch > k->ch * f->cw;
    k->num = wide ? k->cw : k->ch, k->den = wide ? f->cw : f->ch;
    for (unsigned i = 0; i <= 0x10000; i++) {
        uint8_t *w = i < 0x10000 ? k->w[i] : k->defw;
        w[0] = (uint8_t)floordiv((int8_t)w[0] * (int)k->den * 2 + (int)k->num, (int)k->num * 2);
        for (int j = 1; j < 3; j++) w[j] = (uint8_t)((w[j] * k->den * 2 + k->num) / (k->num * 2));
    }
}

/* the Korean letter c at the place (x, y) of a std cell: the baselines are brought together */
static unsigned placed(const Font *f, const Font *k, unsigned cell, unsigned x, unsigned y) {
    int up = (int)y - (int)f->base;
    if (!k->num) {
        int sy = up + (int)k->base;
        return sy >= 0 && sy < (int)k->ch && x < k->cw ? pixel(k, cell, x, (unsigned)sy) : 0;
    }
    unsigned sum = 0;                                           /* 4 x 4 samples */
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            int sx = ((int)x * 8 + 2 * i + 1) * (int)k->num / ((int)k->den * 8);
            int sy = floordiv((up * 8 + 2 * j + 1) * (int)k->num, (int)k->den * 8) + (int)k->base;
            if (sy >= 0 && sy < (int)k->ch && sx < (int)k->cw) sum += pixel(k, cell, (unsigned)sx, (unsigned)sy);
        }
    return (sum + 8) / 16;
}

static int is_han(unsigned c) { return (c >= 0x3400 && c <= 0x4DBF) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF); }
static int is_jis1(unsigned c) { return c >= 0x4E00 && c <= 0x9FFF && (JIS1[(c - 0x4E00) >> 3] >> ((c - 0x4E00) & 7) & 1); }
static int is_rare_hangul(unsigned c) { return c >= 0xAC00 && c <= 0xD7A3 && !(KS1001[(c - 0xAC00) >> 3] >> ((c - 0xAC00) & 7) & 1); }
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

/* The header and the pictures at the places the plugin wants (and stock fonts have): TGLP at 0x34, pictures at 0x80. Tables are not
 * copied. out may be the font itself. Returns the size so far, 0 = no room. */
static int usual_place(const Font *f) {
    if (r32(f->d + 0x24) != 0x3C || f->sheets != 0x80) return 0;
    for (unsigned i = EXT; i < 0x80; i++) if (f->d[i]) return 0;
    return 1;
}
static size_t put_usual(Font *f, uint8_t *out, size_t cap) {
    size_t n = (size_t)f->ssize * f->nsheets;
    uint8_t h[0x80] = {0};
    if (n + 0x80 > cap) return 0;
    memcpy(h, f->d, 0x34);
    memcpy(h + 0x34, f->d + r32(f->d + 0x24) - 8, 0x20);
    w32(h + 0x18, 0x20), w32(h + 0x24, 0x3C), w32(h + 0x38, (uint32_t)n + 0x4C), w32(h + 0x50, 0x80);
    memmove(out + 0x80, f->d + f->sheets, n);
    memcpy(out, h, 0x80);
    f->d = out, f->n = n + 0x80, f->sheets = 0x80;
    return n + 0x80;
}
/* widths of all cells behind the pictures */
static int put_widths(Buf *b, const Font *f) {
    unsigned cells = f->nsheets * f->per;
    size_t len = 8 + 8 + ((size_t)cells * 3 + 3) / 4 * 4;
    uint8_t *p = room(b, len);
    if (!p) return -4;
    memcpy(p, "CWDH", 4);
    w32(p + 4, (uint32_t)len);
    w16(p + 10, cells - 1);
    for (unsigned i = 0; i < cells; i++) memcpy(p + 16 + 3 * i, width(f, i), 3);
    return 0;
}

int fontmake_usual(const uint8_t *d, size_t n) {
    Font *f = malloc(sizeof *f);
    int rc = !f || font_open(f, d, n) || f->damaged || (usual_place(f) && !(n & 3)); /* nothing to do, or nothing that can be done */
    free(f);
    return rc;
}

int fontmake_plain(uint8_t *buf, size_t n, size_t cap, size_t *outlen) {
    Font *f = malloc(sizeof *f);
    if (!f) return -2;
    int rc = font_open(f, buf, n) ? -1 : 0;
    size_t at = rc ? 0 : put_usual(f, buf, cap);
    if (!rc && !at) rc = -4;
    if (!rc) {
        Buf b = {buf, cap, (at + 3) & ~(size_t)3, 0};
        if (b.n > cap) rc = -4;
        uint32_t w = (uint32_t)b.n + 8, m = 0;
        if (!rc) memset(buf + at, 0, b.n - at), rc = put_widths(&b, f), m = (uint32_t)b.n + 8;
        if (!rc && cmap_write(&b, f->cmap)) rc = b.bad ? -4 : -2;
        if (!rc) {
            uint32_t parts = 3;
            for (uint32_t o = m; o; o = r32(buf + o + 8)) parts++;
            w32(buf + 0x28, w), w32(buf + 0x2C, m), w32(buf + 0x0C, (uint32_t)b.n), w32(buf + 0x10, parts);
            *outlen = b.n;
        }
    }
    free(f);
    return rc;
}

typedef struct { uint16_t home[0x10000], game[0x10000], cell_of[0x10000], users[0x10000]; uint8_t gone[0x10000], isfree[0x10000]; Font f, k; } Work;

int fontmake(const uint8_t *std, size_t stdlen, const uint8_t *kr, size_t krlen, int dual, uint8_t *out, size_t cap, size_t *outlen) {
    *outlen = 0;
    Work *w = malloc(sizeof *w);
    if (!w) return -2;
    Font *f = &w->f, *k = &w->k;
    int rc = -1;
    if (font_open(f, std, stdlen) || f->fmt != 11) goto end;    /* its pictures are written to */
    rc = -5;
    if (font_open(k, kr, krlen)) goto end;
    if (!usual_place(f) && !(stdlen = put_usual(f, out, cap))) { rc = -4; goto end; }
    fit(k, f);
    /* the header (line feed, height) stays the one of std: a replaced Korean font may have other numbers there */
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

    /* a Korean font with more letters than there are cells to spare (all 11172 syllables, hanja): the common kanji of the
     * Japanese games are worth more than its rare letters */
    unsigned rare = 0;
    for (unsigned c = 0; c < 0x10000; c++) rare += f->cmap[c] != NONE && is_han(c) && !is_jis1(c) && w->users[f->cmap[c]] == 1;
    for (int hangul = 0; hangul < 2; hangul++)
        for (unsigned c = 0x10000; c-- && need > spare + rare;)
            if (w->cell_of[c] != NONE && (hangul ? is_rare_hangul(c) : is_han(c))) w->cell_of[c] = k->cmap[c] = NONE, need--;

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
    if (out != f->d) memcpy(out, f->d, stdlen); /* in place: nothing below reads std's pixels any more */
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
    if (put_widths(&b, f)) { rc = -4; goto end; }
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
