/* Shared font block: inspect, load stock/built fonts, relocate and write (GPU copy, as SharedFontTool did).
 * Block layout: 0x80-byte header {u32 state, u32 type, u32 size, ...} then the CFNT with absolute pointers
 * (relocated to the block address + 0x80) and signature "CFNU". */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "uitext.h"

void slog(const char *fmt, ...) {
    FILE *f = fopen(FS_DIR "/fontswap.log", "a");
    if (!f) return;
    va_list a;
    va_start(a, fmt);
    vfprintf(f, fmt, a);
    va_end(a);
    fputc(10, f);
    fclose(f);
}

const char *sfont_type_name(u32 type) {
    static const char *const n[] = {"?", "std", "cn", "kr", "tw"};
    return type < 5 ? n[type] : "?";
}

/* Rebase the pointers of a CFNT in buf (size bytes) from base `from` to base `to` (0 = file offsets).
 * Returns -1 if any pointer falls outside the font. */
static int rebase(u8 *buf, u32 size, u32 from, u32 to) {
    CFNT_s *f = (CFNT_s *)buf;
#define OK(p) ((u32)(p) - from < size)
#define L(p) ((void *)(buf + ((u32)(p) - from)))
#define R(p) ((void *)((u32)(p) - from + to))
    if (!OK(f->finf.tglp) || !OK(f->finf.cmap) || !OK(f->finf.cwdh)) return -1;
    TGLP_s *tg = L(f->finf.tglp);
    if (!OK(tg->sheetData)) return -1;
    tg->sheetData = R(tg->sheetData);
    f->finf.tglp = R(f->finf.tglp);
    CMAP_s *cm = L(f->finf.cmap);
    f->finf.cmap = R(f->finf.cmap);
    for (int i = 0; cm->next && i < 4096; i++) {
        if (!OK(cm->next)) return -1;
        CMAP_s *n = L(cm->next);
        cm->next = R(cm->next);
        cm = n;
    }
    CWDH_s *cw = L(f->finf.cwdh);
    f->finf.cwdh = R(f->finf.cwdh);
    for (int i = 0; cw->next && i < 4096; i++) {
        if (!OK(cw->next)) return -1;
        CWDH_s *n = L(cw->next);
        cw->next = R(cw->next);
        cw = n;
    }
#undef OK
#undef L
#undef R
    return 0;
}

static int font_has(CFNT_s *f, u16 cp) {
    for (CMAP_s *c = f->finf.cmap; c; c = c->next) {
        if (cp < c->codeBegin || cp > c->codeEnd) continue;
        if (c->mappingMethod == CMAP_TYPE_DIRECT) return 1;
        if (c->mappingMethod == CMAP_TYPE_TABLE) return c->indexTable[cp - c->codeBegin] != 0xFFFF;
        for (int i = 0; i < c->nScanEntries; i++)
            if (c->scanEntries[i].code == cp) return 1;
    }
    return 0;
}

int sfont_info_get(sfont_info *o) {
    memset(o, 0, sizeof *o);
    if (R_FAILED(fontEnsureMapped())) return -1;
    CFNT_s *f = fontGetSystemFont();
    o->addr = (u32)f - 0x80;
    u32 *h = (u32 *)o->addr;
    o->state = h[0], o->type = h[1], o->size = h[2];
    memcpy(o->sig, &f->signature, 4);
    TGLP_s *t = f->finf.tglp;
    o->nsheets = t->nSheets;
    o->glyphs = t->nSheets * t->nRows * t->nLines;
    static const struct { u16 cp; const char *s; } probe[] = {
        {0xAC00, "가"}, {0x3042, "あ"}, {0x6F22, "漢"}, {0x6C49, "汉"}, {0x042F, "Я"}, {0x00E9, "é"}, {0xE000, "Ⓐ"}};
    for (unsigned i = 0; i < sizeof probe / sizeof probe[0]; i++)
        if (font_has(f, probe[i].cp)) {
            strcat(o->scripts, probe[i].s);
            strcat(o->scripts, " ");
        }
    return 0;
}

