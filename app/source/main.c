/* FontSwap: per-game shared font settings + presets + manual swap.
 *   tab 0 기본   : all most people need: automatic (recommended) or one unified font, is everything in place, and
 *                  region files (luma/titles/TID/locale.txt) for Korean games that have none
 *   tab 1 게임별 : installed games -> font (auto or a font id), auto-saved to sdmc:/3ds/fontswap/titles.ini,
 *                  top screen shows what the decision logic (fontrule_decide_ex) picks and a preview
 *   tab 2 프리셋 : built-in rule presets + user presets (sdmc:/3ds/fontswap/presets/NAME.ini): turn on/off,
 *                  order, register the current per-game settings as a preset, apply a preset, delete
 *   tab 3 수동 교체: current shared font info, write a stock (NAND) or built (SD) font into it, restore
 * Words in twelve languages (uitext.c): the console's, or the one picked on tab 0 (FS_DIR/app.ini).
 * Touch only is enough; L/R switch tabs, D-pad/A also work, START quits. */
#include <dirent.h>
#include <errno.h>
#include <sys/statvfs.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "app.h"
#include "savefile.h"
#include "uitext.h"
#include "fontmake.h"
#include "fontfix.h"

/* ---------------------------------------------------------------- settings */
#define MAX_USER 512 /* = the plugin (g_ustore): titles past this are lost when the app saves titles.ini */
#define MAX_PRESETS 20
#define PRESET_CAP 128

typedef struct {
    char id[40];
    int builtin;
    fontrule_preset p;
    fontrule_entry store[PRESET_CAP];
} preset_slot;

static fontrule_entry g_user_store[MAX_USER];
static fontrule_preset g_user;
static preset_slot g_ps[MAX_PRESETS];
static int g_nps;
static const fontrule_preset *g_active[MAX_PRESETS];
static int g_nactive;
static char g_ini[MAX_USER * 40 + 2048];
static char g_msg[160];

static void msg(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(g_msg, sizeof g_msg, fmt, a);
    va_end(a);
}

static char *load_text(const char *path, int *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    char *b = malloc((size_t)n + 1);
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
    fclose(f);
    if (b) b[n] = 0, *len = (int)n;
    return b;
}

/* The plugin runs inside the game before its code and cannot cheaply read the title's SMDH, so the app caches
 * "<TID> <lockout>" lines for every installed title (rewritten on each app start, only when changed). */
static void write_lockout(const title_info *ti, int count) {
    static char buf[MAX_TITLES * 26 + 1], old[sizeof buf];
    static const char hx[] = "0123456789ABCDEF";
    int n = 0;
    for (int i = 0; i < count && i < MAX_TITLES; i++) {
        u64 t = ti[i].tid;
        u32 v = ti[i].lockout;
        for (int k = 15; k >= 0; k--) buf[n++] = hx[(t >> (k * 4)) & 15];
        buf[n++] = ' ';
        for (int k = 7; k >= 0; k--) buf[n++] = hx[(v >> (k * 4)) & 15];
        buf[n++] = '\n';
    }
    FILE *f = fopen(FS_LOCKOUT, "rb");
    int m = f ? (int)fread(old, 1, sizeof old, f) : -1;
    if (f) fclose(f);
    if (m == n && !memcmp(old, buf, (size_t)n)) return;
    f = fopen(FS_LOCKOUT, "wb");
    if (f) fwrite(buf, 1, (size_t)n, f), fclose(f);
}

static int save_preset(const fontrule_preset *p, const char *path) {
    int n = fontrule_ini_write(p, g_ini, sizeof g_ini);
    return n >= 0 && save_file(path, g_ini, (size_t)n) ? 0 : -1;
}

static void save_user(void) {
    if (save_preset(&g_user, FS_TITLES)) msg("%s", tr(S_SAVEFAIL));
}

static preset_slot *find_slot(const char *id, int n) {
    for (int i = 0; i < g_nps; i++)
        if ((int)strlen(g_ps[i].id) == n && !strncmp(g_ps[i].id, id, (size_t)n)) return &g_ps[i];
    return NULL;
}

static void rebuild_active(void) {
    g_nactive = 0;
    for (const char *p = g_user.use; *p;) {
        const char *e = strchr(p, ',');
        int n = e ? (int)(e - p) : (int)strlen(p);
        preset_slot *s = find_slot(p, n);
        if (s && g_nactive < MAX_PRESETS) g_active[g_nactive++] = &s->p;
        if (!e) break;
        p = e + 1;
    }
}

static int active_pos(const preset_slot *s) {
    for (int i = 0; i < g_nactive; i++)
        if (g_active[i] == &s->p) return i;
    return -1;
}

static void write_use(void) {
    g_user.use[0] = 0;
    for (int i = 0; i < g_nactive; i++) {
        const preset_slot *s = (const preset_slot *)((const char *)g_active[i] - offsetof(preset_slot, p));
        if (strlen(g_user.use) + strlen(s->id) + 2 >= sizeof g_user.use) break;
        if (i) strcat(g_user.use, ",");
        strcat(g_user.use, s->id);
    }
    save_user();
}

static void load_settings(void) {
    mkdir("sdmc:/3ds", 0777);
    mkdir(FS_DIR, 0777);
    mkdir(FS_PRESETS, 0777);
    fontrule_preset_init(&g_user, g_user_store, MAX_USER);
    int len;
    save_recover(FS_TITLES);
    char *t = load_text(FS_TITLES, &len);
    if (t) {
        int bad = fontrule_ini_parse(&g_user, t, len);
        if (bad) msg(tr(S_BADINI), bad);
        free(t);
    }
    g_nps = 0;
    for (int i = 0; i < FONTRULE_BUILTIN_PRESET_COUNT; i++) {
        preset_slot *s = &g_ps[g_nps++];
        fontrule_preset_init(&s->p, s->store, PRESET_CAP);
        snprintf(s->id, sizeof s->id, "%s", fontrule_builtin_presets[i].id);
        snprintf(s->p.name, sizeof s->p.name, "%s", fontrule_builtin_presets[i].name);
        s->builtin = 1;
        fontrule_ini_parse(&s->p, fontrule_builtin_presets[i].rules, (int)strlen(fontrule_builtin_presets[i].rules));
    }
    DIR *d = opendir(FS_PRESETS);
    struct dirent *e;
    while (d && (e = readdir(d)) && g_nps < MAX_PRESETS) {
        size_t n = strlen(e->d_name);
        if (n < 5 || n - 4 >= sizeof g_ps[0].id || strcmp(e->d_name + n - 4, ".ini")) continue;
        char path[300];
        snprintf(path, sizeof path, FS_PRESETS "/%s", e->d_name);
        if (!(t = load_text(path, &len))) continue;
        preset_slot *s = &g_ps[g_nps++];
        fontrule_preset_init(&s->p, s->store, PRESET_CAP);
        memcpy(s->id, e->d_name, n - 4);
        s->id[n - 4] = 0;
        s->builtin = 0;
        fontrule_ini_parse(&s->p, t, len);
        if (!s->p.name[0]) strcpy(s->p.name, s->id);
        free(t);
    }
    if (d) closedir(d);
    rebuild_active();
}

/* ---------------------------------------------------------------- drawing */
static C2D_TextBuf g_buf;
/* Fonts of the UI, own copies, never the live shared font (a swap must not break the UI). Each letter comes from the first one
 * that has it: [0] fonts/kr_std.bcfnt from the SD (Korean, Japanese, accents, Cyrillic) or a copy of the shared font, then the
 * console's stock fonts. */
enum { U_OWN, U_CN, U_TW, U_KR, U_STD, U_N };
static C2D_Font g_uf[U_N];
static s8 g_font_of[0x10000]; /* 0 = not looked up yet, else the font + 1 */
static int g_scr = 400;       /* width of the screen being drawn: text never runs past it */

#define COL(r, g, b) C2D_Color32(r, g, b, 0xFF)
#define INK COL(0x18, 0x18, 0x18)
#define DIM COL(0x70, 0x70, 0x70)
#define BLUE COL(0x20, 0x50, 0xC0)
#define BTN COL(0xD8, 0xDC, 0xE6)
#define BTN_ON COL(0x3C, 0x8C, 0x50)
#define SEL COL(0xC8, 0xDC, 0xFF)

static void text_f(C2D_Font font, float x, float y, float s, u32 col, const char *str) {
    C2D_Text t;
    C2D_TextFontParse(&t, font, g_buf, str);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, s, s, col);
}
static int has_glyph(int f, unsigned c) {
    return g_uf[f] && C2D_FontGlyphIndexFromCodePoint(g_uf[f], c) != C2D_FontGetInfo(g_uf[f])->alterCharIndex;
}

static int font_for(unsigned c) {
    if (c > 0xFFFF) return U_OWN;
    if (!g_font_of[c]) {
        int ui = ui_now(), first = ui == UL_ZH ? U_CN : ui == UL_TW ? U_TW : U_OWN, f = U_OWN;
        if (c >= 0x2E80 && has_glyph(first, c)) f = first;
        else for (int i = 0; i < U_N; i++) if (has_glyph(i, c)) { f = i; break; }
        g_font_of[c] = (s8)(f + 1);
    }
    return g_font_of[c] - 1;
}

static const char *utf8_next(const char *p, unsigned *c) {
    const unsigned char *u = (const unsigned char *)p;
    if (u[0] < 0x80) { *c = u[0]; return p + 1; }
    if ((u[0] & 0xE0) == 0xC0 && u[1]) { *c = (u[0] & 0x1F) << 6 | (u[1] & 0x3F); return p + 2; }
    if ((u[0] & 0xF0) == 0xE0 && u[1] && u[2]) { *c = (u[0] & 0x0F) << 12 | (u[1] & 0x3F) << 6 | (u[2] & 0x3F); return p + 3; }
    *c = '?';
    return p + 1;
}

/* Draws (or only measures) one line, returns its right end. citro2d scales every font by its cell height, which differs
 * (26 or 30 rows for letters of the same size; the Taiwan font has smaller letters in 20 rows, line height 24 instead of 30):
 * brought to the size and baseline of the 26-row ones. */
