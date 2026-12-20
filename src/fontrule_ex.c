/* M2': font IDs, presets and titles.ini on top of fontrule_decide (C99, no allocation, no libc I/O). */
#include <string.h>
#include "fontrule.h"

const char *const fontid_builtin[FONTID_BUILTIN_COUNT] = {
    "std", "kr", "cn", "tw", "kr+std", "std+kr", "kr+cn", "kr+tw", "all", "kr+ext", "std+ext", "cn+ext", "tw+ext"};

const fontrule_builtin_preset fontrule_builtin_presets[FONTRULE_BUILTIN_PRESET_COUNT] = {
    {"kpatch-jp", "한글 패치 일본 게임 (일본판 → kr+std)", "region.JPN=kr+std\n"},
    {"kpatch-cn", "한글 패치 중국어판 게임 (중국판 → kr+cn, 대만판 → kr+tw)", "region.CHN=kr+cn\nregion.TWN=kr+tw\n"},
    {"ext", "다른 문자 보충 (각 지역 글꼴 + 라틴·유럽·키릴)",
     "region.KOR=kr+ext\nregion.CHN=cn+ext\nregion.TWN=tw+ext\nregion.JPN=std+ext\nregion.USA=std+ext\n"
     "region.EUR=std+ext\nregion.AUS=std+ext\n"},
    {"safe-all", "안전판 (모든 게임 → all)",
     "region.JPN=all\nregion.USA=all\nregion.EUR=all\nregion.AUS=all\nregion.CHN=all\nregion.KOR=all\n"
     "region.TWN=all\nregion.FREE=all\n"},
};

static const char *const region_keys[FONTRULE_NREGION] = {"JPN", "USA", "EUR", "AUS", "CHN", "KOR", "TWN", "FREE"};

const char *fontrule_region_key(int r) { return r >= 0 && r < FONTRULE_NREGION ? region_keys[r] : ""; }

const char *fontid_family_name(font_family f) {
    static const char *const n[FONT_COUNT] = {"std", "cn", "kr", "tw"};
    return f < FONT_COUNT ? n[f] : "";
}

/* index of part [s, s+n) in parts[], or -1 */
static int part_index(const char *s, int n) {
    static const char *const parts[] = {"std", "cn", "kr", "tw", "all", "ext"};
    for (int i = 0; i < 6; i++)
        if ((int)strlen(parts[i]) == n && !memcmp(parts[i], s, (size_t)n)) return i;
    return -1;
}

int fontid_valid(const char *id) {
    if (!id || !*id || strlen(id) >= FONTID_MAX) return 0;
    unsigned seen = 0;
    int nparts = 0;
    for (const char *p = id;;) {
        const char *e = strchr(p, '+');
        int n = e ? (int)(e - p) : (int)strlen(p);
        int k = part_index(p, n);
        if (k < 0 || (seen & (1u << k))) return 0;
        if (k == 5 && (e || nparts == 0)) return 0;          /* ext: only last, never alone */
        if (k == 4 && (seen & 0x0Fu)) return 0;              /* all already contains the four */
        if (k < 4 && (seen & (1u << 4))) return 0;
        seen |= 1u << k;
        nparts++;
        if (!e) break;
        p = e + 1;
    }
    return 1;
}

font_family fontid_base(const char *id) {
    if (!id) return FONT_STD;
    if (!strncmp(id, "cn", 2)) return FONT_CN;
    if (!strncmp(id, "tw", 2)) return FONT_TW;
    if (!strncmp(id, "kr", 2) || !strncmp(id, "all", 3)) return FONT_KR;
    return FONT_STD;
}

int fontid_covers(const char *id, font_family f) {
    if (!fontid_valid(id) || f >= FONT_COUNT) return 0;
    const char *want = fontid_family_name(f);
    for (const char *p = id;;) {
        const char *e = strchr(p, '+');
        int n = e ? (int)(e - p) : (int)strlen(p);
        if ((n == 3 && !strncmp(p, "all", 3)) || (n == (int)strlen(want) && !strncmp(p, want, (size_t)n))) return 1;
        if (!e) return 0;
        p = e + 1;
    }
}

int fontid_home_safe(const char *id, font_family console, char *out, int cap) {
    if (!fontid_valid(id) || console >= FONT_COUNT || (int)strlen(id) >= cap) return -1;
    strcpy(out, id);
    if (fontid_covers(id, console)) return 0;
    char t[FONTID_MAX * 2];
    int n = (int)strlen(id), ext = n > 4 && !strcmp(id + n - 4, "+ext");
    memcpy(t, id, (size_t)(n - (ext ? 4 : 0)));
    t[n - (ext ? 4 : 0)] = 0;
    strcat(t, "+");
    strcat(t, fontid_family_name(console));
    if (ext) strcat(t, "+ext");
    if (!fontid_valid(t) || (int)strlen(t) >= cap) return 0; /* too long: keep id */
    strcpy(out, t);
    return 1;
}

