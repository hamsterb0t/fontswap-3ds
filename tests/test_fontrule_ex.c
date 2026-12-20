#include <stdio.h>
#include <string.h>
#include "fontrule.h"

static int fails, total;
#define CHECK(cond, msg) do { total++; if (!(cond)) { fails++; printf("FAIL %s\n", msg); } } while (0)

enum { JPN = 0, USA, EUR, AUS, CHN, KOR, TWN };
#define BIT(r) (1u << (r))
#define TID_A 0x0004000000111100ULL
#define TID_B 0x0004000000222200ULL

static fontrule_preset load_builtin(int i, fontrule_entry *st, int cap) {
    fontrule_preset p;
    fontrule_preset_init(&p, st, cap);
    strcpy(p.name, fontrule_builtin_presets[i].name);
    fontrule_ini_parse(&p, fontrule_builtin_presets[i].rules, (int)strlen(fontrule_builtin_presets[i].rules));
    return p;
}

int main(void) {
    /* font ids */
    for (int i = 0; i < FONTID_BUILTIN_COUNT; i++) CHECK(fontid_valid(fontid_builtin[i]), fontid_builtin[i]);
    CHECK(fontid_valid("cn+kr+tw"), "custom combo valid");
    CHECK(!fontid_valid("ext"), "ext alone invalid");
    CHECK(!fontid_valid("kr+ext+std"), "ext not last invalid");
    CHECK(!fontid_valid("kr+kr"), "duplicate invalid");
    CHECK(!fontid_valid("all+kr"), "all + kr invalid");
    CHECK(!fontid_valid("KR"), "uppercase invalid (parser lowercases)");
    CHECK(!fontid_valid("jp"), "unknown part invalid");
    CHECK(fontid_base("all") == FONT_KR && fontid_base("std+kr") == FONT_STD && fontid_base("tw+ext") == FONT_TW, "base");
    /* HOME-safe font: keep the console's script after the title exits */
    CHECK(fontid_covers("kr+std", FONT_KR) && fontid_covers("all", FONT_TW) && !fontid_covers("std+ext", FONT_KR) &&
          !fontid_covers("kr", FONT_STD) && !fontid_covers("bad", FONT_KR), "covers");
    {
        char o[FONTID_MAX];
        CHECK(fontid_home_safe("std", FONT_KR, o, sizeof o) == 1 && !strcmp(o, "std+kr"), "home_safe std->std+kr");
        CHECK(fontid_home_safe("std+ext", FONT_KR, o, sizeof o) == 1 && !strcmp(o, "std+kr+ext"), "home_safe ext stays last");
        CHECK(fontid_home_safe("kr+std", FONT_KR, o, sizeof o) == 0 && !strcmp(o, "kr+std"), "home_safe covered unchanged");
        CHECK(fontid_home_safe("all", FONT_STD, o, sizeof o) == 0 && !strcmp(o, "all"), "home_safe all unchanged");
        CHECK(fontid_home_safe("tw", FONT_KR, o, sizeof o) == 1 && !strcmp(o, "tw+kr"), "home_safe tw->tw+kr");
        CHECK(fontid_home_safe("x", FONT_KR, o, sizeof o) == -1, "home_safe bad id");
        CHECK(fontid_home_safe_alt("cn", FONT_KR, o, sizeof o) == 1 && !strcmp(o, "kr+cn"), "alt cn->kr+cn");
        CHECK(fontid_home_safe_alt("tw+ext", FONT_KR, o, sizeof o) == 1 && !strcmp(o, "kr+tw"), "alt tw+ext->kr+tw");
        CHECK(fontid_home_safe_alt("kr+cn", FONT_KR, o, sizeof o) == 0 && !strcmp(o, "kr+cn"), "alt covered unchanged");
        CHECK(fontid_home_safe_alt("kr", FONT_STD, o, sizeof o) == 1 && !strcmp(o, "std+kr"), "alt kr on JPN console->std+kr");
        fontrule_entry st[4];
        fontrule_preset ps;
        char w[256];
        fontrule_preset_init(&ps, st, 4);
        CHECK(ps.home_safe == 1, "home_safe default on");
        fontrule_ini_parse(&ps, "home_safe=0\n", 12);
        CHECK(ps.home_safe == 0 && fontrule_ini_write(&ps, w, sizeof w) > 0 && strstr(w, "home_safe=0\n"), "home_safe=0 round trip");
        fontrule_ini_parse(&ps, "home_safe=1\n", 12);
        CHECK(ps.home_safe == 1 && fontrule_ini_write(&ps, w, sizeof w) > 0 && !strstr(w, "home_safe"), "home_safe=1 not written");
        CHECK(ps.home_swap == 1, "home_swap default on");
        CHECK(ps.unified == 0 && fontrule_ini_write(&ps, w, sizeof w) > 0 && !strstr(w, "unified"), "unified default off");
        fontrule_ini_parse(&ps, "unified=1\n", 10);
        CHECK(ps.unified == 1 && fontrule_ini_write(&ps, w, sizeof w) > 0 && strstr(w, "unified=1\n"), "unified=1 round trip");
        fontrule_ini_parse(&ps, "unified=0\n", 10);
        CHECK(ps.unified == 0, "unified=0");
        fontrule_ini_parse(&ps, "home_swap=0\n", 12);
        CHECK(ps.home_swap == 0 && ps.home_safe == 1 && fontrule_ini_write(&ps, w, sizeof w) > 0 && strstr(w, "home_swap=0\n") &&
                  !strstr(w, "home_safe"), "home_swap=0 round trip");
        fontrule_ini_parse(&ps, "home_swap=1\n", 12);
        CHECK(ps.home_swap == 1 && fontrule_ini_write(&ps, w, sizeof w) > 0 && !strstr(w, "home_swap"), "home_swap=1 not written");
    }
    char fn[32];
    CHECK(!fontid_filename("kr+std", fn, sizeof fn) && !strcmp(fn, "kr_std.bcfnt"), "filename");
    CHECK(fontid_filename("bad", fn, sizeof fn) == -1, "filename bad id");

    /* ini parse / write round trip */
    fontrule_entry st[8];
    fontrule_preset u;
    fontrule_preset_init(&u, st, 8);
    const char *ini = "\xEF\xBB\xBF; comment\n[fontswap]\nuse=kpatch-jp,mine\r\n0004000000111100 = KR+STD\n"
                      "0x0004000000222200=all\nregion.eur=std+ext\nregion.FREE=auto\nbogus\n00040000=kr\n0004000000333300=zz\n";
    int bad = fontrule_ini_parse(&u, ini, (int)strlen(ini));
    CHECK(bad == 3, "3 bad lines (bogus, short tid, bad font)");
    CHECK(u.n_entries == 2 && !strcmp(fontrule_preset_lookup(&u, TID_A), "kr+std"), "tid entry lowercased");
    CHECK(!strcmp(u.use, "kpatch-jp,mine"), "use=");
    CHECK(!strcmp(u.region_font[EUR], "std+ext") && !u.region_font[FONTRULE_REGION_FREE][0], "region rules");
    char out[512];
    int n = fontrule_ini_write(&u, out, sizeof out);
    fontrule_entry st2[8];
    fontrule_preset u2;
    fontrule_preset_init(&u2, st2, 8);
    CHECK(n > 0 && fontrule_ini_parse(&u2, out, n) == 0, "written ini parses cleanly");
    CHECK(u2.n_entries == 2 && !strcmp(fontrule_preset_lookup(&u2, TID_B), "all") && !strcmp(u2.region_font[EUR], "std+ext"),
          "round trip");
    CHECK(fontrule_ini_write(&u, out, 20) == -1, "write overflow detected");
    CHECK(!fontrule_preset_set(&u, TID_A, "auto") && u.n_entries == 1 && !fontrule_preset_lookup(&u, TID_A), "auto removes");
    CHECK(fontrule_preset_set(&u, TID_A, "nope") == -1, "set bad id");
    fontrule_entry one[1];
    fontrule_preset small;
    fontrule_preset_init(&small, one, 1);
    CHECK(!fontrule_preset_set(&small, TID_A, "kr") && fontrule_preset_set(&small, TID_B, "kr") == -1, "full storage");
    CHECK(!fontrule_preset_set(&small, TID_A, "tw") && !strcmp(small.entries[0].font, "tw"), "replace in full storage");

    /* title region */
    CHECK(fontrule_title_region(KOR, BIT(JPN), NULL) == JPN, "region JPN");
    CHECK(fontrule_title_region(KOR, BIT(USA) | BIT(EUR), NULL) == USA, "region USA/EUR -> USA");
    CHECK(fontrule_title_region(EUR, BIT(USA) | BIT(EUR), NULL) == EUR, "console region preferred");
    CHECK(fontrule_title_region(KOR, SMDH_REGION_FREE, NULL) == FONTRULE_REGION_FREE, "region free");
    CHECK(fontrule_title_region(KOR, 0, NULL) == -1, "unknown");
    CHECK(fontrule_title_region(KOR, BIT(JPN), "TWN TW") == TWN, "locale wins");

    /* decisions */
    fontrule_entry pst[4][4];
    fontrule_preset kjp = load_builtin(0, pst[0], 4), kcn = load_builtin(1, pst[1], 4), safe = load_builtin(3, pst[3], 4);
    const fontrule_preset *act[] = {&kjp, &kcn};
    fontrule_input in = {KOR, TID_B, BIT(JPN), NULL, NULL, act, 2};
    fontrule_decision d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr+std") && d.swap && !strcmp(d.reason, "preset-region") && d.preset == kjp.name, "JPN game + kpatch-jp");
    in.smdh_lockout = BIT(TWN);
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr+tw") && !strcmp(d.reason, "preset-region"), "TWN game + kpatch-cn");
    in.smdh_lockout = BIT(USA);
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "std") && !strcmp(d.reason, "smdh"), "USA game: no preset rule -> smdh");
    in.smdh_lockout = BIT(KOR);
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr") && !d.swap, "KOR game: system font");
    in.smdh_lockout = BIT(JPN);
    in.locale_txt = "KOR KO";
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr") && !d.swap && !strcmp(d.reason, "locale.txt"), "locale KOR beats JPN preset rule");
    in.locale_txt = NULL;
    in.user = &u2; /* TID_B=all, region EUR=std+ext */
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "all") && !strcmp(d.reason, "title") && !d.preset, "user per-title wins");
    in.title_id = TID_A; /* not in u2 any more? u2 still has TID_A=kr+std */
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr+std") && !strcmp(d.reason, "title"), "user per-title A");
    in.title_id = 0x0004000000999900ULL;
    in.smdh_lockout = BIT(EUR);
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "std+ext") && !strcmp(d.reason, "region-rule"), "user region rule");
    fontrule_entry ps[2];
    fontrule_preset mine;
    fontrule_preset_init(&mine, ps, 2);
    strcpy(mine.name, "mine");
    fontrule_preset_set(&mine, 0x0004000000999900ULL, "cn+ext");
    const fontrule_preset *act2[] = {&mine, &safe};
    in.presets = act2;
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "cn+ext") && !strcmp(d.reason, "preset-title") && d.preset == mine.name, "preset per-title beats user region rule");
    in.user = NULL;
    in.title_id = 1;
    in.smdh_lockout = SMDH_REGION_FREE;
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "all") && d.swap, "safe-all: region free -> all");
    in.presets = NULL;
    in.n_presets = 0;
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr") && !d.swap && !strcmp(d.reason, "region-free"), "no presets: region free keeps system");
    in.system_region = USA;
    in.smdh_lockout = BIT(KOR);
    d = fontrule_decide_ex(&in);
    CHECK(!strcmp(d.font, "kr") && d.swap, "KOR game on USA console -> kr");

    /* edge cases in hand-edited ini files (plugin runs inside the game: must never overflow) */
    {
        fontrule_entry es[2];
        fontrule_preset q;
        fontrule_preset_init(&q, es, 2);
        static const char ini[] =
            "\xEF\xBB\xBFregion.ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789=kr\r\n" /* long region key */
            "region.jpn = KR+STD \r\n"                                      /* case, spaces, CRLF */
            "region.KOR=kr+std+cn+tw+ext+all\n"                              /* long, invalid id */
            "0004000000111100=kr+kr\n"                                        /* invalid id */
            "0x0004000000222200=auto\n"                                       /* auto = no entry */
            "000400000033330=kr\n"                                            /* 15 digits */
            "0004000000444400=tw\n0004000000555500=cn\n0004000000666600=std\n" /* 3rd entry: storage full */
            "home_swap=0\n; comment\n# comment\n[section]\nnoequals\n"
            "name=0123456789012345678901234567890123456789012345678901234567890123456789"
            "0123456789012345678901234567890123456789\n";
        int bad = fontrule_ini_parse(&q, ini, (int)sizeof ini - 1);
        CHECK(bad == 6, "edge ini: 6 bad lines (long key, invalid ids x2, 15 digits, full, noequals)");
        CHECK(!strcmp(q.region_font[JPN], "kr+std"), "edge ini: region.jpn lowercased key, trimmed, lowercased value");
        CHECK(q.region_font[KOR][0] == 0, "edge ini: invalid region font ignored");
        CHECK(q.n_entries == 2 && !fontrule_preset_lookup(&q, 0x0004000000222200ULL), "edge ini: auto adds no entry, cap respected");
        CHECK(!q.home_swap && q.home_safe, "edge ini: home_swap=0, home_safe default on");
        CHECK(strlen(q.name) < FONTRULE_NAME_MAX, "edge ini: long name truncated");
        char out[512];
        CHECK(fontrule_ini_write(&q, out, sizeof out) > 0 && strstr(out, "home_swap=0\n"), "edge ini: write back keeps home_swap");
        CHECK(fontrule_ini_write(&q, out, 8) == -1, "edge ini: small buffer -> -1");
    }

    {   /* last line without a newline, and a buffer that is not NUL-terminated after len */
        fontrule_entry st[4];
        fontrule_preset q;
        fontrule_preset_init(&q, st, 4);
        char buf[64];
        memset(buf, 'x', sizeof buf);
        static const char t[] = "region.JPN=kr+std\n0004000000055D00=std";
        memcpy(buf, t, sizeof t - 1); /* followed by 'x' bytes, not a NUL */
        int bad = fontrule_ini_parse(&q, buf, (int)sizeof t - 1);
        CHECK(bad == 0 && !strcmp(fontrule_preset_lookup(&q, 0x0004000000055D00ULL), "std"), "ini: last line without newline");
        CHECK(fontrule_ini_parse(&q, "", 0) == 0, "ini: empty text");
        CHECK(fontrule_ini_parse(&q, "\xEF\xBB\xBF", 3) == 0, "ini: BOM only");
    }

    printf("%d/%d passed\n", total - fails, total);
    return fails != 0;
}
