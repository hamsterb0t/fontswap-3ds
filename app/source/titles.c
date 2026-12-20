/* Installed titles with their SMDH (name, region lockout, 48x48 icon). */
#include <stdlib.h>
#include <string.h>
#include "app.h"

#define SMDH_SIZE 0x36C0

static int read_smdh(u64 tid, FS_MediaType media, u8 *smdh) {
    static const u32 icon_path[5] = {0, 0, 2, 0x6E6F6369 /* "icon" in the ExeFS */, 0};
    u32 arch[4] = {(u32)tid, (u32)(tid >> 32), media, 0};
    FS_Path ap = {PATH_BINARY, sizeof arch, arch}, fp = {PATH_BINARY, sizeof icon_path, icon_path};
    Handle h;
    if (R_FAILED(FSUSER_OpenFileDirectly(&h, ARCHIVE_SAVEDATA_AND_CONTENT, ap, fp, FS_OPEN_READ, 0))) return -1;
    u32 got = 0;
    Result rc = FSFILE_Read(h, &got, 0, smdh, SMDH_SIZE);
    FSFILE_Close(h);
    return R_SUCCEEDED(rc) && got == SMDH_SIZE && !memcmp(smdh, "SMDH", 4) ? 0 : -1;
}

static void smdh_name(const u8 *smdh, int lang, char *out, int cap) {
    int order[3] = {lang, 1, 0}; /* system language, English, Japanese */
    out[0] = 0;
    for (int k = 0; k < 3 && !out[0]; k++) {
        const u16 *s = (const u16 *)(smdh + 8 + order[k] * 0x200);
        ssize_t n = utf16_to_utf8((u8 *)out, s, cap - 1);
        if (n < 0) n = 0;
        if (n >= cap) n = cap - 1; /* returns the full length, written or not (a 32+ letter Japanese title is > 95 bytes):
                                    * out[n] was past name[96], i.e. in lockout = the title's region */
        while (n > 0 && !out[n - 1]) n--; /* a character that did not fit whole leaves zeros */
        out[n] = 0;
        for (char *p = out; *p; p++) if (*p == '\n') *p = ' ';
    }
}

static void add_icon(title_info *t, const u8 *smdh) {
    if (!C3D_TexInit(&t->icon, 64, 64, GPU_RGB565)) return;
    memset(t->icon.data, 0xFF, t->icon.size);
    u16 *dst = (u16 *)t->icon.data + (64 - 48) * 64;
    const u16 *src = (const u16 *)(smdh + 0x24C0);
    for (int j = 0; j < 48; j += 8) { /* rows of 8x8 tiles: 6 tiles in the icon, 8 in the texture */
        memcpy(dst, src, 48 * 8 * sizeof(u16));
        src += 48 * 8;
        dst += 64 * 8;
    }
    C3D_TexFlush(&t->icon);
    t->has_icon = 1;
}

int titles_scan(title_info *out, int cap, int lang) {
    static const FS_MediaType media[] = {MEDIATYPE_SD, MEDIATYPE_GAME_CARD, MEDIATYPE_NAND};
    u8 *smdh = malloc(SMDH_SIZE);
    u64 *ids = malloc(sizeof(u64) * 4096); /* the list also holds updates and add-on content */
    int n = 0;
    for (int m = 0; m < 3 && smdh && ids; m++) {
        u32 count = 0, got = 0;
        if (R_FAILED(AM_GetTitleCount(media[m], &count)) || !count) continue;
        if (count > 4096) count = 4096;
        if (R_FAILED(AM_GetTitleList(&got, media[m], count, ids))) continue;
        for (u32 i = 0; i < got && n < cap; i++) {
            u32 high = (u32)(ids[i] >> 32);
            if (media[m] == MEDIATYPE_NAND ? high != 0x00040010 : high != 0x00040000) continue; /* apps only */
            if (read_smdh(ids[i], media[m], smdh)) continue;
            title_info *t = &out[n];
            memset(t, 0, sizeof *t);
            t->tid = ids[i];
            t->media = media[m];
            t->lockout = *(u32 *)(smdh + 0x2018);
            smdh_name(smdh, lang, t->name, sizeof t->name);
            if (!t->name[0]) continue;
            add_icon(t, smdh);
            n++;
        }
    }
    free(smdh);
    free(ids);
    return n;
}

C2D_Image title_icon(title_info *t) {
    static const Tex3DS_SubTexture sub = {48, 48, 0.0f, 48 / 64.0f, 48 / 64.0f, 0.0f};
    C2D_Image img = {&t->icon, &sub};
    return img;
}

void titles_free(title_info *t, int n) {
    for (int i = 0; i < n; i++)
        if (t[i].has_icon) C3D_TexDelete(&t[i].icon);
}