static float text_run(float x, float y, float s, u32 col, const char *str, int draw) {
    while (*str) {
        unsigned c;
        const char *e = utf8_next(str, &c);
        int f = font_for(c);
        while (*e) {
            const char *n = utf8_next(e, &c);
            if (c != ' ' && font_for(c) != f) break;
            e = n;
        }
        char run[256];
        size_t n = (size_t)(e - str) < sizeof run - 1 ? (size_t)(e - str) : sizeof run - 1;
        memcpy(run, str, n);
        run[n] = 0;
        const FINF_s *fi = C2D_FontGetInfo(g_uf[f]);
        const TGLP_s *g = fi->tglp;
        float u = s * 30 / 26, uf = u * 30 / (fi->lineFeed ? fi->lineFeed : 30); /* screen pixels per font pixel */
        float k = uf * g->cellHeight / 30, up = 21 * u - g->baselinePos * uf, w;
        C2D_Text t;
        C2D_TextFontParse(&t, g_uf[f], g_buf, run);
        C2D_TextOptimize(&t);
        if (draw) C2D_DrawText(&t, C2D_WithColor, x, y + up, 0.5f, k, k, col);
        C2D_TextGetDimensions(&t, k, k, &w, NULL);
        x += w;
        str = e;
    }
    return x;
}

/* at most `max` wide: smaller letters, on the same middle line, when a language needs more room */
static void text_fit(float x, float y, float s, float max, u32 col, const char *str) {
    float w = text_run(0, 0, s, 0, str, 0), k = w > max ? max / w : 1;
    text_run(x, y + 17 * s * (1 - k), s * k, col, str, 1);
}

static void text_mid(float x, float y, float s, float max, u32 col, const char *str) {
    float w = text_run(0, 0, s, 0, str, 0);
    text_fit(x - (w < max ? w : max) / 2, y, s, max, col, str);
}

static void text(float x, float y, float s, u32 col, const char *str) { text_fit(x, y, s, g_scr - 4 - x, col, str); }

static void textf(float x, float y, float s, u32 col, const char *fmt, ...) {
    char b[320];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    text(x, y, s, col, b);
}

static void button(float x, float y, float w, float h, const char *label, u32 bg, u32 fg) {
    C2D_DrawRectSolid(x, y, 0.3f, w, h, bg);
    text_mid(x + w / 2, y + (h - 17) / 2, 0.5f, w - 6, fg, label);
}

static int hit(touchPosition *tp, int x, int y, int w, int h) { return tp->px >= x && tp->px < x + w && tp->py >= y && tp->py < y + h; }

static const char *const sample[] = {"한국어 다람쥐 헌 쳇바퀴", "日本語 ひらがな カタカナ 漢字", "简体中文 汉字 显示",
                                     "繁體中文 漢字 顯示", "Àéîõü ÇÑßØ «€£¥»", "Привет Ωμέγα"};

static void draw_sample(C2D_Font f, float y, float s, float lh) {
    for (unsigned i = 0; i < sizeof sample / sizeof sample[0]; i++) text_f(f, 8, y + i * lh, s, INK, sample[i]);
}

static const char *region_name(int r) { return tr(S_RG + (r >= 0 && r < 8 ? r : 8)); }

static const char *reason_name(const char *r) {
    static const struct { const char *id; int s; } map[] = {
        {"title", S_WHY}, {"preset-title", S_WHY + 1}, {"region-rule", S_WHY + 2}, {"preset-region", S_WHY + 1},
        {"smdh", S_WHY + 3}, {"region-free", S_WHY + 4}, {"system", S_WHY + 5}};
    for (unsigned i = 0; i < sizeof map / sizeof map[0]; i++)
        if (r && !strcmp(r, map[i].id)) return tr(map[i].s);
    return r ? r : ""; /* locale.txt */
}

/* ---------------------------------------------------------------- state */
static u8 g_region; /* CFG region of this console */
static title_info g_titles[MAX_TITLES];
static int g_ntitles, g_tsel, g_ttop;
static int g_psel, g_ptop;
static C2D_Font g_prev; /* preview font of the game tab */
static u32 g_frame, g_last_change; /* the preview (up to 3 MB) loads only once the selection rests for 0.5 s */
static char g_prev_id[FONTID_MAX] = "-";

static void font_path(const char *id, char *out, int cap) {
    char fn[32];
    if (fontid_filename(id, fn, sizeof fn)) fn[0] = 0;
    snprintf(out, cap, FS_FONTS "/%s", fn);
}

static int file_exists(const char *p) {
    struct stat st;
    return !stat(p, &st);
}

/* Same HOME-safe choice as the plugin (plugin/source/main.c): NULL if the plugin writes `id` as is. */
static const char *home_safe_font(const char *id, char *buf, int cap) {
    char path[96];
    font_family fam = fontrule_family_of_region(g_region);
    font_path(id, path, sizeof path);
    if (g_user.home_swap && file_exists(path)) return NULL; /* the plugin puts the console font back for HOME */
    if (!g_user.home_safe || fontid_home_safe(id, fam, buf, cap) != 1) return NULL;
    font_path(buf, path, sizeof path);
    if (file_exists(path)) return buf;
    if (fontid_home_safe_alt(id, fam, buf, cap) == 1) {
        font_path(buf, path, sizeof path);
        if (file_exists(path)) return buf;
    }
    return NULL;
}

/* Auto-swap plugin status for the swap tab: installed where, and the last line of plugin.log. */
static int g_plg_there;
static char g_plg_last[160]; /* "" = no log */
static int g_luma_off, g_fixed; /* Luma3DS settings the plugin needs are off; put right just now: restart */
static void plugin_status(void) {
    g_plg_there = file_exists("sdmc:/luma/plugins/default.3gx");
    g_luma_off = fix_luma_off();
    g_plg_last[0] = 0;
    FILE *f = fopen(FS_DIR "/plugin.log", "rb");
    if (!f) return;
    char b[512];
    fseek(f, 0, SEEK_END);
    long n = ftell(f), from = n > (long)sizeof b - 1 ? n - (long)sizeof b + 1 : 0;
    fseek(f, from, SEEK_SET);
    size_t got = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[got] = 0;
    while (got && (b[got - 1] == '\n' || b[got - 1] == '\r')) b[--got] = 0;
    char *nl = strrchr(b, '\n');
    snprintf(g_plg_last, sizeof g_plg_last, "%.159s", nl ? nl + 1 : b);
    for (int len = (int)strlen(g_plg_last), i = 60, w = 0; i < len && w < 2; i++) /* wrap for the 400px screen */
        if (g_plg_last[i] == ' ' && i - (w ? 60 : 0) >= 60) g_plg_last[i] = '\n', w++, i += 60;
}

static CFG_Region family_region(font_family f) {
    static const CFG_Region r[] = {CFG_REGION_USA, CFG_REGION_CHN, CFG_REGION_KOR, CFG_REGION_TWN};
    return r[f];
}

static void load_preview(const char *id) {
    if (!strcmp(id, g_prev_id)) return;
    if (g_prev) C2D_FontFree(g_prev);
    char path[96];
    font_path(id, path, sizeof path);
    g_prev = C2D_FontLoad(path);
    if (!g_prev && !strchr(id, '+') && strcmp(id, "all")) g_prev = C2D_FontLoadSystem(family_region(fontid_base(id)));
    snprintf(g_prev_id, sizeof g_prev_id, "%s", id);
}

static void read_locale(u64 tid, char *out, int cap) {
    char path[64];
    snprintf(path, sizeof path, "sdmc:/luma/titles/%016llX/locale.txt", tid);
    out[0] = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return;
    int n = (int)fread(out, 1, (size_t)cap - 1, f);
    fclose(f);
    out[n < 0 ? 0 : n] = 0;
    for (char *p = out; *p; p++) if (*p == '\r' || *p == '\n') *p = 0;
}

static fontrule_decision decide(const title_info *t, char *locale, int cap) {
    read_locale(t->tid, locale, cap);
    fontrule_input in = {g_region, t->tid, t->lockout, locale[0] ? locale : NULL, &g_user, g_active, g_nactive};
    return fontrule_decide_ex(&in);
}

/* "kr+std" -> "Korea + Japan/US/Europe" */
static const char *font_name(const char *id) {
    static const struct { const char *id; int s; } map[] = {{"std", S_FSTD}, {"kr", S_RG + 5}, {"cn", S_RG + 4},
                                                            {"tw", S_RG + 6}, {"ext", S_FEXT}, {"all", S_FALL}};
    static char out[192];
    out[0] = 0;
    for (const char *p = id; *p;) {
        size_t n = strcspn(p, "+");
        const char *ko = NULL;
        for (unsigned i = 0; i < sizeof map / sizeof map[0]; i++)
            if (strlen(map[i].id) == n && !strncmp(p, map[i].id, n)) ko = tr(map[i].s);
        if (!ko) return id;
        if (out[0]) strcat(out, " + ");
        if (strlen(out) + strlen(ko) + 4 >= sizeof out) return id;
        strcat(out, ko);
        p += n + (p[n] == '+');
    }
    return out;
}

/* ---------------------------------------------------------------- tab 0: the simple screen */
#define UNIFIED_FONT "sdmc:/3ds/fontswap/fonts/uni_std_kr.bcfnt" /* tools/inplace.py, written by the plugin */
static int g_need[MAX_TITLES], g_nneed; /* games of another region without a locale.txt */

/* Such a game asks the console for its region and looks for files of that region; on another console some stop right after
 * the start. Luma's locale.txt gives the game's own region as the answer, to that game only. */
static const char *locale_for(const title_info *t) {
    static char b[8];
    static const char *const R[7] = {"JPN JP", "USA EN", "EUR EN", "AUS EN", "CHN ZH", "KOR KO", "TWN TW"};
    static const char *const L[12] = {"JP", "EN", "FR", "DE", "IT", "ES", "ZH", "KO", "NL", "PT", "RU", "TW"};
    if ((t->tid >> 32) != 0x00040000 || !t->lockout) return NULL;
    int r = fontrule_title_region(g_region, t->lockout, NULL); /* region free = 7 or more */
    if (r < 0 || r > 6 || r == g_region) return NULL;
    strcpy(b, R[r]);
    /* the console's language if games of that region have it */
    unsigned have = r == 1 ? 1u << 2 | 1u << 5 | 1u << 9 : r == 2 ? 0x73Cu : 0;
    if (ui_sys >= 0 && ui_sys < 12 && (have >> ui_sys & 1)) strcpy(b + 4, L[ui_sys]);
    return b;
}

