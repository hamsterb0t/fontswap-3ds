#include <string.h>
#include "fontrule.h"

font_family fontrule_family_of_region(int r) {
    switch (r) {
    case 4: return FONT_CN;
    case 5: return FONT_KR;
    case 6: return FONT_TW;
    default: return FONT_STD; /* JPN, USA, EUR, AUS share the standard font */
    }
}

int fontrule_parse_locale(const char *t) {
    static const char *names[] = {"JPN", "USA", "EUR", "AUS", "CHN", "KOR", "TWN"};
    if (!t) return -1;
    while (*t == ' ' || *t == '\t' || *t == '\r' || *t == '\n') t++;
    for (int i = 0; i < 7; i++) {
        const char *n = names[i];
        if ((t[0] | 0x20) == (n[0] | 0x20) && (t[1] | 0x20) == (n[1] | 0x20) && (t[2] | 0x20) == (n[2] | 0x20))
            return i;
    }
    return -1;
}

fontrule_result fontrule_decide(int system_region, uint64_t tid, uint32_t lockout, const char *locale_txt,
                                const fontrule_override *ov, int n_ov) {
    font_family sys = fontrule_family_of_region(system_region);
    fontrule_result r = {sys, 0, "system"};

    for (int i = 0; ov && i < n_ov; i++)
        if (ov[i].title_id == tid) { r.family = ov[i].family; r.reason = "override"; goto done; }

    int lr = fontrule_parse_locale(locale_txt);
    if (lr >= 0) { r.family = fontrule_family_of_region(lr); r.reason = "locale.txt"; goto done; }

    if (lockout == 0 || (lockout & SMDH_REGION_FREE) == SMDH_REGION_FREE) {
        r.reason = lockout ? "region-free" : "system";
        goto done;
    }
    /* made for this console's region (a region outside 0..6, e.g. a failed CFG read, has no bit: shifting by it
     * would be undefined behaviour) */
    if (system_region >= 0 && system_region < 7 && (lockout & (1u << system_region))) goto done;

    /* foreign title: prefer the standard font if any JPN/USA/EUR/AUS bit is set */
    if (lockout & 0x0Fu) r.family = FONT_STD;
    else if (lockout & (1u << 5)) r.family = FONT_KR;
    else if (lockout & (1u << 4)) r.family = FONT_CN;
    else if (lockout & (1u << 6)) r.family = FONT_TW;
    r.reason = "smdh";
done:
    r.swap = r.family != sys;
    return r;
}

uint64_t fontrule_archive_tid(font_family f) {
    static const uint64_t t[FONT_COUNT] = {0x0004009B00014002ULL, 0x0004009B00014102ULL, 0x0004009B00014202ULL,
                                           0x0004009B00014302ULL};
    return f < FONT_COUNT ? t[f] : 0;
}

const char *fontrule_romfs_name(font_family f) {
    static const char *n[FONT_COUNT] = {"cbf_std.bcfnt.lz", "cbf_zh-Hans-CN.bcfnt.lz", "cbf_ko-Hang-KR.bcfnt.lz",
                                        "cbf_zh-Hant-TW.bcfnt.lz"};
    return f < FONT_COUNT ? n[f] : "";
}