static u8 *read_all(FILE *fp, u32 cap, u32 *size) {
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    rewind(fp);
    u8 *b = n > 0 ? malloc((u32)n > cap ? (size_t)n : cap) : NULL;
    if (b && fread(b, 1, (size_t)n, fp) != (size_t)n) { free(b); b = NULL; }
    *size = b ? (u32)n : 0;
    return b;
}

u8 *sfont_load_file_cap(const char *path, u32 cap, u32 *size) {
    *size = 0;
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    u8 *b = read_all(fp, cap, size);
    fclose(fp);
    if (b && memcmp(b, "CFNT", 4)) { free(b); b = NULL; }
    return b;
}

u8 *sfont_load_file(const char *path, u32 *size) { return sfont_load_file_cap(path, 0, size); }

/* a font that could not be read: is its title installed at all? */
static int unreadable(u64 tid) {
    AM_TitleEntry info;
    return R_FAILED(AM_GetTitleInfo(MEDIATYPE_NAND, 1, &tid, &info)) ? FE_ABSENT : FE_READ;
}

int sfont_stock(font_family fam, u32 cap, u8 **out, u32 *size, u32 *code) {
    u64 tid = fontrule_archive_tid(fam);
    *out = NULL, *size = 0, *code = 0;
    Result rc = romfsMountFromTitle(tid, MEDIATYPE_NAND, "nfont");
    if (R_FAILED(rc)) {
        *code = (u32)rc;
        return unreadable(tid);
    }
    char path[64];
    snprintf(path, sizeof path, "nfont:/%s", fontrule_romfs_name(fam));
    errno = 0;
    FILE *fp = fopen(path, "rb");
    u32 lzsize = 0;
    u8 *lz = fp ? read_all(fp, 0, &lzsize) : NULL;
    int err = errno;
    if (fp) fclose(fp);
    romfsUnmount("nfont");
    if (lz && lzsize > 0x80 && !memcmp(lz, "CFNT", 4)) { /* a replaced font may be stored unpacked */
        u8 *b = lzsize < cap ? realloc(lz, cap) : lz;
        if (!b) { free(lz); return FE_MEM; }
        *out = b, *size = lzsize;
        return FE_OK;
    }
    if (!lz || lzsize < 8 || lz[0] != 0x11) {
        free(lz);
        *code = (u32)err;
        return !lz && err == ENOMEM ? FE_MEM : unreadable(tid);
    }
    u32 n = (lz[1] | lz[2] << 8 | lz[3] << 16);
    u8 *b = malloc(n > cap ? n : cap);
    int why = !b ? FE_MEM : !decompress_LZ11(b, n, NULL, lz + 4, lzsize - 4) ? FE_READ : FE_OK;
    free(lz);
    if (why) { free(b); return why; }
    *out = b, *size = n;
    return FE_OK;
}

u8 *sfont_load_nand(font_family fam, u32 *size) {
    u8 *b;
    u32 code;
    sfont_stock(fam, 0, &b, size, &code);
    return b;
}