static void scan_need(void) {
    char loc[32];
    g_nneed = 0;
    for (int i = 0; i < g_ntitles; i++) {
        if (!locale_for(&g_titles[i])) continue;
        read_locale(g_titles[i].tid, loc, sizeof loc);
        if (!loc[0]) g_need[g_nneed++] = i;
    }
}

/* One file per frame, so the screen shows how far it is; then the result stays until a key or touch. */
static int g_mk = -1, g_mk_ok, g_mk_bad; /* next entry of g_need[], -1 = not working */
static int g_note;                       /* the result is shown */

/* ---- font files, made here from the console's own fonts (they are Nintendo's, so they cannot be shipped) */
enum { J_REGION, J_FONT };
static int g_job; /* what g_mk counts: region files or font files */
static struct { const char *name; s8 fam, dual; u8 must; } g_fj[8]; /* fam: copy of that stock font, -1 = fontmake() */
static int g_nfj, g_nofont;
static const char *const FNAME[] = {"std", "cn", "kr", "tw"}; /* by font_family */
/* why files could not be made (each cause once), and a start refused for lack of room */
static struct { const char *font; int why; u32 code; } g_why[3];
static int g_nwhy;
static u32 g_need_mb, g_free_mb;
static void swap_scan(void);

static fix_err g_neterr;         /* why a missing font could not be installed */
static u32 g_fcode;              /* the number that goes with it */
static u8 g_fneed;               /* stock fonts (1 << family) this console does not have, nor a copy of them */
static int g_ask, g_dl = -1;     /* asking whether to get them; percent while getting them */
static int g_choose, g_restored; /* the Korean font was replaced: asking to restore or keep it; restored just now: restart */
static int g_shown;              /* the box is on the screen: the slow work may start */
static C3D_RenderTarget *g_bot;
static void draw_note(void);

static int g_oddtried; /* fonts in another order were tried once in this run */
static void fonts_scan(void) {
    static const struct { const char *n; font_family f; } S[] = {{"std", FONT_STD}, {"kr", FONT_KR}, {"cn", FONT_CN}, {"tw", FONT_TW}};
    char p[80];
    font_family own = fontrule_family_of_region(g_region);
    g_nfj = g_nofont = 0;
#define JOB(nm, fm, du, mu) g_fj[g_nfj].name = nm, g_fj[g_nfj].fam = (s8)(fm), g_fj[g_nfj].dual = du, g_fj[g_nfj++].must = mu
    for (int i = 0; i < 4; i++) JOB(S[i].n, S[i].f, 0, S[i].f == own || i < 2);
    if (own == FONT_STD) { JOB("dual_std_kr", -1, 1, 1); JOB("uni_std_kr", -1, 0, 1); }
    if (own == FONT_KR) { JOB("kr_std", -1, 0, 1); } /* Japanese games with a Korean patch */
#undef JOB
    for (int i = 0; i < g_nfj; i++) {
        snprintf(p, sizeof p, FS_FONTS "/%s.bcfnt", g_fj[i].name);
        if ((g_fj[i].must || file_exists(p)) && !fix_file_ok(p)) g_nofont = 1; /* missing, or there but cut off */
        if (g_fj[i].fam >= 0 && !g_oddtried && fix_file_odd(p)) g_nofont = 1;
    }
    for (int i = 1; i < g_nfj; i++) /* the needed ones first: on a full card the others must not take their room */
        for (int j = i; j > 0 && g_fj[j].must && !g_fj[j - 1].must; j--) {
            __typeof__(g_fj[0]) t = g_fj[j];
            g_fj[j] = g_fj[j - 1], g_fj[j - 1] = t;
        }
}

/* one cause for the result screen and the log */
static int fail(const char *font, int why, u32 code) {
    slog("font %s: failed %d (%08lX)", font, why, code);
    for (int i = 0; i < g_nwhy; i++)
        if (g_why[i].why == why && !strcmp(g_why[i].font, font)) return 0;
    if (g_nwhy < 3) g_why[g_nwhy].font = font, g_why[g_nwhy].why = why, g_why[g_nwhy++].code = code;
    return 0;
}

/* a stock font to build from: the console's own, else a copy of it (fontfix.c) */
static u8 *font_source(font_family fam, u32 cap, u32 *n) {
    u8 *b;
    u32 code;
    int why = fix_load(fam, fontrule_family_of_region(g_region), cap, &b, n, &code);
    if (why) fail(FNAME[fam], why, code);
    return b;
}

/* what a font is like, for the log: stock ones are all the same */
static void log_font(const char *name, const u8 *b, u32 n) {
    u32 t = b[0x24] | b[0x25] << 8 | b[0x26] << 16 | (u32)b[0x27] << 24;
    if (n < 0x80 || t > n - 0x18) t = 0x3C;
    slog("font %s: %lu bytes, lines %u, size %u %u %u, cells %ux%u base %u, format %u, %u sheets, at %lX", name, n, b[0x1D], b[0x30], b[0x31], b[0x32],
         b[t], b[t + 1], b[t + 2], b[t + 10] | b[t + 11] << 8, b[t + 8] | b[t + 9] << 8, t);
}

/* 1 = the file is there now. Written under another name first, so a half-written font is never taken for a good one. */
static int font_make(int i) {
    char p[80], tmp[88];
    u32 n = 0, kn = 0;
    u8 *out;
    snprintf(p, sizeof p, FS_FONTS "/%s.bcfnt", g_fj[i].name);
    int there = fix_file_ok(p), odd = there && g_fj[i].fam >= 0 && fix_file_odd(p);
    if (there && !odd) return 1;
    if (g_fj[i].fam >= 0) {
        if (odd) { /* only its order is changed; one that cannot be read is left alone */
            g_oddtried = 1;
            if (!(out = sfont_load_file(p, &n))) return 1;
            if (fontmake_usual(out, n)) { free(out); return 1; }
        } else if (!(out = font_source((font_family)g_fj[i].fam, 0, &n))) {
            if (!g_fj[i].must) remove(p); /* damaged, cannot be made again and can be done without: not reported each time */
            return 0;
        }
        if (!fontmake_usual(out, n)) { /* a replaced font in another order: the plugin could not put it back */
            size_t on = 0;
            u8 *b = realloc(out, n > FONTMAKE_LIMIT ? n : FONTMAKE_LIMIT);
            int rc = b ? fontmake_plain(b, n, FONTMAKE_LIMIT, &on) : -2;
            slog("font %s: put in order: %d, %lu bytes", g_fj[i].name, rc, (u32)on);
            if (b) out = b;
            if (rc) { free(out); return fail(g_fj[i].name, rc == -2 ? FE_MEM : FE_MAKE, (u32)-rc); }
            n = (u32)on;
        }
    } else { /* made inside the buffer of the std font: a second one of 3 MB is more than some consoles have left */
        if (!(out = font_source(FONT_STD, FONTMAKE_LIMIT, &n))) return 0;
        u8 *kr = font_source(FONT_KR, 0, &kn);
        if (!kr) { free(out); return 0; }
        size_t on = 0;
        log_font(FNAME[FONT_STD], out, n), log_font(FNAME[FONT_KR], kr, kn);
        int rc = fontmake(out, n, kr, kn, g_fj[i].dual, out, FONTMAKE_LIMIT, &on);
        slog("font %s: %d, %lu bytes", g_fj[i].name, rc, (u32)on);
        free(kr);
        if (rc) { free(out); return fail(g_fj[i].name, rc == -2 ? FE_MEM : FE_MAKE, (u32)-rc); }
        n = (u32)on;
    }
    if (!odd) remove(p); /* a damaged one: makes room */
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    errno = 0;
    FILE *f = fopen(tmp, "wb");
    int ok = f && fwrite(out, 1, n, f) == n;
    if (f && fclose(f)) ok = 0;
    free(out);
    if (ok && odd) { /* the only copy of that font may be this file: put aside until the new one is in its place */
        char old[88];
        snprintf(old, sizeof old, "%s.old", p);
        remove(old);
        ok = !rename(p, old);
        if (ok && rename(tmp, p)) ok = 0, rename(old, p);
        else if (ok) remove(old);
    } else if (ok && rename(tmp, p)) ok = 0;
    if (!ok) {
        int err = errno;
        remove(tmp);
        return fail(g_fj[i].name, FE_WRITE, (u32)err);
    }
    return 1;
}

/* the stock fonts (1 << family) that the missing files are made of */
static u8 fonts_want(void) {
    char p[80];
    u8 want = 0;
    for (int i = 0; i < g_nfj; i++) {
        snprintf(p, sizeof p, FS_FONTS "/%s.bcfnt", g_fj[i].name);
        if (g_fj[i].must && !fix_file_ok(p)) want |= g_fj[i].fam < 0 ? 1 << FONT_STD | 1 << FONT_KR : 1 << g_fj[i].fam;
    }
    return want;
}

/* those of them that are nowhere to be had */
static u8 fonts_absent(void) {
    u8 want = fonts_want(), none = 0;
    for (int f = 0; f < FONT_COUNT; f++) {
        u32 n, code;
        u8 *b;
        if (!(want >> f & 1) || !fix_absent((font_family)f)) continue;
        if (fix_load((font_family)f, fontrule_family_of_region(g_region), 0, &b, &n, &code) || fontmake_check(b, n)) none |= 1 << f;
        free(b);
    }
    return none;
}

