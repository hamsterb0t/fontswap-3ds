/* FontSwap app: per-game font settings (titles.ini / presets) and manual shared-font swap. */
#pragma once
#include <3ds.h>
#include <citro2d.h>
#include "fontrule.h"

#define FS_DIR "sdmc:/3ds/fontswap"
#define FS_FONTS FS_DIR "/fonts"
#define FS_PRESETS FS_DIR "/presets"
#define FS_TITLES FS_DIR "/titles.ini"
#define FS_LOCKOUT FS_DIR "/lockout.txt" /* TID -> SMDH region lockout, read by the auto-swap plugin */

/* ---- shared font (sfont.c) ---- */
#define SFONT_BLOCK_SIZE 0x332000u /* shared font memory block incl. 0x80 header (Azahar; SharedFontTool uses the same) */

typedef struct {
    u32 addr;              /* address the shared font block is mapped at (header; CFNT at +0x80) */
    u32 state, type, size; /* header words: load state (2 = loaded), font type (1 std 2 cn 3 kr 4 tw), font size */
    char sig[5];           /* "CFNU" once relocated */
    u32 glyphs;            /* sheets * glyphs per sheet */
    u32 nsheets;
    char scripts[64];      /* which test characters are mapped, e.g. "가 あ 漢 汉 Я é" */
} sfont_info;

void slog(const char *fmt, ...); /* appends a line to sdmc:/3ds/fontswap/fontswap.log */
int sfont_info_get(sfont_info *out);
/* why a font file could not be made */
enum { FE_OK, FE_ABSENT, FE_READ, FE_MEM, FE_WRITE, FE_MAKE };
/* Like sfont_load_nand, in a buffer of at least cap bytes; returns FE_*, *code gets the error number. */
int sfont_stock(font_family f, u32 cap, u8 **out, u32 *size, u32 *code);
/* Loads a stock font from the NAND system data archive (decompressed CFNT, malloc'd). */
u8 *sfont_load_nand(font_family f, u32 *size);
/* The font the console itself put into the shared block (CFNT in a buffer of at least cap bytes); NULL if it is another family or was swapped. */
u8 *sfont_load_shared(font_family f, u32 cap, u32 *size);
/* Loads an uncompressed .bcfnt file (malloc'd). */
u8 *sfont_load_file(const char *path, u32 *size);
/* The same in a buffer of at least cap bytes. */
u8 *sfont_load_file_cap(const char *path, u32 cap, u32 *size);
/* Writes a CFNT (file layout, offsets) into the shared font block. msg gets a status line in the app's language. 0 on success. */
/* id: font id written to the block tag (0x40 "FSWP"+id) shared with the auto-swap plugin; NULL/invalid = "?" (plugin always rewrites) */
int sfont_write(const u8 *cfnt, u32 size, const char *id, char *msg, int cap);
/* C2D font built from a copy of what is in the shared font block right now (independent of later swaps). */
C2D_Font sfont_snapshot(void);
/* Font name for a CFNT type word / guess. */
const char *sfont_type_name(u32 type);

/* ---- titles (titles.c) ---- */
#define MAX_TITLES 400
typedef struct {
    u64 tid;
    FS_MediaType media;
    char name[96];
    u32 lockout;
    int has_icon;
    C3D_Tex icon;
} title_info;

int titles_scan(title_info *out, int cap, int lang); /* SD + game card + NAND system apps with an SMDH */
C2D_Image title_icon(title_info *t);
void titles_free(title_info *t, int n);