int fontid_home_safe_alt(const char *id, font_family console, char *out, int cap) {
    if (!fontid_valid(id) || console >= FONT_COUNT || (int)strlen(id) >= cap) return -1;
    strcpy(out, id);
    if (fontid_covers(id, console)) return 0;
    char t[FONTID_MAX * 2];
    int n = (int)strlen(id), ext = n > 4 && !strcmp(id + n - 4, "+ext");
    strcpy(t, fontid_family_name(console));
    strcat(t, "+");
    strncat(t, id, (size_t)(n - (ext ? 4 : 0)));
    if (!fontid_valid(t) || (int)strlen(t) >= cap) return 0;
    strcpy(out, t);
    return 1;
}

int fontid_filename(const char *id, char *out, int cap) {
    if (!fontid_valid(id)) return -1;
    int n = (int)strlen(id);
    if (n + 7 > cap) return -1;
    for (int i = 0; i < n; i++) out[i] = id[i] == '+' ? '_' : id[i];
    memcpy(out + n, ".bcfnt", 7);
    return 0;
}

void fontrule_preset_init(fontrule_preset *p, fontrule_entry *storage, int cap) {
    memset(p, 0, sizeof *p);
    p->home_safe = 1;
    p->home_swap = 1;
    p->entries = storage;
    p->cap_entries = storage ? cap : 0;
}

const char *fontrule_preset_lookup(const fontrule_preset *p, uint64_t tid) {
    for (int i = 0; p && i < p->n_entries; i++)
        if (p->entries[i].title_id == tid) return p->entries[i].font;
    return NULL;
}

static int is_auto(const char *f) { return !f || !*f || !strcmp(f, "auto"); }

int fontrule_preset_set(fontrule_preset *p, uint64_t tid, const char *font) {
    int i = 0;
    while (i < p->n_entries && p->entries[i].title_id != tid) i++;
    if (is_auto(font)) {
        if (i < p->n_entries) {
            memmove(&p->entries[i], &p->entries[i + 1], (size_t)(p->n_entries - i - 1) * sizeof p->entries[0]);
            p->n_entries--;
        }
        return 0;
    }
    if (!fontid_valid(font)) return -1;
    if (i == p->n_entries) {
        if (p->n_entries >= p->cap_entries) return -1;
        p->n_entries++;
    }
    p->entries[i].title_id = tid;
    strcpy(p->entries[i].font, font);
    return 0;
}

static void copy_trim(char *dst, int cap, const char *s, int n) {
    while (n > 0 && (*s == ' ' || *s == '\t')) s++, n--;
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) n--;
    if (n >= cap) {
        n = cap - 1;
        while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--; /* do not cut a UTF-8 sequence */
    }
    memcpy(dst, s, (size_t)n);
    dst[n] = 0;
}

static int parse_tid(const char *s, uint64_t *out) {
    if (s[0] == '0' && (s[1] | 0x20) == 'x') s += 2;
    uint64_t v = 0;
    int n = 0;
    for (; *s; s++, n++) {
        int c = *s, d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if ((c | 0x20) >= 'a' && (c | 0x20) <= 'f') d = (c | 0x20) - 'a' + 10;
        else return -1;
        v = v << 4 | (uint64_t)d;
    }
    if (n != 16) return -1;
    *out = v;
    return 0;
}

static int lower_id(char *s) {
    for (; *s; s++) if (*s >= 'A' && *s <= 'Z') *s += 32;
    return 0;
}