/* room the needed files still take, against the room left on the SD Card */
static int sd_has_room(void) {
    static const u32 STOCK[] = {3124592, 2937484, 1400192, 3350100}; /* by font_family */
    u64 need = 0, gone = 0;
    char p[80], tmp[88];
    for (int i = 0; i < g_nfj; i++) {
        struct stat st;
        snprintf(p, sizeof p, FS_FONTS "/%s.bcfnt", g_fj[i].name);
        snprintf(tmp, sizeof tmp, "%s.tmp", p);
        remove(tmp); /* left by a run that was cut off */
        if (!g_fj[i].must || fix_file_ok(p)) continue;
        need += (g_fj[i].fam < 0 ? FONTMAKE_LIMIT : STOCK[g_fj[i].fam]) + 0x10000;
        if (!stat(p, &st)) gone += (u64)st.st_size; /* a damaged one makes room */
    }
    struct statvfs v;
    if (statvfs("sdmc:/", &v)) return 1; /* unknown: try */
    u64 room = (u64)v.f_bsize * v.f_bavail + gone;
    if (room >= need) return 1;
    g_need_mb = (u32)((need + 0xFFFFF) >> 20), g_free_mb = (u32)(room >> 20);
    slog("font files: %lu MB needed, %lu MB free", g_need_mb, g_free_mb);
    return 0;
}

static void fonts_next(void) {
    g_fneed = fonts_absent();
    if (g_fneed) g_ask = 1; /* only installing into the console's memory needs a yes */
    else g_mk = 0;
}

static void fonts_start(void) {
    if (!g_nofont || g_mk >= 0 || g_ask || g_choose) return;
    g_job = J_FONT;
    g_mk_ok = g_mk_bad = g_nwhy = g_shown = 0;
    g_need_mb = 0;
    g_neterr = FF_OK, g_fcode = 0;
    mkdir(FS_FONTS, 0777);
    if (!sd_has_room()) { g_note = 1; return; }
    if (fonts_want() >> FONT_KR & 1 && fix_kr_replaced()) g_choose = 1;
    else fonts_next();
}

static void dl_step(int percent) {
    g_dl = percent;
    aptMainLoop(); /* answers the system; HOME and sleep are off meanwhile */
    C2D_TextBufClear(g_buf);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(g_bot, COL(0xF6, 0xF6, 0xF2));
    C2D_SceneBegin(g_bot);
    g_scr = 320;
    draw_note();
    C3D_FrameEnd(0);
}

static void ask_input(u32 k, touchPosition *tp, int touched) {
    int yes = k & KEY_A || (touched && hit(tp, 30, 140, 126, 28)), no = k & KEY_B || (touched && hit(tp, 164, 140, 126, 28));
    if (!yes && !no) return;
    g_ask = 0;
    if (yes) {
        aptSetHomeAllowed(false), aptSetSleepAllowed(false);
        for (int f = 0; f < FONT_COUNT && !g_neterr; f++)
            if (g_fneed >> f & 1) g_neterr = fix_install((font_family)f, dl_step, &g_fcode);
        g_dl = -1;
        aptSetSleepAllowed(true), aptSetHomeAllowed(true);
    }
    g_mk = 0; /* also after a no or a failure: the files that do not need it */
}

static void choose_input(u32 k, touchPosition *tp, int touched) {
    int restore = k & KEY_X || (touched && hit(tp, 20, 124, 280, 30)), keep = k & KEY_A || (touched && hit(tp, 20, 160, 280, 30));
    if (g_neterr == FF_LOST) restore |= keep, keep = 0; /* nothing else until the console has its font again */
    if (keep) {
        g_choose = 0, g_neterr = FF_OK;
        fonts_next();
    } else if (restore) {
        g_choose = 0;
        aptSetHomeAllowed(false), aptSetSleepAllowed(false);
        g_neterr = fix_restore_kr(dl_step, &g_fcode);
        g_dl = -1;
        if (g_neterr != FF_LOST) aptSetSleepAllowed(true), aptSetHomeAllowed(true);
        if (g_neterr) { g_choose = 1; return; } /* the reason is shown there: again, or keep */
        g_restored = 1;
        for (int i = 0; i < g_nfj; i++) { /* made of the other font: anew. Only those that this app makes on this console. */
            char p[80];
            snprintf(p, sizeof p, FS_FONTS "/%s.bcfnt", g_fj[i].name);
            if (g_fj[i].must && (g_fj[i].fam < 0 || g_fj[i].fam == FONT_KR)) remove(p);
        }
        fonts_scan();
        fonts_next();
    }
}

static int g_mktotal(void) { return g_job == J_FONT ? g_nfj : g_nneed; }

static void make_start(void) {
    if (!g_nneed || g_mk >= 0) return;
    g_job = J_REGION;
    g_mk = g_mk_ok = g_mk_bad = 0;
    mkdir("sdmc:/luma", 0777);
    mkdir("sdmc:/luma/titles", 0777);
}

static void make_step(void) {
    if (g_mk >= g_mktotal()) {
        g_mk = -1;
        g_note = 1;
        if (g_job == J_FONT) fonts_scan(), swap_scan();
        else scan_need();
        return;
    }
    if (g_job == J_FONT) {
        if (font_make(g_mk)) g_mk_ok++;
        else if (g_fj[g_mk].must) g_mk_bad++;
        g_mk++;
        return;
    }
    char p[72];
    int n = snprintf(p, sizeof p, "sdmc:/luma/titles/%016llX", g_titles[g_need[g_mk]].tid);
    mkdir(p, 0777);
    strcpy(p + n, "/locale.txt");
    int ok = file_exists(p); /* never over a file that is there */
    FILE *f = ok ? NULL : fopen(p, "wb");
    const char *loc = locale_for(&g_titles[g_need[g_mk]]);
    if (f) ok = loc && fwrite(loc, 1, 6, f) == 6;
    if (f && fclose(f)) ok = 0;
    if (ok) g_mk_ok++; else g_mk_bad++;
    g_mk++;
}

/* on top of a note's white box: button() draws its background below that */
static void note_button(float x, float y, float w, float h, const char *label, u32 bg, u32 fg) {
    C2D_DrawRectSolid(x, y, 0.5f, w, h, bg);
    text_mid(x + w / 2, y + (h - 17) / 2, 0.5f, w - 6, fg, label);
}
static void ok_button(float y) { note_button(120, y, 80, 22, "OK", BTN, INK); }

static const char *net_why(char *b, size_t cap) {
    snprintf(b, cap, tr(g_neterr == FF_NET ? S_ENET : g_neterr == FF_NAND ? S_ENAND : g_neterr == FF_POWER ? S_ELOW : g_neterr == FF_MEM ? S_EMEM : S_EINST), g_fcode);
    return b;
}

/* the result of a font job with files missing: what could not be read or written, and what to do about it */
static void draw_font_fail(void) {
    static const int W[] = {[FE_ABSENT] = S_FE_ABSENT, [FE_READ] = S_FE_READ, [FE_MEM] = S_EMEM, [FE_WRITE] = S_FE_WRITE, [FE_MAKE] = S_FE_MAKE};
    const u32 red = COL(0xC0, 0x30, 0x30);
    char b[240];
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 240, C2D_Color32(0, 0, 0, 110));
    C2D_DrawRectSolid(8, 40, 0.5f, 304, 168, red);
    C2D_DrawRectSolid(11, 43, 0.5f, 298, 162, COL(0xFF, 0xFF, 0xFF));
    text_mid(160, 50, 0.55f, 290, red, tr(S_FFAIL));
    float y = 76;
    if (g_need_mb) {
        text_mid(160, y, 0.5f, 290, INK, tr(S_FE_FULL));
        snprintf(b, sizeof b, tr(S_FE_SPACE), g_need_mb, g_free_mb);
        text_mid(160, y + 22, 0.5f, 290, INK, b);
    } else {
        snprintf(b, sizeof b, tr(S_FAILN), g_mk_bad);
        text_mid(160, y, 0.48f, 290, INK, b);
        for (int i = 0; i < g_nwhy; i++) {
            int why = g_why[i].why;
            const char *what = tr(why == FE_WRITE && g_why[i].code == ENOSPC ? S_FE_FULL : W[why]);
            snprintf(b, sizeof b, "%s: %s (%08lX)", g_why[i].font, what, g_why[i].code);
            text_mid(160, y += 20, 0.45f, 290, INK, b);
        }
        if (g_neterr) { /* why the missing font could not be got */
            text_mid(160, y + 22, 0.45f, 290, red, net_why(b, sizeof b));
        }
    }
    ok_button(178);
}

/* the Korean font was replaced: restore it or keep it */
static void draw_choose(void) {
    const u32 red = COL(0xC0, 0x30, 0x30), white = COL(0xFF, 0xFF, 0xFF);
    char b[240];
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 240, C2D_Color32(0, 0, 0, 110));
    C2D_DrawRectSolid(8, 40, 0.5f, 304, 160, g_neterr ? red : BLUE);
    C2D_DrawRectSolid(11, 43, 0.5f, 298, 154, white);
    if (g_neterr == FF_LOST) { /* restoring took the old font away and the new one is not in yet */
        text_mid(160, 54, 0.62f, 288, red, tr(S_LOST1));
        text_mid(160, 82, 0.48f, 288, INK, tr(S_LOST2));
        text_mid(160, 102, 0.45f, 288, INK, net_why(b, sizeof b));
        snprintf(b, sizeof b, "A  %s", tr(S_RGET));
        note_button(20, 130, 280, 40, b, BTN_ON, white);
        return;
    }
    text_mid(160, 48, 0.58f, 288, g_neterr ? red : BLUE, tr(g_neterr ? S_RFAIL : S_RQ1));
    text_mid(160, 72, 0.45f, 288, INK, g_neterr ? net_why(b, sizeof b) : tr(S_RQ2));
    text_mid(160, 88, 0.45f, 288, INK, tr(S_RQ3));
    text_mid(160, 104, 0.45f, 288, red, tr(S_RQ4));
    snprintf(b, sizeof b, "X  %s", tr(S_RGET));
    note_button(20, 124, 280, 30, b, BTN_ON, white);
    snprintf(b, sizeof b, "A  %s", tr(S_RKEEP));
    note_button(20, 160, 280, 30, b, BTN, INK);
}

