#include <stdio.h>
#include "fontrule.h"

static int fails, total;
#define CHECK(cond, msg) do { total++; if (!(cond)) { fails++; printf("FAIL %s\n", msg); } } while (0)

enum { JPN = 0, USA, EUR, AUS, CHN, KOR, TWN };
#define BIT(r) (1u << (r))

int main(void) {
    fontrule_result r;
    /* KOR console */
    r = fontrule_decide(KOR, 1, BIT(KOR), NULL, NULL, 0);
    CHECK(r.family == FONT_KR && !r.swap, "KOR game on KOR");
    r = fontrule_decide(KOR, 1, BIT(JPN), NULL, NULL, 0);
    CHECK(r.family == FONT_STD && r.swap, "JPN game on KOR -> STD");
    r = fontrule_decide(KOR, 1, BIT(USA) | BIT(EUR) | BIT(AUS), NULL, NULL, 0);
    CHECK(r.family == FONT_STD && r.swap, "USA/EUR game on KOR -> STD");
    r = fontrule_decide(KOR, 1, BIT(CHN), NULL, NULL, 0);
    CHECK(r.family == FONT_CN && r.swap, "CHN game on KOR -> CN");
    r = fontrule_decide(KOR, 1, BIT(TWN), NULL, NULL, 0);
    CHECK(r.family == FONT_TW && r.swap, "TWN game on KOR -> TW");
    r = fontrule_decide(KOR, 1, SMDH_REGION_FREE, NULL, NULL, 0);
    CHECK(r.family == FONT_KR && !r.swap, "region-free stays system");
    r = fontrule_decide(KOR, 1, 0, NULL, NULL, 0);
    CHECK(r.family == FONT_KR && !r.swap, "unknown SMDH stays system");
    /* JPN console */
    r = fontrule_decide(JPN, 1, BIT(KOR), NULL, NULL, 0);
    CHECK(r.family == FONT_KR && r.swap, "KOR game on JPN -> KR");
    r = fontrule_decide(USA, 1, BIT(JPN), NULL, NULL, 0);
    CHECK(r.family == FONT_STD && !r.swap, "JPN game on USA: same STD font");
    /* locale.txt wins over SMDH */
    r = fontrule_decide(KOR, 1, BIT(JPN), "KOR KO\n", NULL, 0);
    CHECK(r.family == FONT_KR && !r.swap, "locale.txt KOR keeps KR");
    r = fontrule_decide(KOR, 1, BIT(KOR), "usa en", NULL, 0);
    CHECK(r.family == FONT_STD && r.swap, "locale.txt usa (lowercase) -> STD");
    CHECK(fontrule_parse_locale("  TWN TW") == TWN, "parse locale with spaces");
    CHECK(fontrule_parse_locale("XYZ") == -1, "parse bad locale");
    /* override wins over everything */
    fontrule_override ov[] = {{0x0004000000123400ULL, FONT_CN}};
    r = fontrule_decide(KOR, 0x0004000000123400ULL, BIT(JPN), "JPN JP", ov, 1);
    CHECK(r.family == FONT_CN && r.swap, "override");
    /* console region outside 0..6 (failed CFG read): no undefined shift, the title's own region decides */
    r = fontrule_decide(-1, 1, BIT(KOR), NULL, NULL, 0);
    CHECK(r.family == FONT_KR && r.reason[0] == 's', "region -1: KOR game -> KR by smdh");
    r = fontrule_decide(40, 1, BIT(JPN), NULL, NULL, 0);
    CHECK(r.family == FONT_STD && !r.swap, "region 40: treated as STD console");
    /* archive info */
    CHECK(fontrule_archive_tid(FONT_KR) == 0x0004009B00014202ULL, "KR archive tid");
    printf("%d/%d passed\n", total - fails, total);
    return fails != 0;
}