int fontrule_ini_parse(fontrule_preset *p, const char *text, int len) {
    int bad = 0;
    const char *end = text + len;
    if (len >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF)
        text += 3; /* UTF-8 BOM */
    while (text < end) {
        const char *nl = memchr(text, '\n', (size_t)(end - text));
        const char *le = nl ? nl : end;
        char key[40], val[FONTRULE_USE_MAX];
        const char *eq = memchr(text, '=', (size_t)(le - text));
        copy_trim(key, sizeof key, text, (int)((eq ? eq : le) - text));
        if (key[0] && key[0] != ';' && key[0] != '#' && key[0] != '[') {
            if (!eq) bad++;
            else {
                copy_trim(val, sizeof val, eq + 1, (int)(le - eq - 1));
                uint64_t tid;
                if (!strcmp(key, "name")) copy_trim(p->name, sizeof p->name, val, (int)strlen(val));
                else if (!strcmp(key, "use")) strcpy(p->use, val);
                else if (!strcmp(key, "home_safe")) p->home_safe = strcmp(val, "0") != 0;
                else if (!strcmp(key, "home_swap")) p->home_swap = strcmp(val, "0") != 0;
                else if (!strcmp(key, "unified")) p->unified = strcmp(val, "0") != 0;
                else if (!strncmp(key, "region.", 7)) {
                    int r = -1;
                    for (int i = 0; i < FONTRULE_NREGION && strlen(key + 7) < 8; i++) { /* k[8]: long keys are bad, not overflow */
                        char k[8];
                        strcpy(k, key + 7);
                        lower_id(k);
                        char want[8];
                        strcpy(want, region_keys[i]);
                        lower_id(want);
                        if (!strcmp(k, want)) r = i;
                    }
                    lower_id(val);
                    if (r < 0 || (!is_auto(val) && !fontid_valid(val))) bad++;
                    else strcpy(p->region_font[r], is_auto(val) ? "" : val);
                } else if (!parse_tid(key, &tid)) {
                    lower_id(val);
                    if (fontrule_preset_set(p, tid, val)) bad++;
                } else bad++;
            }
        }
        if (!nl) break; /* last line without '\n': stop here (le + 1 would point past the buffer) */
        text = nl + 1;
    }
    return bad;
}

int fontrule_ini_write(const fontrule_preset *p, char *out, int cap) {
    static const char hex[] = "0123456789ABCDEF";
    int n = 0;
#define PUT(s) do { int l_ = (int)strlen(s); if (n + l_ >= cap) return -1; memcpy(out + n, s, (size_t)l_); n += l_; } while (0)
    PUT("; fontswap settings (font ids: see docs/fontswap_app.md)\n");
    if (p->name[0]) { PUT("name="); PUT(p->name); PUT("\n"); }
    if (p->use[0]) { PUT("use="); PUT(p->use); PUT("\n"); }
    if (!p->home_safe) PUT("home_safe=0\n");
    if (!p->home_swap) PUT("home_swap=0\n");
    if (p->unified) PUT("unified=1\n");
    for (int r = 0; r < FONTRULE_NREGION; r++)
        if (p->region_font[r][0]) { PUT("region."); PUT(region_keys[r]); PUT("="); PUT(p->region_font[r]); PUT("\n"); }
    for (int i = 0; i < p->n_entries; i++) {
        char t[18];
        for (int k = 0; k < 16; k++) t[k] = hex[(p->entries[i].title_id >> (60 - 4 * k)) & 15];
        t[16] = '=';
        t[17] = 0;
        PUT(t); PUT(p->entries[i].font); PUT("\n");
    }
#undef PUT
    out[n] = 0;
    return n;
}

int fontrule_title_region(int sys, uint32_t lockout, const char *locale_txt) {
    int lr = fontrule_parse_locale(locale_txt);
    if (lr >= 0) return lr;
    if (lockout == 0) return -1;
    if ((lockout & SMDH_REGION_FREE) == SMDH_REGION_FREE) return FONTRULE_REGION_FREE;
    if (sys >= 0 && sys < 7 && (lockout & (1u << sys))) return sys;
    static const int order[] = {0, 1, 2, 3, 5, 4, 6};
    for (int i = 0; i < 7; i++)
        if (lockout & (1u << order[i])) return order[i];
    return -1;
}

fontrule_decision fontrule_decide_ex(const fontrule_input *in) {
    fontrule_decision d;
    memset(&d, 0, sizeof d);
    d.title_region = fontrule_title_region(in->system_region, in->smdh_lockout, in->locale_txt);
    const char *f = NULL;

    if ((f = fontrule_preset_lookup(in->user, in->title_id))) d.reason = "title";
    for (int i = 0; !f && i < in->n_presets; i++)
        if ((f = fontrule_preset_lookup(in->presets[i], in->title_id))) d.reason = "preset-title", d.preset = in->presets[i]->name;
    if (!f && d.title_region >= 0) {
        if (in->user && in->user->region_font[d.title_region][0]) f = in->user->region_font[d.title_region], d.reason = "region-rule";
        for (int i = 0; !f && i < in->n_presets; i++)
            if (in->presets[i]->region_font[d.title_region][0])
                f = in->presets[i]->region_font[d.title_region], d.reason = "preset-region", d.preset = in->presets[i]->name;
    }
    if (f) strcpy(d.font, f);
    else {
        fontrule_result r = fontrule_decide(in->system_region, in->title_id, in->smdh_lockout, in->locale_txt, NULL, 0);
        strcpy(d.font, fontid_family_name(r.family));
        d.reason = r.reason;
    }
    d.swap = strcmp(d.font, fontid_family_name(fontrule_family_of_region(in->system_region))) != 0;
    return d;
}