/* over the bottom screen: working (bar, name of the game) or the result */
static void draw_note(void) {
    if (g_mk < 0 && !g_note && !g_ask && !g_choose && g_dl < 0) return;
    if (g_choose && g_dl < 0) { draw_choose(); return; }
    if (g_mk < 0 && !g_ask && g_dl < 0 && g_job == J_FONT && (g_mk_bad || g_need_mb)) { draw_font_fail(); return; }
    const u32 red = COL(0xC0, 0x30, 0x30), edge = g_mk >= 0 || g_ask || g_dl >= 0 ? BLUE : g_mk_bad ? red : BTN_ON;
    char b[200];
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 240, C2D_Color32(0, 0, 0, 110));
    C2D_DrawRectSolid(16, 58, 0.5f, 288, 116, edge);
    C2D_DrawRectSolid(19, 61, 0.5f, 282, 110, COL(0xFF, 0xFF, 0xFF));
    if (g_dl >= 0) {
        text_mid(160, 68, 0.62f, 270, edge, tr(S_DLING));
        C2D_DrawRectSolid(34, 98, 0.5f, 252, 14, BTN);
        C2D_DrawRectSolid(34, 98, 0.5f, 252.0f * g_dl / 100, 14, BTN_ON);
        snprintf(b, sizeof b, "%d%%", g_dl);
        text_mid(160, 118, 0.45f, 270, INK, b);
        text_mid(160, 144, 0.45f, 270, DIM, tr(S_WAIT));
    } else if (g_ask) {
        text_mid(160, 68, 0.6f, 270, edge, tr(S_ASK1));
        text_mid(160, 94, 0.5f, 270, INK, tr(S_ASK2));
        text_mid(160, 114, 0.5f, 270, INK, tr(S_ASK3));
        note_button(30, 140, 126, 28, tr(S_GET), BTN_ON, COL(0xFF, 0xFF, 0xFF));
        note_button(164, 140, 126, 28, tr(S_CANCEL), BTN, INK);
    } else if (g_mk >= 0) {
        int all = g_mktotal(), i = g_mk < all ? g_mk : all - 1;
        text_mid(160, 68, 0.62f, 270, edge, tr(g_job == J_FONT ? S_FMAKING : S_MAKING));
        C2D_DrawRectSolid(34, 98, 0.5f, 252, 14, BTN);
        C2D_DrawRectSolid(34, 98, 0.5f, 252.0f * g_mk / all, 14, BTN_ON);
        snprintf(b, sizeof b, "%d / %d   %s", g_mk, all, g_job == J_FONT ? g_fj[i].name : g_titles[g_need[i]].name);
        text_mid(160, 118, 0.45f, 270, INK, b);
        text_mid(160, 144, 0.45f, 270, DIM, tr(S_WAIT));
    } else {
        text_mid(160, 70, 0.62f, 270, edge, tr(g_job == J_FONT ? g_restored ? S_RDONE : S_FMADE : !g_mk_ok ? S_SD : S_MADE));
        snprintf(b, sizeof b, tr(S_MADE2), g_mk_ok);
        if (g_job == J_FONT && g_restored) snprintf(b, sizeof b, "%s", tr(S_FIXED));
        if (g_mk_ok) text_mid(160, 102, 0.5f, 270, INK, b);
        snprintf(b, sizeof b, tr(S_FAILN), g_mk_bad);
        if (g_mk_bad) text_mid(160, 124, 0.48f, 270, red, b);
        ok_button(146);
    }
}

/* ---- language of this app */
#define UI_CFG FS_DIR "/app.ini"
static int g_lsel = -1; /* row of the language list, -1 = closed */
static const u8 UL_SHOW[UL_N] = {UL_KO, UL_EN, UL_JA, UL_ZH, UL_TW, UL_FR, UL_DE, UL_IT, UL_ES, UL_PT, UL_NL, UL_RU};

static void lang_load(void) {
    char line[64], id[16];
    save_recover(UI_CFG);
    FILE *f = fopen(UI_CFG, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f))
        if (sscanf(line, " ui_language=%15[a-z_]", id) == 1) ui_pick = ui_from_id(id);
    fclose(f);
}

static void lang_set(int pick) {
    char out[64];
    ui_pick = pick;
    memset(g_font_of, 0, sizeof g_font_of);
    msg("%s", tr(S_HELP)); /* the old message is in the old language */
    int n = snprintf(out, sizeof out, "ui_language=%s\n", pick >= 0 ? UL_ID[pick] : "auto");
    if (!save_file(UI_CFG, out, (size_t)n)) msg("%s", tr(S_SAVEFAIL));
}

/* row 0 = follow the console, then two columns of six */
static void lang_box(int i, int *x, int *y, int *w) {
    *x = i ? 8 + 154 * ((i - 1) / 6) : 8;
    *y = i ? 68 + 28 * ((i - 1) % 6) : 34;
    *w = i ? 150 : 304;
}

static int lang_row(void) {
    for (int i = 0; i < UL_N; i++) if (ui_pick == UL_SHOW[i]) return i + 1;
    return 0;
}

static void lang_input(u32 k, touchPosition *tp, int touched) {
    int pick = -1;
    if (k & KEY_DUP) g_lsel = (g_lsel + UL_N) % (UL_N + 1);
    if (k & KEY_DDOWN) g_lsel = (g_lsel + 1) % (UL_N + 1);
    if (k & (KEY_DLEFT | KEY_DRIGHT) && g_lsel) g_lsel += g_lsel > 6 ? -6 : 6;
    if (k & KEY_A) pick = g_lsel;
    for (int i = 0; touched && i <= UL_N; i++) {
        int x, y, w;
        lang_box(i, &x, &y, &w);
        if (hit(tp, x, y, w, 26)) pick = i;
    }
    if (k & KEY_B) g_lsel = -1;
    if (pick >= 0) lang_set(pick ? UL_SHOW[pick - 1] : -1), g_lsel = -1;
}

static void lang_draw(void) {
    const u32 white = COL(0xFF, 0xFF, 0xFF);
    char a[96];
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 240, COL(0xF6, 0xF6, 0xF2));
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 28, BLUE);
    snprintf(a, sizeof a, ui_now() == UL_EN ? "%s" : "%s (Language)", tr(S_LANG));
    text_mid(160, 5, 0.55f, 300, white, a);
    for (int i = 0; i <= UL_N; i++) {
        int x, y, w, on = i == lang_row();
        lang_box(i, &x, &y, &w);
        if (i) snprintf(a, sizeof a, "%s", UL_NAME[UL_SHOW[i - 1]]);
        else snprintf(a, sizeof a, tr(S_AUTOLANG), UL_NAME[ui_sys]);
        if (i == g_lsel) C2D_DrawRectSolid(x - 2, y - 2, 0.5f, w + 4, 30, COL(0xE6, 0x6E, 0x28));
        C2D_DrawRectSolid(x, y, 0.5f, w, 26, on ? BTN_ON : BTN);
        text_mid(x + w / 2, y + 5, 0.5f, w - 8, on ? white : INK, a);
    }
}

static void home_top(void) {
    int std = fontrule_family_of_region(g_region) == FONT_STD, uni = g_user.unified && std;
    text(8, 4, 0.5f, BLUE, tr(S_TITLE));
    int font = file_exists(uni ? UNIFIED_FONT : std ? FS_FONTS "/dual_std_kr.bcfnt" : FS_FONTS "/std.bcfnt") ||
               (!uni && std && file_exists(FS_FONTS "/kr.bcfnt"));
    const u32 red = COL(0xC0, 0x30, 0x30);
    if (g_fixed && font && g_plg_there) text(8, 30, 0.55f, BTN_ON, tr(S_FIXED));
    else if (!g_plg_there) text(8, 30, 0.55f, red, tr(S_NOPLG));
    else if (!font) text(8, 30, 0.55f, red, tr(S_NOFONT));
    else if (g_luma_off) text(8, 30, 0.55f, red, tr(S_LOFF));
    else text(8, 30, 0.6f, BTN_ON, tr(S_READY));
    textf(8, 58, 0.5f, INK, tr(S_MODE), tr(uni ? S_MUNI : S_MAUTO));
    text(8, 78, 0.45f, DIM, tr(uni ? S_UNI1 : S_AUTO1));
    text(8, 94, 0.45f, DIM, tr(uni ? S_UNI2 : S_AUTO2));
    if (g_nneed) {
        textf(8, 124, 0.5f, INK, tr(S_NEED), g_nneed);
        for (int i = 0; i < g_nneed && i < 3; i++) {
            char b[104];
            snprintf(b, sizeof b, "· %s", g_titles[g_need[i]].name);
            text_fit(16, 142 + i * 15, 0.45f, i == 2 && g_nneed > 3 ? 270 : 370, INK, b);
        }
        if (g_nneed > 3) textf(296, 172, 0.45f, DIM, tr(S_MORE), g_nneed - 3);
        text(8, 192, 0.45f, DIM, tr(S_NEEDHINT));
    } else {
        text(8, 124, 0.45f, DIM, tr(S_ALLOK));
    }
}

static void choice_button(int y, int on, const char *label) {
    char b[160];
    snprintf(b, sizeof b, "%s%s", on ? "● " : "", label);
    button(10, y, 300, 36, b, on ? BTN_ON : BTN, on ? COL(0xFF, 0xFF, 0xFF) : INK);
}

static int can_fix(void) { return !g_fixed && ((!g_plg_there && fix_has_plugin()) || g_luma_off); }

static void home_bottom(void) {
    int std = fontrule_family_of_region(g_region) == FONT_STD, uni = g_user.unified && std;
    char b[96];
    choice_button(36, !uni, tr(S_MAUTO));
    if (std) choice_button(78, uni, tr(S_MUNI));
    if (g_nofont) button(10, 120, 300, 36, tr(S_FMAKE), BLUE, COL(0xFF, 0xFF, 0xFF)); /* first; then the region files */
    else if (can_fix()) button(10, 120, 300, 36, tr(S_FIX), BLUE, COL(0xFF, 0xFF, 0xFF));
    else if (g_nneed) button(10, 120, 300, 36, tr(S_MAKE), BLUE, COL(0xFF, 0xFF, 0xFF));
    snprintf(b, sizeof b, ui_now() == UL_EN ? "%s: %s" : "%s (Language): %s", tr(S_LANG), UL_NAME[ui_now()]);
    button(10, 170, 300, 32, b, BTN, INK);
    text(10, 212, 0.42f, DIM, tr(S_ADV));
}

