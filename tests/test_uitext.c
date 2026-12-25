/* app/source/uitext.c: every language has every line, in the enum's order (row lengths) and with the same % formats as Korean. */
#include <stdio.h>
#include <string.h>
#include "../app/source/uitext.h"
static int fails, total;
#define CHECK(c, ...) do { total++; if (!(c)) { fails++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
/* "%s", "%08lX" ... of a text, one after the other */
static const char *formats(const char *s, char *out) {
    char *o = out;
    while ((s = strchr(s, '%'))) {
        size_t n = 1 + strcspn(s + 1, "sduXx%") + 1;
        memcpy(o, s, n), o += n, s += n;
    }
    *o = 0;
    return out;
}
int main(void) {
    /* the comments of uitext.h: what main.c passes */
    static const struct { int id; const char *f; } W[] = {
        {S_AUTOLANG, "%s"}, {S_MODE, "%s"}, {S_NEED, "%d"}, {S_MORE, "%d"}, {S_CHANGED, "%s"}, {S_MADE2, "%d"}, {S_FAILN, "%d"},
        {S_GTITLE, "%d%s"}, {S_REGION, "%s"}, {S_GMODE, "%s"}, {S_HOMES, "%s"}, {S_SET, "%s"}, {S_RUN, "%s"}, {S_HS, "%s"},
        {S_NOFILE, "%s"}, {S_PRULE, "%s%s"}, {S_PENTRIES, "%d"}, {S_PACTIVE, "%s"}, {S_MYPRESET, "%s"}, {S_REGD, "%s"},
        {S_APPLIED, "%d"}, {S_DELD, "%s"}, {S_RENAMED, "%s"}, {S_RAISED, "%s"}, {S_STOCK, "%s"}, {S_READFAIL, "%s"},
        {S_MKIND, "%s"}, {S_MSIZE, "%lu"}, {S_MGLYPH, "%lu"}, {S_MHAS, "%s"}, {S_MPLG, "%s"}, {S_EFAIL, "%s%08lX"},
        {S_EDIFF, "%s"}, {S_DONE, "%lu"}, {S_BADINI, "%d"}, {S_FE_SPACE, "%lu%lu"}, {S_ENET, "%08lX"}, {S_EINST, "%08lX"}};
    char a[64];
    for (int l = 0; l < UL_N; l++) {
        CHECK(UL_ID[l] && UL_NAME[l] && ui_from_id(UL_ID[l]) == l && ui_from_system(l) == l, "language %d", l);
        for (int i = 0; i < S_N; i++) {
            const char *t = UI_TEXT[l][i], *f = "";
            for (unsigned k = 0; k < sizeof W / sizeof W[0]; k++) if (W[k].id == i) f = W[k].f;
            CHECK(t && *t, "%s: line %d missing", UL_ID[l], i);
            if (!t) continue;
            CHECK(!strcmp(formats(t, a), f), "%s: line %d: formats %s, want %s", UL_ID[l], i, a, f);
            CHECK(strlen(t) < 150, "%s: line %d too long", UL_ID[l], i); /* buffers of main.c */
        }
    }
    CHECK(ui_from_id("auto") == -1 && ui_from_id("") == -1 && ui_from_id("xx") == -1, "auto");
    CHECK(ui_from_system(-1) == UL_EN && ui_from_system(12) == UL_EN && ui_from_system(7) == UL_KO, "system");
    ui_sys = UL_RU;
    CHECK(tr(S_LANG) == UI_TEXT[UL_RU][S_LANG], "follow the console");
    ui_pick = UL_KO;
    CHECK(tr(S_LANG) == UI_TEXT[UL_KO][S_LANG], "picked");
    printf("test_uitext: %d/%d passed\n", total - fails, total);
    return fails != 0;
}