int sfont_write(const u8 *cfnt, u32 size, const char *id, char *msg, int cap) {
    sfont_info cur;
    if (sfont_info_get(&cur)) { snprintf(msg, cap, "%s", tr(S_EMAP)); return -1; }
    if (size < sizeof(CFNT_s) || memcmp(cfnt, "CFNT", 4)) { snprintf(msg, cap, "%s", tr(S_ECFNT)); return -1; }
    if (size > SFONT_BLOCK_SIZE - 0x80) {
        snprintf(msg, cap, "%s", tr(S_EBIG));
        return -1;
    }
    u32 total = (0x80 + size + 0xFFF) & ~0xFFFu;
    slog("write: size %lu total %lu dst %08lX", size, total, cur.addr);
    u8 *buf = linearAlloc(total);
    if (!buf) { snprintf(msg, cap, "%s", tr(S_EMEM)); return -1; }
    memset(buf, 0, total);
    memcpy(buf, (void *)cur.addr, 0x80); /* keep state/type words of the running system */
    ((u32 *)buf)[0] = 2;
    ((u32 *)buf)[2] = size;
    /* tag shared with plugin/source/main.c: which font is in the block now */
    memset(buf + 0x40, 0, 0x20);
    memcpy(buf + 0x40, "FSWP", 4);
    if (id && fontid_valid(id)) memcpy(buf + 0x44, id, strlen(id) + 1);
    else buf[0x44] = (u8)0x3F;
    memcpy(buf + 0x80, cfnt, size);
    if (rebase(buf + 0x80, size, 0, cur.addr + 0x80)) {
        linearFree(buf);
        snprintf(msg, cap, "%s", tr(S_EPTR));
        return -1;
    }
    memcpy(buf + 0x80, "CFNU", 4);
    GSPGPU_FlushDataCache(buf, total);
    slog("write: relocated, copying");
    u8 *dst = (u8 *)cur.addr;
    /* 1) GSP DMA request (Azahar copies directly; on hardware the kernel may refuse a read-only destination).
     * 2) GPU raw copy (TextureCopy flag 8) in 4 KiB chunks, the method SharedFontTool used on hardware. */
    const char *how = "GSP DMA";
    Result rc = GX_RequestDma((u32 *)buf, (u32 *)dst, total);
    if (R_SUCCEEDED(rc)) gspWaitForDMA();
    slog("write: dma rc %08lX", rc);
    GSPGPU_InvalidateDataCache(dst, total);
    svcInvalidateProcessDataCache(CUR_PROCESS_HANDLE, (u32)dst, total);
    if (R_FAILED(rc) || memcmp(dst, buf, 0x80 + size)) {
        how = "GPU TextureCopy";
        rc = 0;
        for (u32 off = 0; off < total && R_SUCCEEDED(rc); off += 0x1000) {
            rc = GX_TextureCopy((u32 *)(buf + off), 0xFFFFFFFF, (u32 *)(dst + off), 0xFFFFFFFF, 0x1000, 8);
            if (R_SUCCEEDED(rc)) gspWaitForPPF();
        }
        slog("write: texcopy rc %08lX", rc);
        GSPGPU_InvalidateDataCache(dst, total);
        svcInvalidateProcessDataCache(CUR_PROCESS_HANDLE, (u32)dst, total);
    }
    int same = !memcmp(dst, buf, 0x80 + size);
    linearFree(buf);
    if (R_FAILED(rc)) snprintf(msg, cap, tr(S_EFAIL), how, rc);
    else if (!same) snprintf(msg, cap, tr(S_EDIFF), how);
    else snprintf(msg, cap, tr(S_DONE), size / 1024);
    return R_SUCCEEDED(rc) && same ? 0 : -1;
}

/* the font in the shared block as a file again: malloc'd CFNT with offsets */
static u8 *shared_copy(const sfont_info *i, u32 cap) {
    if (!i->size || i->size > SFONT_BLOCK_SIZE - 0x80) return NULL;
    u8 *copy = malloc(i->size > cap ? i->size : cap);
    if (!copy) return NULL;
    memcpy(copy, (u8 *)i->addr + 0x80, i->size);
    if (rebase(copy, i->size, i->addr + 0x80, 0)) { free(copy); return NULL; }
    memcpy(copy, "CFNT", 4);
    return copy;
}

u8 *sfont_load_shared(font_family f, u32 cap, u32 *size) {
    static const u8 type[FONT_COUNT] = {[FONT_STD] = 1, [FONT_CN] = 2, [FONT_KR] = 3, [FONT_TW] = 4};
    sfont_info i;
    *size = 0;
    if (sfont_info_get(&i) || i.type != type[f] || !memcmp((u8 *)i.addr + 0x40, "FSWP", 4)) return NULL; /* swapped: not the stock one */
    u8 *b = shared_copy(&i, cap);
    if (b) *size = i.size;
    return b;
}

C2D_Font sfont_snapshot(void) {
    sfont_info i;
    u8 *copy = sfont_info_get(&i) ? NULL : shared_copy(&i, 0);
    C2D_Font f = copy ? C2D_FontLoadFromMem(copy, i.size) : NULL;
    free(copy);
    return f;
}