static void home_input(u32 k, touchPosition *tp, int touched) {
    int std = fontrule_family_of_region(g_region) == FONT_STD, want = g_user.unified;
    if (k & KEY_Y && std) want = !want;
    if (touched && hit(tp, 10, 36, 300, 36)) want = 0;
    if (touched && std && hit(tp, 10, 78, 300, 36)) want = 1;
    if (want != g_user.unified) {
        g_user.unified = want;
        msg(tr(S_CHANGED), tr(want ? S_MUNI : S_MAUTO));
        save_user();
    }
    if (touched && hit(tp, 10, 120, 300, 36)) {
        if (g_nofont) fonts_start();
        else if (can_fix()) {
            int ok = fix_setup();
            plugin_status();
            g_fixed = ok;
            msg("%s", tr(ok ? S_FIXED : S_SD));
        } else make_start();
    }
    if (k & KEY_SELECT || (touched && hit(tp, 10, 170, 300, 32))) g_lsel = lang_row();
}

/* choices: "auto" + built-in ids + other valid ids found as files in the fonts folder (custom combos) */
#define MAX_CHOICE 40
static char g_choices[MAX_CHOICE][FONTID_MAX];
static int NCHOICE;
static const char *choice(int i) { return g_choices[i]; }

static void scan_choices(void) {
    NCHOICE = 0;
    strcpy(g_choices[NCHOICE++], "auto");
    for (int i = 0; i < FONTID_BUILTIN_COUNT; i++) strcpy(g_choices[NCHOICE++], fontid_builtin[i]);
    DIR *d = opendir(FS_FONTS);
    struct dirent *e;
    while (d && (e = readdir(d)) && NCHOICE < MAX_CHOICE) {
        size_t n = strlen(e->d_name);
        if (n < 7 || n - 6 >= FONTID_MAX || strcmp(e->d_name + n - 6, ".bcfnt")) continue;
        char id[FONTID_MAX];
        memcpy(id, e->d_name, n - 6);
        id[n - 6] = 0;
        for (char *p = id; *p; p++) if (*p == '_') *p = '+';
        int dup = !fontid_valid(id);
        for (int i = 0; i < NCHOICE && !dup; i++) dup = !strcmp(g_choices[i], id);
        if (!dup) strcpy(g_choices[NCHOICE++], id);
    }
    if (d) closedir(d);
}

static void swap_font_id(const char *id); /* tab 3 */

static int choice_of(const char *f) {
    for (int i = 1; f && i < NCHOICE; i++)
        if (!strcmp(f, choice(i))) return i;
    return 0;
}

/* ---------------------------------------------------------------- tab 1: per game */
#define ROWS 6
#define ROW_H 28
#define LIST_Y 32

static void games_top(void) {
    textf(8, 4, 0.5f, BLUE, tr(S_GTITLE), g_ntitles, region_name(g_region));
    if (!g_ntitles) { text(8, 40, 0.6f, INK, tr(S_GNONE)); return; }
    title_info *t = &g_titles[g_tsel];
    char loc[32];
    fontrule_decision d = decide(t, loc, sizeof loc);
    const char *set = fontrule_preset_lookup(&g_user, t->tid);
    if (t->has_icon) C2D_DrawImageAt(title_icon(t), 8, 24, 0.5f, NULL, 1.0f, 1.0f);
    text(62, 26, 0.6f, INK, t->name);
    char b1[200], b2[200];
    snprintf(b1, sizeof b1, tr(S_REGION), region_name(fontrule_title_region(g_region, t->lockout, NULL)));
    textf(62, 48, 0.45f, DIM, "%016llX  %s  %s", t->tid,
          t->media == MEDIATYPE_SD ? "SD" : tr(t->media == MEDIATYPE_NAND ? S_CONSOLE : S_CARD), b1);
    int uni = g_user.unified && fontrule_family_of_region(g_region) == FONT_STD; /* as the plugin: std consoles only */
    snprintf(b1, sizeof b1, tr(S_GMODE), tr(uni ? S_MUNI : g_user.unified ? S_NOUNI : S_MAUTO));
    snprintf(b2, sizeof b2, tr(S_HOMES), tr(g_user.home_safe ? S_ON : S_OFF));
    if (uni) text(62, 62, 0.4f, BTN_ON, b1);
    else textf(62, 62, 0.4f, DIM, "%s   %s", b1, b2);
    snprintf(b1, sizeof b1, tr(S_SET), set ? font_name(set) : tr(S_AUTO));
    textf(8, 76, 0.5f, INK, "%s     locale.txt: %s", b1, loc[0] ? loc : tr(S_NONE));
    if (uni) {
        text(8, 96, 0.45f, INK, tr(S_GUNI1));
        if (!file_exists(UNIFIED_FONT)) textf(8, 114, 0.45f, COL(0xC0, 0x30, 0x30), tr(S_NOFILE), &UNIFIED_FONT[5]);
        else text(8, 114, 0.42f, DIM, tr(S_GUNI2));
        text(8, 134, 0.42f, DIM, tr(S_UNI2));
        return;
    }
    char path[96];
    font_path(d.font, path, sizeof path);
    int have = file_exists(path) || !d.swap; /* the plugin reads SD files only (no NAND fallback like tab 3) */
    snprintf(b1, sizeof b1, tr(S_RUN), font_name(d.font));
    textf(8, 96, 0.42f, d.swap ? BTN_ON : INK, "%s  (%s%s%s) → %s", b1, reason_name(d.reason), d.preset ? " · " : "", d.preset ? d.preset : "",
          tr(d.swap ? S_SWAP : S_KEEP));
    char safe[FONTID_MAX];
    const char *hs = home_safe_font(d.font, safe, sizeof safe);
    if (hs) textf(8, 114, 0.42f, DIM, tr(S_HS), font_name(hs));
    else if (!have) textf(8, 114, 0.45f, COL(0xC0, 0x30, 0x30), tr(S_NOFILE), path + 5);
    if (g_frame - g_last_change > 30) load_preview(d.font);
    if (strcmp(g_prev_id, d.font)) text(8, 130, 0.48f, DIM, tr(S_PREV));
    else if (g_prev) draw_sample(g_prev, 130, 0.48f, 15);
}

static void games_bottom(void) {
    for (int i = 0; i < ROWS && g_ttop + i < g_ntitles; i++) {
        int k = g_ttop + i;
        title_info *t = &g_titles[k];
        float y = LIST_Y + i * ROW_H;
        if (k == g_tsel) C2D_DrawRectSolid(0, y, 0.2f, 282, ROW_H, SEL);
        if (t->has_icon) C2D_DrawImageAt(title_icon(t), 2, y + 2, 0.5f, NULL, 0.5f, 0.5f);
        const char *f = fontrule_preset_lookup(&g_user, t->tid);
        text_fit(30, y + 6, 0.45f, 200, INK, t->name);
        text_fit(234, y + 6, 0.45f, 46, f ? BTN_ON : DIM, f ? f : tr(S_AUTO));
    }
    button(286, LIST_Y, 32, 80, "▲", BTN, INK);
    button(286, LIST_Y + 88, 32, 80, "▼", BTN, INK);
    const char *cur = g_ntitles ? fontrule_preset_lookup(&g_user, g_titles[g_tsel].tid) : NULL;
    button(2, 204, 40, 32, "◀", BTN, INK);
    button(46, 204, 104, 32, cur ? font_name(cur) : tr(S_AUTO), COL(0xFF, 0xFF, 0xFF), INK);
    button(154, 204, 40, 32, "▶", BTN, INK);
    button(198, 204, 58, 32, tr(S_BAUTO), BTN, INK);
    button(260, 204, 58, 32, tr(S_BNOW), BTN_ON, COL(0xFF, 0xFF, 0xFF));
}

static void set_choice(int delta) {
    if (!g_ntitles) return;
    title_info *t = &g_titles[g_tsel];
    int c = delta ? (choice_of(fontrule_preset_lookup(&g_user, t->tid)) + delta + NCHOICE) % NCHOICE : 0;
    if (fontrule_preset_set(&g_user, t->tid, choice(c))) { msg("%s", tr(S_FULL)); return; }
    g_last_change = g_frame;
    save_user();
    msg("%s → %s", t->name, c ? font_name(choice(c)) : tr(S_AUTO));
}

static void games_input(u32 k, touchPosition *tp, int touched) {
    int sel = g_tsel;
    if (k & KEY_DDOWN) sel++;
    if (k & KEY_DUP) sel--;
    if (touched) {
        for (int i = 0; i < ROWS; i++)
            if (hit(tp, 0, LIST_Y + i * ROW_H, 282, ROW_H) && g_ttop + i < g_ntitles) sel = g_ttop + i;
        if (hit(tp, 286, LIST_Y, 32, 80)) sel -= ROWS;
        if (hit(tp, 286, LIST_Y + 88, 32, 80)) sel += ROWS;
        if (hit(tp, 2, 204, 40, 32)) set_choice(-1);
        if (hit(tp, 154, 204, 40, 32) || hit(tp, 46, 204, 104, 32)) set_choice(+1);
        if (hit(tp, 198, 204, 58, 32)) set_choice(0);
        if (hit(tp, 260, 204, 58, 32) && g_ntitles) {
            /* manual stand-in for the automatic swap (M3): write the font this game would get, now */
            char loc[32];
            swap_font_id(decide(&g_titles[g_tsel], loc, sizeof loc).font);
        }
    }
    if (k & KEY_DRIGHT || k & KEY_A) set_choice(+1);
    if (k & KEY_DLEFT) set_choice(-1);
    if (k & KEY_X) set_choice(0);
    if (k & (KEY_Y | KEY_SELECT)) { /* global titles.ini flags read by the plugin (unified / home_safe) */
        if (k & KEY_Y) g_user.unified = !g_user.unified;
        if (k & KEY_SELECT) g_user.home_safe = !g_user.home_safe;
        save_user();
        g_last_change = g_frame;
    }
    if (sel >= g_ntitles) sel = g_ntitles - 1;
    if (sel < 0) sel = 0;
    if (sel != g_tsel) g_last_change = g_frame;
    g_tsel = sel;
    if (g_tsel < g_ttop) g_ttop = g_tsel;
    if (g_tsel >= g_ttop + ROWS) g_ttop = g_tsel - ROWS + 1;
}

