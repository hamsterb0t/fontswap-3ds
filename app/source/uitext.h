/* The app's own words in the console's twelve languages (uitext.c). Plain C: also built by tests/test_uitext.c.
 * Order of the languages = the console's language number (CFG_Language: 0 = Japanese ... 11 = Traditional Chinese). */
#pragma once

enum { UL_JA, UL_EN, UL_FR, UL_DE, UL_IT, UL_ES, UL_ZH, UL_KO, UL_NL, UL_PT, UL_RU, UL_TW, UL_N };
extern const char *const UL_ID[UL_N], *const UL_NAME[UL_N];

typedef enum {
    /* tabs */ S_TBASIC, S_TGAMES, S_TPRESETS, S_TMANUAL,
    S_LANG, S_AUTOLANG /* %s */, S_HELP, S_LOADING,
    /* basic */ S_TITLE, S_NOPLG, S_NOFONT, S_READY, S_MODE /* %s */, S_MAUTO, S_MUNI,
    S_UNI1, S_UNI2, S_AUTO1, S_AUTO2,
    S_NEED /* %d */, S_MORE /* %d */, S_NEEDHINT, S_ALLOK, S_MAKE, S_ADV, S_CHANGED /* %s */,
    S_MAKING, S_WAIT, S_MADE, S_MADE2 /* %d */, S_FAILN /* %d */, S_SD, S_SAVEFAIL,
    /* games */ S_GTITLE /* %d %s */, S_GNONE, S_CONSOLE, S_CARD, S_REGION /* %s */, S_GMODE /* %s */, S_NOUNI, S_HOMES /* %s */, S_ON, S_OFF,
    S_AUTO, S_SET /* %s */, S_NONE, S_RUN /* %s */, S_SWAP, S_KEEP, S_HS /* %s */, S_NOFILE /* %s */, S_PREV,
    S_GUNI1, S_GUNI2, S_BAUTO, S_BNOW, S_FULL,
    S_RG /* Japan, Americas, Europe, Australia, China, Korea, Taiwan, region-free, unknown */, S_RG_END = S_RG + 8,
    S_WHY /* title, preset, own region rule, game's region, region-free, console font */, S_WHY_END = S_WHY + 5,
    S_FSTD, S_FEXT, S_FALL,
    /* presets */ S_PTITLE, S_BUILTIN, S_USER, S_PRULE /* %s %s */, S_PENTRIES /* %d */, S_PACTIVE /* %s */,
    S_BREG, S_BAPPLY, S_BUP, S_BDEL,
    S_NOREG, S_PFULL, S_MYPRESET /* %s */, S_REGD /* %s */, S_APPLIED /* %d */, S_NODEL, S_DELD /* %s */,
    S_PNAME, S_RENAMED /* %s */, S_RAISED /* %s */, S_ISTOP, S_ONLYON,
    S_BP /* names of fontrule_builtin_presets[], in its order */, S_BP_END = S_BP + 3,
    /* manual */ S_STOCK /* %s */, S_READFAIL /* %s */, S_MTITLE, S_MKIND /* %s */, S_MSIZE /* %lu */, S_MGLYPH /* %lu */, S_MHAS /* %s */,
    S_MNOTE, S_MSNAP, S_MPLG /* %s */, S_YES, S_MLOG, S_NOLOG, S_BSWAP, S_BRESTORE,
    S_EMAP, S_ECFNT, S_EBIG, S_EMEM, S_EPTR, S_EFAIL /* %s %08lX */, S_EDIFF /* %s */, S_DONE /* %lu */, S_BADINI /* %d */,
    /* font files made on the console */ S_FMAKE, S_FMAKING, S_FMADE,
    /* and why they could not be */ S_FFAIL, S_FE_ABSENT, S_FE_READ, S_FE_WRITE, S_FE_FULL, S_FE_MAKE, S_FE_SPACE /* %lu %lu */,
    /* self-repair (fontfix.c) */ S_ASK1, S_ASK2, S_ASK3, S_GET, S_CANCEL, S_DLING,
    S_ENET /* %08lX */, S_EINST /* %08lX */, S_ENAND, S_LOFF, S_FIX, S_FIXED,
    /* the Korean font was replaced: restore or keep */ S_RQ1, S_RQ2, S_RQ3, S_RGET, S_RKEEP, S_RFAIL, S_RDONE, S_RQ4, S_ELOW, S_LOST1, S_LOST2,
    S_N
} UiStr;
extern const char *const UI_TEXT[UL_N][S_N];

/* the console's language number -> ours; anything unknown: English */
int ui_from_system(int cfg);
/* "ko" -> UL_KO; -1 = follow the console ("auto", empty or unknown) */
int ui_from_id(const char *id);
extern int ui_sys, ui_pick; /* the console's language; the one picked in the app, -1 = follow the console */
int ui_now(void);
const char *tr(int id);
