/* Which shared-font family a title needs (platform independent, no allocation).
 * Used by the fontswap logic (Luma pm hook / homebrew) and unit-tested on PC.
 */
#ifndef FONTSWAP_FONTRULE_H
#define FONTSWAP_FONTRULE_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { FONT_STD = 0, FONT_CN, FONT_KR, FONT_TW, FONT_COUNT } font_family;

/* CFG_Region values (libctru): 0 JPN 1 USA 2 EUR 3 AUS 4 CHN 5 KOR 6 TWN */
font_family fontrule_family_of_region(int cfg_region);

/* SMDH region lockout bits: 0 JPN 1 USA 2 EUR 3 AUS 4 CHN 5 KOR 6 TWN; 0x7FFFFFFF = region free */
#define SMDH_REGION_FREE 0x7FFFFFFFu

/* Parse a Luma locale.txt ("USA EN", "KOR KO", ...). Returns cfg region or -1. */
int fontrule_parse_locale(const char *text);

typedef struct {
    uint64_t title_id;
    font_family family;
} fontrule_override;

typedef struct {
    font_family family;   /* font the title should see */
    int swap;             /* 1 if it differs from the system font */
    const char *reason;   /* "override", "locale.txt", "smdh", "region-free", "system" */
} fontrule_result;

/* system_region: console CFG region. smdh_lockout: from the title's SMDH (0 if unknown).
 * locale_txt: contents of luma/titles/<tid>/locale.txt or NULL. overrides: user list (may be NULL). */
fontrule_result fontrule_decide(int system_region, uint64_t title_id, uint32_t smdh_lockout,
                                const char *locale_txt, const fontrule_override *overrides, int n_overrides);

/* NAND system data archive holding each font, and the file inside its RomFS */
uint64_t fontrule_archive_tid(font_family f);
const char *fontrule_romfs_name(font_family f);

/* ---- M2': font IDs, presets, titles.ini (fixed-size, no allocation) ---------------------------------
 * A font ID names a file built by tools/fontbuild.py: "std" "kr" "cn" "tw", merged "kr+std" "all" ...,
 * "+ext" suffix. File on SD: sdmc:/3ds/fontswap/fonts/<id with '+' -> '_'>.bcfnt. "auto"/"" = no setting.
 * Decision order (fontrule_decide_ex):
 *   1 user per-title (titles.ini)   2 active presets, per-title   3 user region rule
 *   4 active presets, region rule (title region = locale.txt region if present, else SMDH)
 *   5 locale.txt   6 SMDH region   7 system font                                                     */
#define FONTID_MAX 16
#define FONTRULE_NAME_MAX 96
#define FONTRULE_USE_MAX 128
enum { FONTRULE_REGION_FREE = 7, FONTRULE_NREGION = 8 }; /* rule slots: CFG regions 0..6 + region-free */

extern const char *const fontid_builtin[];
#define FONTID_BUILTIN_COUNT 13

int fontid_valid(const char *id);                 /* parts std/kr/cn/tw/all, optional trailing ext */
font_family fontid_base(const char *id);          /* family of the first part ("all" -> KR) */
const char *fontid_family_name(font_family f);    /* "std" "cn" "kr" "tw" */
/* 1 if font id contains family f's glyphs ("all" contains the four). */
int fontid_covers(const char *id, font_family f);
/* Font to write so the HOME menu (which keeps using the shared font after the title exits) still has the
 * console's own script: id itself if it covers `console`, else id with the console part added before a
 * trailing "+ext" (std -> std+kr, std+ext -> std+kr+ext). 0 = out is id unchanged, 1 = changed, -1 = bad id. */
int fontid_home_safe(const char *id, font_family console, char *out, int cap);
/* Fallback when that file is missing: console part first, "+ext" dropped (multi-language fonts already carry
 * every non-Han extra): cn -> kr+cn, cn+ext -> kr+cn (both in the default build). Same return values. */
int fontid_home_safe_alt(const char *id, font_family console, char *out, int cap);
int fontid_filename(const char *id, char *out, int cap); /* "kr+std" -> "kr_std.bcfnt"; 0 on success */
const char *fontrule_region_key(int r);           /* "JPN".."TWN", "FREE" */

typedef struct {
    uint64_t title_id;
    char font[FONTID_MAX];
} fontrule_entry;

typedef struct {
    char name[FONTRULE_NAME_MAX];                  /* display name (name=) */
    char use[FONTRULE_USE_MAX];                    /* titles.ini only: active presets "a,b" (use=) */
    char region_font[FONTRULE_NREGION][FONTID_MAX]; /* region.JPN= ... region.FREE=; "" = no rule */
    int home_swap;                                 /* titles.ini only: 1 (default) = plugin puts the console font back while HOME is open
                                                      and when the game exits (Luma plugin events; needs Luma, not Azahar). home_swap=0 turns off */
    int unified;                                   /* titles.ini only: 1 = one Korean + Japanese font for everything, written once
                                                      after boot and never switched (default 0 = automatic switching) */
    int home_safe;                                 /* titles.ini only: 1 (default) = keep the console's script, see fontid_home_safe (home_safe=0 turns off) */
    fontrule_entry *entries;                       /* caller-owned storage */
    int n_entries, cap_entries;
} fontrule_preset;

void fontrule_preset_init(fontrule_preset *p, fontrule_entry *storage, int cap);
/* Parses "key=value" lines: name=, use=, region.XXX=, <16 hex title id>=<font id>. ';' '#' comments and
 * [sections] are ignored. Returns the number of rejected lines (bad key/font id, or storage full). */
int fontrule_ini_parse(fontrule_preset *p, const char *text, int len);
/* Writes the preset back as ini text. Returns the length, or -1 if cap is too small. */
int fontrule_ini_write(const fontrule_preset *p, char *out, int cap);
/* font "auto"/""/NULL removes the entry. Returns 0, or -1 (bad id / full). */
int fontrule_preset_set(fontrule_preset *p, uint64_t title_id, const char *font);
const char *fontrule_preset_lookup(const fontrule_preset *p, uint64_t title_id);

/* Built-in rule presets (region rules only, no title lists). */
typedef struct {
    const char *id;     /* stable key used in use= */
    const char *name;   /* Korean display name */
    const char *rules;  /* ini text */
} fontrule_builtin_preset;
extern const fontrule_builtin_preset fontrule_builtin_presets[];
#define FONTRULE_BUILTIN_PRESET_COUNT 4

/* Title region: locale.txt region if given, else from SMDH (console region if its bit is set, otherwise
 * the lowest of JPN/USA/EUR/AUS, then KOR, CHN, TWN); FONTRULE_REGION_FREE if region free; -1 unknown. */
int fontrule_title_region(int system_region, uint32_t smdh_lockout, const char *locale_txt);

typedef struct {
    int system_region;
    uint64_t title_id;
    uint32_t smdh_lockout;
    const char *locale_txt;
    const fontrule_preset *user;                   /* titles.ini, may be NULL */
    const fontrule_preset *const *presets;         /* active presets in priority order, may be NULL */
    int n_presets;
} fontrule_input;

typedef struct {
    char font[FONTID_MAX];
    int title_region;
    int swap;            /* 1 if the font differs from the console's own font */
    const char *reason;  /* "title" "preset-title" "region-rule" "preset-region" "locale.txt" "smdh" "region-free" "system" */
    const char *preset;  /* name of the preset that decided, or NULL */
} fontrule_decision;

fontrule_decision fontrule_decide_ex(const fontrule_input *in);

#ifdef __cplusplus
}
#endif
#endif