/* ---------------------------------------------------------------- tab 2: presets */
/* the built-in ones are named in the app's language */
static const char *preset_name(const preset_slot *s) {
    int i = (int)(s - g_ps);
    return s->builtin && i <= S_BP_END - S_BP ? tr(S_BP + i) : s->p.name;
}

static void presets_top(void) {
    text(8, 4, 0.5f, BLUE, tr(S_PTITLE));
    if (!g_nps) return;
    preset_slot *s = &g_ps[g_psel];
    text(8, 26, 0.6f, INK, preset_name(s));
    textf(8, 48, 0.45f, DIM, "%s  %s", tr(s->builtin ? S_BUILTIN : S_USER), s->builtin ? s->id : FS_PRESETS);
    float y = 68;
    int nr = 0;
    for (int r = 0; r < FONTRULE_NREGION; r++)
        if (s->p.region_font[r][0]) {
            char b[120];
            snprintf(b, sizeof b, tr(S_PRULE), region_name(r), s->p.region_font[r]);
            text_fit(8 + (nr % 2) * 194, y + (nr / 2) * 16, 0.45f, 188, INK, b);
            nr++;
        }
    y += ((nr + 1) / 2) * 16 + 4;
    textf(8, y, 0.45f, INK, tr(S_PENTRIES), s->p.n_entries);
    for (int i = 0; i < s->p.n_entries && i < 4; i++) {
        const char *name = "";
        for (int k = 0; k < g_ntitles; k++)
            if (g_titles[k].tid == s->p.entries[i].title_id) name = g_titles[k].name;
        textf(16, y + 16 + i * 15, 0.42f, DIM, "%016llX %s → %s", s->p.entries[i].title_id, name, s->p.entries[i].font);
    }
    char use[FONTRULE_USE_MAX + 160];
    snprintf(use, sizeof use, tr(S_PACTIVE), g_user.use[0] ? g_user.use : tr(S_NONE));
    text(8, 200, 0.45f, INK, use);
}

static void presets_bottom(void) {
    for (int i = 0; i < ROWS && g_ptop + i < g_nps; i++) {
        int k = g_ptop + i;
        preset_slot *s = &g_ps[k];
        float y = LIST_Y + i * ROW_H;
        if (k == g_psel) C2D_DrawRectSolid(0, y, 0.2f, 282, ROW_H, SEL);
        int pos = active_pos(s);
        char lab[32];
        if (pos >= 0) snprintf(lab, sizeof lab, "%d %s", pos + 1, tr(S_ON));
        else snprintf(lab, sizeof lab, "%s", tr(S_OFF));
        button(2, y + 2, 50, ROW_H - 4, lab, pos >= 0 ? BTN_ON : BTN, pos >= 0 ? COL(0xFF, 0xFF, 0xFF) : INK);
        text_fit(58, y + 6, 0.45f, 222, INK, preset_name(s));
    }
    button(286, LIST_Y, 32, 80, "▲", BTN, INK);
    button(286, LIST_Y + 88, 32, 80, "▼", BTN, INK);
    button(2, 204, 76, 32, tr(S_BREG), BTN, INK);
    button(82, 204, 76, 32, tr(S_BAPPLY), BTN, INK);
    button(162, 204, 76, 32, tr(S_BUP), BTN, INK);
    button(242, 204, 76, 32, tr(S_BDEL), BTN, INK);
}

static void toggle_active(preset_slot *s) {
    int pos = active_pos(s);
    if (pos >= 0) {
        memmove(&g_active[pos], &g_active[pos + 1], (size_t)(g_nactive - pos - 1) * sizeof g_active[0]);
        g_nactive--;
    } else if (g_nactive < MAX_PRESETS) g_active[g_nactive++] = &s->p;
    write_use();
    msg("%s: %s", preset_name(s), tr(pos >= 0 ? S_OFF : S_ON));
}

static void register_preset(void) {
    if (!g_user.n_entries) { msg("%s", tr(S_NOREG)); return; }
    if (g_nps >= MAX_PRESETS) { msg("%s", tr(S_PFULL)); return; }
    int n = 1;
    char id[16];
    do snprintf(id, sizeof id, "user%d", n++);
    while (find_slot(id, (int)strlen(id)) && n < 100);
    preset_slot *s = &g_ps[g_nps];
    fontrule_preset_init(&s->p, s->store, PRESET_CAP);
    snprintf(s->id, sizeof s->id, "%s", id);
    snprintf(s->p.name, sizeof s->p.name, tr(S_MYPRESET), id + 4);
    s->builtin = 0;
    memcpy(s->p.region_font, g_user.region_font, sizeof s->p.region_font);
    for (int i = 0; i < g_user.n_entries && i < PRESET_CAP; i++)
        fontrule_preset_set(&s->p, g_user.entries[i].title_id, g_user.entries[i].font);
    char path[96];
    snprintf(path, sizeof path, FS_PRESETS "/%s.ini", id);
    if (save_preset(&s->p, path)) { msg("%s", tr(S_SAVEFAIL)); return; }
    g_nps++;
    g_psel = g_nps - 1;
    msg(tr(S_REGD), s->p.name);
}

static void apply_preset(preset_slot *s) {
    int n = 0;
    for (int i = 0; i < s->p.n_entries; i++)
        if (!fontrule_preset_set(&g_user, s->p.entries[i].title_id, s->p.entries[i].font)) n++;
    for (int r = 0; r < FONTRULE_NREGION; r++)
        if (s->p.region_font[r][0] && !g_user.region_font[r][0]) strcpy(g_user.region_font[r], s->p.region_font[r]), n++;
    save_user();
    msg(tr(S_APPLIED), n);
}

static void delete_preset(int k) {
    preset_slot *s = &g_ps[k];
    if (s->builtin) { msg("%s", tr(S_NODEL)); return; }
    if (active_pos(s) >= 0) toggle_active(s);
    char path[96];
    snprintf(path, sizeof path, FS_PRESETS "/%s.ini", s->id);
    remove(path);
    msg(tr(S_DELD), s->p.name);
    /* slots hold their own storage: reload everything instead of moving them */
    load_settings();
    if (g_psel >= g_nps) g_psel = g_nps - 1;
}

static void rename_preset(preset_slot *s) {
    if (s->builtin) return;
    SwkbdState kb;
    char out[FONTRULE_NAME_MAX];
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, (sizeof out - 1) / 3); /* 3 bytes per Hangul + the NUL */
    swkbdSetInitialText(&kb, s->p.name);
    swkbdSetHintText(&kb, tr(S_PNAME));
    if (swkbdInputText(&kb, out, sizeof out) != SWKBD_BUTTON_CONFIRM || !out[0]) return;
    snprintf(s->p.name, sizeof s->p.name, "%s", out);
    char path[96];
    snprintf(path, sizeof path, FS_PRESETS "/%s.ini", s->id);
    save_preset(&s->p, path);
    msg(tr(S_RENAMED), out);
}

static void presets_input(u32 k, touchPosition *tp, int touched) {
    int sel = g_psel;
    if (k & KEY_DDOWN) sel++;
    if (k & KEY_DUP) sel--;
    if (touched) {
        for (int i = 0; i < ROWS && g_ptop + i < g_nps; i++) {
            if (hit(tp, 0, LIST_Y + i * ROW_H, 54, ROW_H)) sel = g_ptop + i, toggle_active(&g_ps[sel]);
            else if (hit(tp, 54, LIST_Y + i * ROW_H, 228, ROW_H)) sel = g_ptop + i;
        }
        if (hit(tp, 286, LIST_Y, 32, 80)) sel -= ROWS;
        if (hit(tp, 286, LIST_Y + 88, 32, 80)) sel += ROWS;
        if (hit(tp, 2, 204, 76, 32)) register_preset();
        if (hit(tp, 82, 204, 76, 32) && g_nps) apply_preset(&g_ps[g_psel]);
        if (hit(tp, 162, 204, 76, 32) && g_nps) {
            int pos = active_pos(&g_ps[g_psel]);
            if (pos > 0) {
                const fontrule_preset *t = g_active[pos - 1];
                g_active[pos - 1] = g_active[pos], g_active[pos] = t;
                write_use();
                msg(tr(S_RAISED), preset_name(&g_ps[g_psel]));
            } else msg("%s", tr(pos == 0 ? S_ISTOP : S_ONLYON));
        }
        if (hit(tp, 242, 204, 76, 32) && g_nps) { delete_preset(g_psel); return; }
    }
    if (k & KEY_A && g_nps) toggle_active(&g_ps[g_psel]);
    if (k & KEY_Y && g_nps) rename_preset(&g_ps[g_psel]);
    if (sel >= g_nps) sel = g_nps - 1;
    if (sel < 0) sel = 0;
    g_psel = sel;
    if (g_psel < g_ptop) g_ptop = g_psel;
    if (g_psel >= g_ptop + ROWS) g_ptop = g_psel - ROWS + 1;
}

/* ---------------------------------------------------------------- tab 3: manual swap */
#define MAX_SRC 18 /* 6 rows of 3 above the buttons */
typedef struct {
    char label[24];
    int nand; /* 1: stock font from NAND (fam), 0: SD file */
    font_family fam;
    char path[96];
} swap_src;
static swap_src g_src[MAX_SRC];
static int g_nsrc, g_ssel;
static sfont_info g_info;
static C2D_Font g_snap; /* copy of the shared font block after the last swap */

static void swap_scan(void) {
    g_nsrc = 0;
    for (int f = 0; f < FONT_COUNT; f++) {
        swap_src *s = &g_src[g_nsrc++];
        s->nand = 1;
        s->fam = (font_family)f;
        snprintf(s->label, sizeof s->label, "%s", fontid_family_name((font_family)f)); /* shown with S_STOCK */
    }
    DIR *d = opendir(FS_FONTS);
    struct dirent *e;
    while (d && (e = readdir(d)) && g_nsrc < MAX_SRC) {
        size_t n = strlen(e->d_name);
        if (n < 7 || n - 6 >= sizeof g_src[0].label || strcmp(e->d_name + n - 6, ".bcfnt")) continue;
        if (!strncmp(e->d_name, "dual_", 5) || !strncmp(e->d_name, "uni_", 4)) continue; /* the plugin's own (tools/inplace.py) */
        swap_src *s = &g_src[g_nsrc++];
        s->nand = 0;
        memcpy(s->label, e->d_name, n - 6);
        s->label[n - 6] = 0;
        for (char *p = s->label; *p; p++) if (*p == '_') *p = '+';
        snprintf(s->path, sizeof s->path, FS_FONTS "/%s", e->d_name);
    }
    if (d) closedir(d);
    sfont_info_get(&g_info);
}

static void do_swap(swap_src *s) {
    u32 size = 0;
    slog("swap: %s", s->label);
    u32 code;
    u8 *f;
    if (s->nand) fix_load(s->fam, fontrule_family_of_region(g_region), 0, &f, &size, &code);
    else f = sfont_load_file(s->path, &size);
    if (!f) { msg(tr(S_READFAIL), s->label); return; }
    char m[120];
    char id[FONTID_MAX];
    const char *src = s->nand ? fontid_family_name(s->fam) : s->label;
    snprintf(id, sizeof id, "%s", strlen(src) < sizeof id ? src : "?"); /* never a truncated (maybe different) id */
    int rc = sfont_write(f, size, id, m, sizeof m);
    free(f);
    msg("%s: %s", s->label, m);
    slog("swap: %s", m);
    sfont_info_get(&g_info);
    if (g_snap) C2D_FontFree(g_snap);
    g_snap = rc == 0 ? sfont_snapshot() : NULL;
}

static void swap_font_id(const char *id) {
    swap_src s;
    memset(&s, 0, sizeof s);
    snprintf(s.label, sizeof s.label, "%s", id);
    font_path(id, s.path, sizeof s.path);
    if (!file_exists(s.path)) {
        if (strchr(id, '+') || !strcmp(id, "all")) { msg(tr(S_NOFILE), s.path + 5); return; }
        s.nand = 1, s.fam = fontid_base(id);
    }
    do_swap(&s);
}

static void swap_top(void) {
    char b1[120], b2[120];
    text(8, 4, 0.5f, BLUE, tr(S_MTITLE));
    snprintf(b1, sizeof b1, tr(S_MKIND), sfont_type_name(g_info.type));
    snprintf(b2, sizeof b2, tr(S_MSIZE), g_info.size / 1024);
    textf(8, 24, 0.45f, INK, "%s   %s   (%08lX %s)", b1, b2, g_info.addr, g_info.sig);
    snprintf(b1, sizeof b1, tr(S_MGLYPH), g_info.glyphs);
    snprintf(b2, sizeof b2, tr(S_MHAS), g_info.scripts);
    textf(8, 40, 0.45f, INK, "%s   %s", b1, b2);
    text(8, 58, 0.4f, DIM, tr(S_MNOTE));
    if (g_snap) {
        text(8, 76, 0.45f, BLUE, tr(S_MSNAP));
        draw_sample(g_snap, 94, 0.5f, 17);
    } else {
        textf(8, 80, 0.45f, BLUE, tr(S_MPLG), tr(g_plg_there ? S_YES : S_NONE));
        text(8, 98, 0.4f, INK, tr(S_MLOG));
        if (g_plg_last[0]) text_f(g_uf[U_OWN], 8, 114, 0.36f, DIM, g_plg_last); /* three lines of ASCII */
        else text(8, 114, 0.42f, DIM, tr(S_NOLOG));
    }
}

static void swap_bottom(void) {
    for (int i = 0; i < g_nsrc; i++) {
        float x = 2 + (i % 3) * 94, y = LIST_Y + (i / 3) * 28;
        char b[64];
        snprintf(b, sizeof b, g_src[i].nand ? tr(S_STOCK) : "%s", g_src[i].label);
        button(x, y, 90, 24, b, i == g_ssel ? SEL : BTN, INK);
    }
    button(2, 204, 156, 32, tr(S_BSWAP), BTN_ON, COL(0xFF, 0xFF, 0xFF));
    button(162, 204, 156, 32, tr(S_BRESTORE), BTN, INK);
}

static void swap_input(u32 k, touchPosition *tp, int touched) {
    if (touched) {
        for (int i = 0; i < g_nsrc; i++)
            if (hit(tp, 2 + (i % 3) * 94, LIST_Y + (i / 3) * 28, 90, 24)) g_ssel = i;
        if (hit(tp, 2, 204, 156, 32) && g_nsrc) do_swap(&g_src[g_ssel]);
        if (hit(tp, 162, 204, 156, 32)) do_swap(&g_src[fontrule_family_of_region(g_region)]);
    }
    if (k & KEY_DRIGHT) g_ssel = (g_ssel + 1) % g_nsrc;
    if (k & KEY_DLEFT) g_ssel = (g_ssel + g_nsrc - 1) % g_nsrc;
    if (k & KEY_A) do_swap(&g_src[g_ssel]);
}

/* ---------------------------------------------------------------- main */
int main(void) {
    gfxInitDefault();
    cfguInit();
    amInit();
    romfsInit();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    g_bot = bot;
    g_buf = C2D_TextBufNew(8192);

    CFGU_SecureInfoGetRegion(&g_region);
    u8 lang = 1;
    CFGU_GetSystemLanguage(&lang);
    ui_sys = ui_from_system(lang);
    mkdir("sdmc:/3ds", 0777);
    mkdir(FS_DIR, 0777);
    lang_load();
    g_uf[U_OWN] = C2D_FontLoad(FS_FONTS "/kr_std.bcfnt"); /* Korean + Japanese names */
    if (!g_uf[U_OWN]) g_uf[U_OWN] = sfont_snapshot();
    static const font_family fam[U_N] = {FONT_STD, FONT_CN, FONT_TW, FONT_KR, FONT_STD};
    static const u16 probe[U_N] = {0, 0, 0, 0xAC00, 0x3042};
    for (int f = U_CN; f < U_N; f++) {
        if (probe[f] && has_glyph(U_OWN, probe[f])) continue;
        /* the console's own one would be the live shared font (NULL): a copy instead */
        g_uf[f] = fam[f] == fontrule_family_of_region(g_region) ? sfont_snapshot() : C2D_FontLoadSystem(family_region(fam[f]));
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); /* reading the games takes some seconds: not behind a black screen */
    C2D_TargetClear(top, COL(0xFF, 0xFF, 0xFF));
    C2D_SceneBegin(top);
    text_mid(200, 96, 0.65f, 380, BLUE, "FontSwap");
    text_mid(200, 124, 0.5f, 380, INK, tr(S_LOADING));
    C2D_TargetClear(bot, COL(0xF6, 0xF6, 0xF2));
    C2D_SceneBegin(bot);
    C3D_FrameEnd(0);
    load_settings();
    g_ntitles = titles_scan(g_titles, MAX_TITLES, lang);
    write_lockout(g_titles, g_ntitles);
    scan_need();
    plugin_status();
    fonts_scan();
    swap_scan();
    scan_choices();
    if (!g_msg[0]) msg("%s", tr(S_HELP));
    fonts_start(); /* nothing to press: missing or damaged font files are made right away */

    int tab = 0;
    while (aptMainLoop()) {
        hidScanInput();
        g_frame++;
        u32 k = hidKeysDown();
        touchPosition tp;
        hidTouchRead(&tp);
        int touched = (k & KEY_TOUCH) != 0;
        if (g_mk >= 0) {
            if (g_shown || g_job != J_FONT) make_step();
            g_shown = 1, k = 0, touched = 0;
        } else if (g_choose) choose_input(k, &tp, touched), k &= g_neterr == FF_LOST ? 0 : KEY_START, touched = 0;
        else if (g_ask) ask_input(k, &tp, touched), k &= KEY_START, touched = 0;
        else if (g_note && k) g_note = 0, k = 0, touched = 0;
        else if (g_lsel >= 0) lang_input(k, &tp, touched), k = 0, touched = 0;
        if (k & KEY_START) break;
        if (k & KEY_R) tab = (tab + 1) % 4;
        if (k & KEY_L) tab = (tab + 3) % 4;
        if (touched && tp.py < 28) {
            tab = tp.px / 80 < 4 ? tp.px / 80 : 3;
            touched = 0;
        }
        if (tab == 0) home_input(k, &tp, touched);
        else if (tab == 1) games_input(k, &tp, touched);
        else if (tab == 2) presets_input(k, &tp, touched);
        else swap_input(k, &tp, touched);

        C2D_TextBufClear(g_buf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, COL(0xFF, 0xFF, 0xFF));
        C2D_SceneBegin(top);
        g_scr = 400;
        if (tab == 0) home_top();
        else if (tab == 1) games_top();
        else if (tab == 2) presets_top();
        else swap_top();
        C2D_DrawRectSolid(0, 222, 0.2f, 400, 18, COL(0xEE, 0xEE, 0xEE));
        text(6, 224, 0.42f, INK, g_msg);

        C2D_TargetClear(bot, COL(0xF6, 0xF6, 0xF2));
        C2D_SceneBegin(bot);
        g_scr = 320;
        for (int i = 0; i < 4; i++) button(i * 80, 0, 79, 28, tr(S_TBASIC + i), i == tab ? BLUE : BTN, i == tab ? COL(0xFF, 0xFF, 0xFF) : INK);
        if (tab == 0) home_bottom();
        else if (tab == 1) games_bottom();
        else if (tab == 2) presets_bottom();
        else swap_bottom();
        if (g_lsel >= 0) lang_draw();
        draw_note();
        C3D_FrameEnd(0);
    }
    if (g_prev) C2D_FontFree(g_prev);
    if (g_snap) C2D_FontFree(g_snap);
    for (int f = 0; f < U_N; f++) if (g_uf[f]) C2D_FontFree(g_uf[f]);
    titles_free(g_titles, g_ntitles);
    C2D_TextBufDelete(g_buf);
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    amExit();
    cfguExit();
    gfxExit();
    return 0;
}
