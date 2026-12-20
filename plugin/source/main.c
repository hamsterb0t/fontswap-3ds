/* FontSwap 자동 전환 플러그인 (Luma3DS 플러그인 로더 / Azahar 의 default.3gx).
 *
 * 게임 프로세스가 만들어진 직후, 게임 코드보다 먼저 한 번 실행된다(부트로더가 0x07000100 을 호출, 돌아오면 게임 시작).
 *  1 자기 타이틀 ID(Luma 확장 svcGetProcessInfo 0x10001), 콘솔 지역(cfg:u)
 *  2 sdmc:/3ds/fontswap/titles.ini + 켜진 프리셋(내장 4종 / presets/<id>.ini) + luma/titles/<TID>/locale.txt
 *    + lockout.txt(FontSwap 앱이 써 두는 TID별 SMDH 지역 비트) -> fontrule_decide_ex (앱·PC 테스트와 같은 코드)
 *  3 실기: Luma 가 열어 둔 물리 메모리 창(PA|0x80000000)으로 공유 글꼴 블록에 직접 쓴다(게임 주소 공간은 안 건드림).
 *    에뮬레이터: 그 창이 없어 APT:GetSharedFont + svcMapProcessMemoryEx 로 0x07400000 에 매핑해 쓴다.
 *    -> SD 글꼴을 복사·포인터 재배치(CFNU)
 *  4 돌아간다(게임은 평소처럼 GetSharedFont 로 새 글꼴을 본다).
 * 블록 머리 0x40 에 "FSWP"+글꼴 ID 를 남겨, 이미 같은 글꼴이면 건너뛴다(재부팅하면 NS 가 순정으로 다시 읽음 = 표시 없음).
 * newlib stdio·malloc 은 쓰지 않는다(게임 스레드의 TLS/reent 를 건드리지 않기 위해). IPC 는 직접 짠다.
 * 실기 미검증: Azahar 에서만 확인. */
#include <3ds.h>
#include <stddef.h>
#include <string.h>
#include "fontrule.h"

#define BLOCK 0x332000u   /* shared font block incl. 0x80 header */
#define ALIAS 0x07400000u /* writable alias of the block (free in every app: plugin exe 0x07000000, heap 0x08000000~) */
#define TAG_OFF 0x40u       /* "FSWP", font id[16] */
#define TAG_VA 0x58u        /* g_addr, for a block whose own pointers are half written */
#define MAXP 8
#define PCAP 128
#define DIR "/3ds/fontswap"

static Handle g_srv, g_fs;
static char g_log[2048];
static int g_loglen;
static char g_text[24576];
static u8 g_chunk[0x8000] __attribute__((aligned(8)));
static fontrule_entry g_ustore[512];
static fontrule_preset g_user;
static fontrule_entry g_pstore[MAXP][PCAP];
static fontrule_preset g_ps[MAXP];
static const fontrule_preset *g_active[MAXP];
static int g_nactive;
static char g_locale[64];

/* ---------------------------------------------------------------- log */
static void lg(const char *s) {
    int n = (int)strlen(s);
    if (g_loglen + n < (int)sizeof g_log - 2) memcpy(g_log + g_loglen, s, n), g_loglen += n;
}
static void lghex(u64 v, int digits) {
    char b[17];
    for (int i = digits - 1; i >= 0; i--, v >>= 4) b[i] = "0123456789ABCDEF"[v & 15];
    b[digits] = 0;
    lg(b);
}
static void lgdec(u32 v) {
    char b[12];
    int i = 11;
    b[i] = 0;
    do b[--i] = (char)('0' + v % 10); while (v /= 10);
    lg(b + i);
}
static void lgrc(const char *what, Result rc) { lg(" "), lg(what), lg("="), lghex((u32)rc, 8); }

/* ---------------------------------------------------------------- Luma custom SVCs */
static Result __attribute__((naked, noinline)) svc_map_ex(Handle dstp, u32 dst, Handle srcp, u32 src, u32 size) {
    __asm__ volatile("push {r4}\n ldr r4, [sp, #4]\n svc 0xA0\n pop {r4}\n bx lr");
}
static Result __attribute__((naked, noinline)) svc_flush_all(void) { /* svcFlushEntireDataCache, clean + invalidate, L2 included */
    __asm__ volatile("svc 0x92\n bx lr");
}
static Result __attribute__((naked, noinline)) svc_unmap_ex(Handle p, u32 addr, u32 size) {
    __asm__ volatile("svc 0xA1\n bx lr");
}

/* ---------------------------------------------------------------- IPC (no libctru service globals) */
static Result call(Handle h) {
    Result rc = svcSendSyncRequest(h);
    return R_FAILED(rc) ? rc : (Result)getThreadCommandBuffer()[1];
}

static Result srv_connect(void) {
    Result rc = svcConnectToPort(&g_srv, "srv:");
    if (R_FAILED(rc)) return rc;
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(0x1, 0, 2);
    c[1] = IPC_Desc_CurProcessId();
    return call(g_srv);
}

static Result srv_get(Handle *h, const char *name) {
    u32 *c = getThreadCommandBuffer();
    char n[8] = {0};
    size_t len = strlen(name);
    memcpy(n, name, len > 8 ? 8 : len);
    c[0] = IPC_MakeHeader(0x5, 4, 0);
    memcpy(&c[1], n, 8);
    c[3] = (u32)len;
    c[4] = 0;
    Result rc = call(g_srv);
    if (R_SUCCEEDED(rc)) *h = c[3];
    return rc;
}

static Result fs_init(void) {
    Result rc = srv_get(&g_fs, "fs:USER");
    if (R_FAILED(rc)) return rc;
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(0x801, 0, 2);
    c[1] = IPC_Desc_CurProcessId();
    return call(g_fs);
}

static Result fs_open(Handle *out, const char *path, u32 flags) {
    static const char empty[1] = "";
    u32 *c = getThreadCommandBuffer();
    u32 n = (u32)strlen(path) + 1;
    c[0] = IPC_MakeHeader(0x803, 8, 4);
    c[1] = 0;
    c[2] = ARCHIVE_SDMC;
    c[3] = PATH_EMPTY;
    c[4] = 1;
    c[5] = PATH_ASCII;
    c[6] = n;
    c[7] = flags;
    c[8] = 0;
    c[9] = IPC_Desc_StaticBuffer(1, 2);
    c[10] = (u32)empty;
    c[11] = IPC_Desc_StaticBuffer(n, 0);
    c[12] = (u32)path;
    Result rc = call(g_fs);
    if (R_SUCCEEDED(rc)) *out = c[3];
    return rc;
}

/* whole small text file into g_text (NUL-terminated); length or -1 */
static int read_text(const char *path) {
    Handle f;
    u64 size = 0;
    u32 got = 0;
    g_text[0] = 0;
    if (R_FAILED(fs_open(&f, path, FS_OPEN_READ))) return -1;
    int ok = R_SUCCEEDED(FSFILE_GetSize(f, &size)) && size < sizeof g_text &&
             R_SUCCEEDED(FSFILE_Read(f, &got, 0, g_text, (u32)size)) && got == size;
    FSFILE_Close(f);
    if (!ok) { g_text[0] = 0; lg(" unreadable "), lg(path); return -1; }
    g_text[got] = 0;
    return (int)got;
}

static int cfg_region(void) {
    Handle h;
    if (R_FAILED(srv_get(&h, "cfg:u"))) return -1;
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(0x2, 0, 0);
    Result rc = call(h);
    int r = R_SUCCEEDED(rc) ? (int)(u8)c[2] : -1;
    svcCloseHandle(h);
    return r;
}

static Result apt_shared_font(Handle *mem, u32 *addr) {
    Handle h;
    Result rc = srv_get(&h, "APT:U");
    if (R_FAILED(rc)) return rc;
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(0x44, 0, 0);
    rc = call(h);
    if (R_SUCCEEDED(rc)) *addr = c[2], *mem = c[4];
    svcCloseHandle(h);
    return rc;
}

/* ---------------------------------------------------------------- settings -> decision */
static void load_settings(void) {
    fontrule_preset_init(&g_user, g_ustore, (int)(sizeof g_ustore / sizeof g_ustore[0]));
    int n = read_text(DIR "/titles.ini");
    if (n >= 0) fontrule_ini_parse(&g_user, g_text, n);
    char use[FONTRULE_USE_MAX];
    memcpy(use, g_user.use, sizeof use);
    use[sizeof use - 1] = 0;
    g_nactive = 0;
    for (char *p = use; *p && g_nactive < MAXP;) {
        char *e = strchr(p, ',');
        if (e) *e = 0;
        fontrule_preset *ps = &g_ps[g_nactive];
        fontrule_preset_init(ps, g_pstore[g_nactive], PCAP);
        int ok = 0;
        for (int i = 0; i < FONTRULE_BUILTIN_PRESET_COUNT && !ok; i++)
            if (!strcmp(p, fontrule_builtin_presets[i].id)) {
                fontrule_ini_parse(ps, fontrule_builtin_presets[i].rules, (int)strlen(fontrule_builtin_presets[i].rules));
                ok = 1;
            }
        if (!ok && strlen(p) < 40) {
            char path[80] = DIR "/presets/";
            strcat(path, p);
            strcat(path, ".ini");
            int m = read_text(path);
            if (m >= 0) fontrule_ini_parse(ps, g_text, m), ok = 1;
        }
        if (ok) strcpy(ps->name, p), g_active[g_nactive++] = ps; /* log shows the preset id */
        else lg(" preset?"), lg(p);
        if (!e) break;
        p = e + 1;
    }
}

static int hexval(char ch) {
    return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1;
}

/* Region bits from the running title's own icon (ExeFS "icon" = SMDH, +0x2018). Archive 3 = the caller's own NCCH, file path
 * {2 = ExeFS, name[8]}; no lockout.txt (written by the FontSwap app) or locale.txt needed. 0 = not available. */
static u32 own_lockout(void) {
    static const struct { u32 type; char name[8]; } file = {2, "icon"};
    static const char empty[1] = "";
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(0x803, 8, 4);
    c[1] = 0;
    c[2] = 3;
    c[3] = PATH_EMPTY;
    c[4] = 1;
    c[5] = PATH_BINARY;
    c[6] = sizeof file;
    c[7] = FS_OPEN_READ;
    c[8] = 0;
    c[9] = IPC_Desc_StaticBuffer(1, 2);
    c[10] = (u32)(size_t)empty;
    c[11] = IPC_Desc_StaticBuffer(sizeof file, 0);
    c[12] = (u32)(size_t)&file;
    if (R_FAILED(call(g_fs))) return 0;
    Handle f = c[3];
    /* such a file can only be read whole, in one go from offset 0 */
    u32 bits = 0, got = 0;
    if (R_SUCCEEDED(FSFILE_Read(f, &got, 0, g_chunk, 0x36C0)) && got == 0x36C0 && !memcmp(g_chunk, "SMDH", 4))
        memcpy(&bits, g_chunk + 0x2018, 4);
    FSFILE_Close(f);
    return bits;
}

/* lockout.txt: "<16 hex TID> <8 hex SMDH region lockout>" per line (written by the FontSwap app) */
static u32 cached_lockout(u64 tid, int *found) {
    *found = 0;
    int n = read_text(DIR "/lockout.txt");
    for (int i = 0; n > 0 && i + 25 <= n; ) {
        u64 t = 0;
        u32 v = 0;
        int ok = 1;
        for (int k = 0; k < 16 && ok; k++) { int h = hexval(g_text[i + k]); ok = h >= 0; t = t << 4 | (u32)(h & 15); }
        ok = ok && g_text[i + 16] == ' ';
        for (int k = 0; k < 8 && ok; k++) { int h = hexval(g_text[i + 17 + k]); ok = h >= 0; v = v << 4 | (u32)(h & 15); }
        if (ok && t == tid) { *found = 1; return v; }
        while (i < n && g_text[i] != '\n') i++;
        i++;
    }
    return 0;
}

/* ---------------------------------------------------------------- shared font write */
static u8 *g_hw; /* console: the shared font block through Luma's physical memory window, NULL = emulator path */
/* Other processes (HOME above all) read the block at any moment, also while it is being written: their character lookup
 * follows FINF -> CMAP/CWDH chains by absolute pointers. New 3DS: HOME crashed while a game was closing because
 * the block held the raw file for a while, whose pointers are file offsets = addresses in HOME's own memory.
 * So copy_font never lets a reader see an unfinished table: new tables are completed where nobody looks, then the header
 * words are switched, and the old tables are overwritten only after readers had time to finish. Glyph sheets are pixels
 * only (wrong pictures for a moment, no pointers). Offsets below count from the CFNT header (block + 0x80). */
typedef struct { u32 lo, hi; } span;
/* Two-view fonts (tools/inplace.py): the console font with every one of its glyphs left in its cell, Korean glyphs in the cells
 * of rare kanji, and two CMAPs: one for HOME, one for the game. HOME remembers laid-out text as cell positions, so it stays
 * right whatever the game uses, and opening HOME needs two header words instead of a 3 MB font. Header words from 0x5C (file
 * offsets, kept in the block): "FSV1", start of the new tables, HOME cwdh, HOME cmap, game cwdh, game cmap.
 * Ids: "std@kr" = fonts/dual_std_kr.bcfnt, "std=kr" = fonts/uni_std_kr.bcfnt (one view, never switched). */
enum { X_MAGIC = 0x5C, X_LO = 0x60, X_HOME = 0x64, X_GAME = 0x6C, X_FSV1 = 0x31565346 };
static int two_view(const char *id) { return strchr(id, '@') != NULL; }
static int in_place(const char *id) { return strchr(id, '@') || strchr(id, '='); }
enum { F_TGLP = 0x24, F_CWDH = 0x28, F_CMAP = 0x2C, F_SHEET = 0x50, HDR_SIZE = 0x80, CWDH_NEXT = 4, CMAP_NEXT = 8 };
#define READERS_DONE_NS 60000000LL /* a few frames: longer than any single character lookup */

/* Whole words through volatile: the console's view of the block is strongly ordered memory, where an unaligned or
 * merged access faults. Font files are a multiple of 4 bytes (checked in open_font). */
static void copy_words(void *dst, const void *src, u32 n) {
    volatile u32 *d = dst;
    const volatile u32 *s = src;
    for (n /= 4; n; n--) *d++ = *s++;
}

static void hw_flush(void) { if (g_hw) { __sync_synchronize(); svc_flush_all(); } }

/* Extent of the tables now in use (walks the live chains, font base b mapped at va). -1 = not a sane font. */
static int live_tables(const volatile u32 *b, u32 va, span *s) {
    const u32 limit = BLOCK - 0x80;
    s->lo = limit, s->hi = 0;
    for (int k = 0; k < 2; k++) {
        u32 o = b[(k ? F_CMAP : F_CWDH) / 4] - va;
        for (int i = 0; ; i++) {
            if (i >= 4096 || (o & 3) || o < HDR_SIZE + 8 || o > limit - 16) return -1;
            u32 n = b[(o - 4) / 4], next = b[(o + (k ? CMAP_NEXT : CWDH_NEXT)) / 4];
            if (n < 16 || n > limit - (o - 8)) return -1;
            if (o - 8 < s->lo) s->lo = o - 8;
            if (o - 8 + n > s->hi) s->hi = o - 8 + n;
            if (!next) break;
            o = next - va;
        }
    }
    return 0;
}

/* File bytes off..off+n (n <= sizeof g_chunk): from memory, or read into g_chunk. NULL = read error. */
static const u8 *fetch(Handle f, const u8 *src, u32 off, u32 n) {
    u32 got = 0;
    if (src) return src + off;
    if (R_FAILED(FSFILE_Read(f, &got, off, g_chunk, n)) || got != n) { lg(" read-fail@"), lgdec(off); return NULL; }
    return g_chunk;
}

/* File range off..end to font offset `at`. */
static int copy_range(Handle f, const u8 *src, u8 *b, u32 off, u32 end, u32 at) {
    while (off < end) {
        u32 n = end - off > sizeof g_chunk ? sizeof g_chunk : end - off;
        const u8 *p = fetch(f, src, off, n);
        if (!p) return -1;
        copy_words(b + at, p, n);
        off += n, at += n;
    }
    return 0;
}

/* Tables (file range lo..size) to font offset `at`, pointers made absolute. Not visible to readers yet. */
static int put_tables(Handle f, const u8 *src, u8 *b, u32 va, const u32 *hdr, u32 lo, u32 size, u32 at) {
    /* first node of every chain: the header's, then the views' (a chain shared by two views only once) */
    u32 cw[3] = {hdr[F_CWDH / 4]}, cm[3] = {hdr[F_CMAP / 4]};
    if (hdr[X_MAGIC / 4] == X_FSV1)
        cw[1] = hdr[X_HOME / 4], cm[1] = hdr[X_HOME / 4 + 1], cw[2] = hdr[X_GAME / 4], cm[2] = hdr[X_GAME / 4 + 1];
    if (copy_range(f, src, b, lo, size, at)) return -1;
    for (int k = 0; k < 6; k++) {
        const u32 *c = k < 3 ? cw : cm;
        int v = k % 3, dup = !c[v];
        for (int i = 0; i < v; i++) dup |= c[i] == c[v];
        if (dup) continue;
        u32 o = c[v];
        for (int i = 0; ; i++) {
            if (i >= 4096 || (o & 3) || o < lo + 8 || o > size - 16) { lg(" bad-pointers"); return -1; }
            volatile u32 *t = (volatile u32 *)(b + (o - lo + at));
            u32 n = t[-1];
            if (n < 16 || n > size - (o - 8)) { lg(" bad-pointers"); return -1; }
            volatile u32 *next = t + (k < 3 ? CWDH_NEXT : CMAP_NEXT) / 4;
            o = *next;
            if (!o) break;
            *next = va + (o - lo + at);
        }
    }
    return 0;
}

/* Makes the tables at `at` the live ones; returns when nobody can still be reading the previous ones. */
static void switch_tables(u8 *b, u32 va, const u32 *hdr, u32 lo, u32 at) {
    u32 h[HDR_SIZE / 4];
    memcpy(h, hdr, sizeof h);
    h[0] = 0x554E4643; /* "CFNU" */
    h[F_TGLP / 4] += va;
    h[F_SHEET / 4] += va;
    h[F_CWDH / 4] += va + at - lo;
    h[F_CMAP / 4] += va + at - lo;
    hw_flush();
    copy_words(b, h, sizeof h);
    hw_flush();
    svcSleepThread(READERS_DONE_NS);
}

/* Two-view font in the block: HOME's or the game's characters. Both sets of tables stay where they are. */
static int set_view(u8 *m, u32 addr, int game) {
    volatile u32 *b = (volatile u32 *)(m + 0x80);
    u32 x = (game ? X_GAME : X_HOME) / 4, cw = b[x], cm = b[x + 1];
    if (b[X_MAGIC / 4] != X_FSV1 || cw >= BLOCK - 0x80 || cm >= BLOCK - 0x80) return -1;
    b[F_CWDH / 4] = addr + 0x80 + cw;
    b[F_CMAP / 4] = addr + 0x80 + cm;
    hw_flush();
    return 0;
}

static void font_file(const char *id, char *path) {
    char fn[32];
    if (in_place(id)) {
        strcpy(path, two_view(id) ? DIR "/fonts/dual_" : DIR "/fonts/uni_");
        strcat(path, id);
        for (char *p = path; *p; p++) if (*p == '@' || *p == '=') *p = '_';
        strcat(path, ".bcfnt");
        return;
    }
    if (fontid_filename(id, fn, sizeof fn)) fn[0] = 0;
    strcpy(path, DIR "/fonts/");
    strcat(path, fn);
}

/* Opens and checks the font file. size out. 0 ok. */
static int open_font(const char *id, Handle *f, u32 *size) {
    char path[80];
    u64 sz = 0;
    font_file(id, path);
    if (R_FAILED(fs_open(f, path, FS_OPEN_READ))) { lg(" no-file "), lg(path); return -1; }
    u32 got = 0;
    if (R_FAILED(FSFILE_GetSize(*f, &sz)) || sz < sizeof(CFNT_s) || sz > BLOCK - 0x80 || (sz & 3) ||
        R_FAILED(FSFILE_Read(*f, &got, 0, g_chunk, 4)) || got != 4 || memcmp(g_chunk, "CFNT", 4)) {
        lg(" bad-file "), lg(path), lg(" size "), lgdec((u32)sz);
        FSFILE_Close(*f);
        return -1;
    }
    *size = (u32)sz;
    return 0;
}

/* Copies a font (opened file f, or src bytes when src != NULL) into the writable alias m (block mapped at addr).
 * 0 ok; 1 = unusable file, block untouched; -1 = not finished, the block needs another write. */
static int copy_font(Handle f, const u8 *src, u32 size, u8 *m, u32 addr, const char *id) {
    u8 *b = m + 0x80;
    const u32 va = addr + 0x80;
    u32 hdr[HDR_SIZE / 4];
    const u8 *p = size > HDR_SIZE ? fetch(f, src, 0, HDR_SIZE) : NULL;
    if (!p) return 1;
    memcpy(hdr, p, sizeof hdr);
    u32 lo = (hdr[F_CWDH / 4] < hdr[F_CMAP / 4] ? hdr[F_CWDH / 4] : hdr[F_CMAP / 4]) - 8;
    if (hdr[X_MAGIC / 4] == X_FSV1) {
        for (int i = 0; i < 4; i++) if (hdr[X_HOME / 4 + i] < hdr[X_LO / 4]) lo = 0;
        if (lo) lo = hdr[X_LO / 4];
    } else if (in_place(id)) {
        lo = 0;
    }
    if (hdr[F_TGLP / 4] != 0x3C || hdr[F_SHEET / 4] != HDR_SIZE || (lo & 3) || lo < HDR_SIZE || lo > size - 16) {
        lg(" bad-pointers");
        return 1;
    }
    /* the new tables' own place may be where the old ones are still being read: then they wait behind the fonts or over glyph sheets */
    const u32 len = size - lo;
    span old;
    u32 at = lo;
    if (live_tables((const volatile u32 *)b, va, &old) == 0 && lo < old.hi && old.lo < size) {
        u32 tail = ((old.hi > size ? old.hi : size) + 3) & ~3u; /* behind both fonts, if the block has room there */
        if (tail + len <= BLOCK - 0x80) at = tail;
        else if (HDR_SIZE + len <= old.lo && HDR_SIZE + len <= lo) at = HDR_SIZE;
        else { lg(" no-room"); return 1; }
    }
    /* "?" until finished: if the game is killed half way (HOME -> close, power), the next plugin run must see a damaged
     * block and write again; with no tag it would take the block for the untouched console font and leave it broken. */
    u32 tag[8] = {0};
    memcpy(tag, "FSWP?", 6);
    tag[(TAG_VA - TAG_OFF) / 4] = addr;
    copy_words(m + TAG_OFF, tag, sizeof tag);
    __sync_synchronize(); /* in memory before the font bytes (and not dropped as a dead store) */
    if (put_tables(f, src, b, va, hdr, lo, size, at)) return -1;
    switch_tables(b, va, hdr, lo, at);
    if (at == lo) {
        if (copy_range(f, src, b, HDR_SIZE, lo, HDR_SIZE)) return -1;
    } else {
        u32 sheets = at == HDR_SIZE ? at + len : HDR_SIZE; /* tables waiting on the first sheets: those come last */
        if (copy_range(f, src, b, sheets, lo, sheets) || put_tables(f, src, b, va, hdr, lo, size, lo)) return -1;
        switch_tables(b, va, hdr, lo, lo);
        if (at == HDR_SIZE && copy_range(f, src, b, at, at + len, at)) return -1;
    }
    volatile u32 *h = (volatile u32 *)m;
    h[0] = 2;
    h[2] = size;
    memset((char *)tag + 4, 0, FONTID_MAX);
    memcpy((char *)tag + 4, id, strlen(id) + 1);
    copy_words(m + TAG_OFF, tag, sizeof tag);
    return 0;
}

/* console font file bytes kept in the plugin heap (PluginHeader heapVA/heapSize) for a fast restore on HOME/exit */
static const u8 *g_cache;
static u32 g_cache_size;
static char g_cache_id[FONTID_MAX];

/* Writes font id into the alias m. 0 ok, 1 = no usable file (block untouched), -1 = block damaged. */
static int load_into(const char *id, u8 *m, u32 addr) {
    if (g_cache && !strcmp(id, g_cache_id)) {
        lg(" (cache)");
        return copy_font(0, g_cache, g_cache_size, m, addr, id);
    }
    Handle f;
    u32 size;
    if (open_font(id, &f, &size)) return 1;
    int bad = copy_font(f, NULL, size, m, addr, id);
    FSFILE_Close(f);
    return bad;
}

static Handle g_mem;            /* emulator only: shared font memory block (APT:GetSharedFont) */
static u32 g_addr;              /* address every process sees the block at (font pointers are absolute) */
static int g_mapped;
static char g_now[FONTID_MAX];  /* font in the block after the last apply ("?" = unknown/damaged) */

/* CFG region that stands for the console's own font (block word 1: 1 std, 2 CHN, 3 KOR, 4 TWN; never changed by us or the
 * app). Not cfg:u: Luma's locale.txt emulation answers with the game's region there. -1 = not a font block. */
static int block_region(const volatile u32 *h) {
    static const s8 r[5] = {-1, 1, 4, 5, 6};
    return h[1] < 5 ? r[h[1]] : -1;
}

/* Console path. Luma's kernel extension maps physical memory 0..0x30000000 uncached and user-writable at PA|0x80000000
 * (k11_extension main.c), and the shared font is the first block of the SYSTEM region, right after the application region.
 * So neither APT nor svcMapMemoryBlock is used and the game's address space stays exactly as the kernel made it: with the
 * block mapped and unmapped before the game ran, the game stopped in its own start-up (New 3DS, Luma 13.3.3).
 * The memory is strongly ordered: aligned accesses only (copy_words). Nothing is written unless the block looks right. */
static int hw_block_open(void) {
    s64 v = 0, app = 0;
    if (R_SUCCEEDED(svcGetSystemInfo(&v, 0x20000, 0)) && v) return -1; /* emulator id, 1 Citra, else Azahar: no such window */
    if (R_FAILED(svcGetSystemInfo(&app, 0x10000, 0x80)) || app < 0x4000000 || app > 0x10000000 - (s64)BLOCK || (app & 0xFFFFF))
        { lg(" app-region? "), lghex((u64)app, 8); return -2; }
    volatile u32 *h = (volatile u32 *)(0xA0000000u + (u32)app);
    u32 tglp = h[(0x80 + offsetof(CFNT_s, finf) + offsetof(FINF_s, tglp)) / 4];
    int tagged = h[TAG_OFF / 4] == 0x50575346; /* "FSWP" */
    u32 va = 0x14000000u + (u32)app;
    if (tagged && h[TAG_VA / 4]) va = h[TAG_VA / 4];
    else if (tglp - va >= BLOCK) va = 0x30000000u + (u32)app;
    if (h[0] != 2 || block_region(h) < 0 || (!tagged && (h[0x80 / 4] != 0x554E4643 || tglp - va >= BLOCK))) {
        lg(" not-a-font-block "), lghex(h[0], 8), lg(" "), lghex(h[1], 8), lg(" "), lghex(h[0x80 / 4], 8), lg(" "), lghex(tglp, 8);
        return -2;
    }
    g_hw = (u8 *)h;
    g_addr = va;
    lg(" hw");
    return 0;
}

static Result font_block_open(void) {
    Result rc = hw_block_open();
    if (rc == -1) {
        rc = apt_shared_font(&g_mem, &g_addr);
        if (R_SUCCEEDED(rc) && !g_mem) rc = -1;
        if (R_FAILED(rc)) lgrc("GetSharedFont", rc);
    }
    if (R_SUCCEEDED(rc)) lg(" block "), lghex(g_addr, 8);
    return rc;
}

/* Writable view of the block, NULL = none. */
static u8 *block_begin(void) {
    if (g_hw) {
        svc_flush_all(); /* no cached line of the block may be written back over, or hide, the uncached writes */
        return g_hw;
    }
    /* addr 0 = the block's own address (as libctru fontEnsureMapped). 0xE0A01BF5 = already mapped (the game's; not ours to unmap). */
    Result rc = svcMapMemoryBlock(g_mem, 0, MEMPERM_READ, MEMPERM_DONTCARE);
    g_mapped = R_SUCCEEDED(rc);
    if (R_FAILED(rc) && (u32)rc != 0xE0A01BF5) { lgrc("MapMemoryBlock", rc); return NULL; }
    rc = svc_map_ex(CUR_PROCESS_HANDLE, ALIAS, CUR_PROCESS_HANDLE, g_addr, BLOCK);
    if (R_SUCCEEDED(rc)) return (u8 *)ALIAS;
    lgrc("MapProcessMemoryEx", rc);
    if (g_mapped) svcUnmapMemoryBlock(g_mem, g_addr);
    return NULL;
}

static void block_end(void) {
    if (g_hw) { __sync_synchronize(); svc_flush_all(); return; }
    svcFlushProcessDataCache(CUR_PROCESS_HANDLE, ALIAS, BLOCK);
    Result rc = svc_unmap_ex(CUR_PROCESS_HANDLE, ALIAS, BLOCK);
    if (R_FAILED(rc)) lgrc("UnmapEx", rc);
    if (g_mapped) svcUnmapMemoryBlock(g_mem, g_addr); /* the game maps it again itself */
}

/* Puts font `id` into the shared block (console = the console's own font id, used when the block has no tag and for repair). */
static void apply(const char *id, const char *console) {
    u8 *m = block_begin();
    if (!m) return;
    char cur[FONTID_MAX];
    u32 tag[(4 + FONTID_MAX) / 4];
    copy_words(tag, m + TAG_OFF, sizeof tag);
    if (!memcmp(tag, "FSWP", 4)) {
        memcpy(cur, (char *)tag + 4, FONTID_MAX);
        cur[FONTID_MAX - 1] = 0;
    } else {
        strcpy(cur, console); /* untouched since boot: NS loaded the console's own font */
    }
    strcpy(g_now, cur);
    lg(" now "), lg(cur);
    if (!strcmp(cur, id)) {
        lg(" -> same, skip");
    } else {
        u32 t0 = (u32)svcGetSystemTick();
        int r = load_into(id, m, g_addr);
        if (r == 0) {
            lg(" -> wrote "), lg(id), lg(" "), lgdec(((volatile u32 *)m)[2]);
            lg(" "), lgdec(((u32)svcGetSystemTick() - t0) / 268112u), lg("ms");
            strcpy(g_now, id);
        } else if (r < 0) { /* put the console font back rather than leave a broken block */
            r = load_into(console, m, g_addr);
            lg(r == 0 ? " -> restored console font" : r < 0 ? " restore-FAILED(reboot needed)" : " block-DAMAGED(reboot needed)");
            strcpy(g_now, r == 0 ? console : "?");
        }
    }
    block_end();
}

static void show_view(int game) {
    u8 *m = block_begin();
    if (!m) return;
    lg(set_view(m, g_addr, game) ? " view-FAILED" : game ? " game view" : " HOME view");
    block_end();
}

static int block_in_place(void) {
    u32 tag[(4 + FONTID_MAX) / 4];
    u8 *m = block_begin();
    if (!m) return 0;
    copy_words(tag, m + TAG_OFF, sizeof tag);
    block_end();
    ((char *)tag)[sizeof tag - 1] = 0;
    return !memcmp(tag, "FSWP", 4) && in_place((char *)tag + 4);
}

static void write_log(void) {
    Handle f;
    u64 size = 0;
    u32 w = 0;
    g_log[g_loglen++] = '\n';
    if (R_FAILED(fs_open(&f, DIR "/plugin.log", FS_OPEN_READ | FS_OPEN_WRITE | FS_OPEN_CREATE))) return;
    FSFILE_GetSize(f, &size);
    if (size > 32768) FSFILE_SetSize(f, 0), size = 0;
    FSFILE_Write(f, &w, size, g_log, (u32)g_loglen, FS_WRITE_FLUSH);
    FSFILE_Close(f);
}

/* ---------------------------------------------------------------- plugin loader events (Luma3DS rosalina plgloader.c / plgldr.c)
 * PluginHeader at 0x07000000: +0x18 plgldrEvent (s32*), +0x1C plgldrReply (s32*), +0x20 notifyHomeEvent (u8),
 * +0x28 waitForReplyTimeout (u64 ns, loader sets 10 s). Event values: WAIT -1, OK 0, SLEEP_ENTRY 1, SLEEP_EXIT 2,
 * ABOUT_TO_SWAP 3, ABOUT_TO_EXIT 4, HOME_ENTER 5, HOME_EXIT 6.
 * Rosalina writes the event word without signalling (EXIT/HOME) and waits on the reply word (timeout) -> the plugin polls.
 * Reply = same as libctru-less plgldr.c PLGLDR__Status: reply=OK, event=WAIT, and for >= ABOUT_TO_SWAP signal the reply
 * address; after ABOUT_TO_SWAP wait until the event is >= OK again (swapped back in, O3DS swap strategy).
 * HOME_ENTER/HOME_EXIT come only when notifyHomeEvent=1 and the loader is not swapping the plugin out (O3DS SWAP -> 3).
 * Azahar: plg:ldr GetArbiter returns "not implemented" and no events are sent -> logged, thread not started. */
enum { EV_WAIT = -1, EV_OK = 0, EV_ABOUT_TO_SWAP = 3, EV_ABOUT_TO_EXIT = 4, EV_HOME_ENTER = 5, EV_HOME_EXIT = 6 };
#define PLG_HDR 0x07000000u
static Handle g_arb;
static s32 *g_ev, *g_rep;
static char g_game[FONTID_MAX], g_cons[FONTID_MAX];
static int g_swap;
static u64 g_stack[0x1000 / 8];

#ifdef FSWP_FAKE_EVENTS
static void write_log(void);
/* Test build only (make EXTRA=-DFSWP_FAKE_EVENTS; Azahar sends no plugin events): the event thread raises
 * HOME_ENTER, HOME_EXIT, ABOUT_TO_EXIT itself at 8/16/24 s (emulated), so the restore/re-apply path runs in Azahar
 * (second thread, block already mapped by the game, SD read). Rosalina's arbiter handshake is not covered. */
static s32 g_fake_ev = EV_OK, g_fake_rep;
static int g_fake_tick;
static void fake_tick(void) {
    static const s32 seq[3] = {EV_HOME_ENTER, EV_HOME_EXIT, EV_ABOUT_TO_EXIT};
    int t = ++g_fake_tick; /* 16 ms per tick */
    if (t == 1) { g_loglen = 0; lg("fake tick "), lgdec((u32)t); write_log(); }
    if (t % 500 == 0 && t / 500 <= 3) g_fake_ev = seq[t / 500 - 1];
}
#endif

static s32 ev_load(s32 *a) {
    s32 v;
    do v = __ldrex(a); while (__strex(a, v));
    return v;
}
static void ev_store(s32 *a, s32 v) {
    do __ldrex(a); while (__strex(a, v));
}

static int events_init(int home) {
#ifdef FSWP_FAKE_EVENTS
    g_ev = &g_fake_ev, g_rep = &g_fake_rep, g_arb = 0;
    lg(" FAKE-EVENTS");
    (void)home;
    return 0;
#endif
    Handle plg = 0;
    Result rc = svcConnectToPort(&plg, "plg:ldr");
    if (R_FAILED(rc)) { lgrc("events:plg:ldr", rc); return -1; }
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(9, 0, 0);
    rc = call(plg);
    if (R_SUCCEEDED(rc)) g_arb = c[3];
    svcCloseHandle(plg);
    volatile u32 *h = (volatile u32 *)PLG_HDR;
    g_ev = (s32 *)h[6];
    g_rep = (s32 *)h[7];
    if (R_FAILED(rc) || !g_arb || !g_ev || !g_rep) { lgrc("events:GetArbiter", rc); return -1; }
    if (home) {
        *(volatile u8 *)(PLG_HDR + 0x20) = 1; /* rosalina reads it through the physical address */
        svcFlushProcessDataCache(CUR_PROCESS_HANDLE, PLG_HDR, 0x100);
    }
    return 0;
}

/* Luma derives HOME_ENTER/HOME_EXIT from the APT parameters the game receives (k11_extension SendSyncRequest.c): ENTER = a
 * RESPONSE (HOME or an applet took the screen), EXIT = the next APT:ReceiveParameter of any kind, even one that failed. So
 * EXIT may come while HOME is still open, and no second one follows: the game's font is then shown under HOME. Harmless with
 * a two-view font, wrong letters in HOME with a full swap (seen once with Animal Crossing, New 3DS). */
static void on_event(s32 e) {
    const char *want = NULL;
    g_loglen = 0;
    lg("event "), lgdec((u32)e);
    int console = e == EV_ABOUT_TO_EXIT || (g_swap && (e == EV_HOME_ENTER || e == EV_ABOUT_TO_SWAP));
    if (console) want = g_cons;
    else if (g_swap && e == EV_HOME_EXIT) want = g_game;
    if (!want) return;
    if (two_view(g_game)) show_view(!console);
    else apply(want, g_cons);
}

#define POLL_NS 16000000LL /* a frame: HOME waits for the answer */
static void ev_thread(void *arg) {
    for (;;) {
        s32 e = ev_load(g_ev);
        if (e <= EV_OK) {
            svcSleepThread(POLL_NS);
#ifdef FSWP_FAKE_EVENTS
            fake_tick();
#endif
            continue;
        }
        on_event(e);
        if (e == EV_ABOUT_TO_EXIT || e == EV_ABOUT_TO_SWAP) write_log(); /* no time for it after the answer */
        ev_store(g_rep, EV_OK);
        ev_store(g_ev, EV_WAIT);
        if (e < EV_ABOUT_TO_SWAP) continue;
        if (g_arb) svcArbitrateAddress(g_arb, (u32)g_rep, ARBITRATION_SIGNAL, 1, 0);
        if (e == EV_HOME_ENTER || e == EV_HOME_EXIT) write_log(); /* HOME is not kept waiting for the SD card */
        if (e == EV_ABOUT_TO_SWAP && g_arb) {
            svcArbitrateAddress(g_arb, (u32)g_ev, ARBITRATION_WAIT_IF_LESS_THAN, EV_OK, 0);
            if (g_swap) { g_loglen = 0; lg("event resume"); if (two_view(g_game)) show_view(1); else apply(g_game, g_cons); write_log(); }
        } else if (e == EV_ABOUT_TO_EXIT) {
            if (g_mem) svcCloseHandle(g_mem);
            if (g_arb) svcCloseHandle(g_arb);
            svcCloseHandle(g_fs);
            svcCloseHandle(g_srv);
            svcExitThread();
        }
    }
}

/* Reads the console font into the plugin heap if it fits (2 MiB plugin block: KOR kr 1.4 MB fits, bigger fonts are read from SD). */
static void cache_console(const char *console) {
    volatile u32 *h = (volatile u32 *)PLG_HDR;
    u32 va = h[2], cap = h[3];
    Handle f;
    u32 size, got = 0;
    if (!va || !cap || open_font(console, &f, &size)) return;
    if (size <= cap && R_SUCCEEDED(FSFILE_Read(f, &got, 0, (void *)va, size)) && got == size)
        g_cache = (const u8 *)va, g_cache_size = size, strcpy(g_cache_id, console);
    FSFILE_Close(f);
    lg(g_cache ? " console-font cached" : " console-font from SD"), lg(" heap "), lgdec(cap);
}

/* Starts the event thread when the block holds a non-console font. 1 = started (keeps g_mem, g_fs, g_srv open). */
static int events_start(const char *game, const char *console, int home) {
    if (!g_now[0] || !strcmp(g_now, console) || !strcmp(g_now, "?")) return 0; /* "" = block not reached */
    if (events_init(home)) { lg(" (no plugin events: the font stays after exit)"); return 0; }
    strcpy(g_game, g_now);
    strcpy(g_cons, console);
    if (!two_view(g_now)) cache_console(console);
    g_swap = home;
    s32 prio = 0x30;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    prio = prio > 0x19 ? prio - 1 : 0x18;
    Handle th;
    Result rc = svcCreateThread(&th, ev_thread, 0, (u32 *)(g_stack + sizeof g_stack / sizeof g_stack[0]), prio, -2);
    if (R_FAILED(rc)) { lgrc("events:CreateThread", rc); svcCloseHandle(g_arb); return 0; }
    svcCloseHandle(th);
    lg(home ? " events on (exit+HOME restore)" : " events on (exit restore)");
    (void)game;
    return 1;
}

static void run(void) {
    s64 tid64 = 0;
    svcGetProcessInfo(&tid64, CUR_PROCESS_HANDLE, 0x10001);
    u64 tid = (u64)tid64;
    if (R_FAILED(srv_connect())) return;
    if (R_FAILED(fs_init())) goto out;
    lg("tid "), lghex(tid, 16);
    u32 hi = (u32)(tid >> 32);
    if (hi != 0x00040000 && hi != 0x00040002) { lg(" skip(not a game)"); goto log; }
    if (R_FAILED(font_block_open())) goto log;
    int region = g_hw ? block_region((volatile u32 *)g_hw) : cfg_region();
    if (region < 0 || region > 6) { lg(" cfg-region?"); goto log; }
    load_settings();
    int found;
    u32 lockout = own_lockout();
    if (lockout) found = 1;
    else lockout = cached_lockout(tid, &found);
    char path[64] = "/luma/titles/";
    for (int i = 15; i >= 0; i--) path[13 + 15 - i] = "0123456789ABCDEF"[(tid >> (i * 4)) & 15];
    strcpy(path + 29, "/locale.txt");
    int ln = read_text(path);
    g_locale[0] = 0;
    if (ln > 0) {
        int k = 0;
        for (; k < ln && k < (int)sizeof g_locale - 1 && g_text[k] != '\r' && g_text[k] != '\n'; k++) g_locale[k] = g_text[k];
        g_locale[k] = 0;
    }
    fontrule_input in = {region, tid, lockout, g_locale[0] ? g_locale : NULL, &g_user, g_active, g_nactive};
    fontrule_decision d = fontrule_decide_ex(&in);
    const char *console = fontid_family_name(fontrule_family_of_region(region));
    lg(" region "), lgdec((u32)region), lg(found ? " smdh " : " smdh? "), lghex(lockout, 8);
    if (g_locale[0]) lg(" locale "), lg(g_locale);
    lg(" -> "), lg(d.font), lg(" ("), lg(d.reason), lg(d.preset ? "/" : ""), lg(d.preset ? d.preset : ""), lg(")");
    /* With Luma's events the console's own font is back whenever HOME shows, so the game can have the complete font of its
     * region. Without them (home_swap=0, Azahar), or if that font is not on the SD, take one that has the console's script
     * too. Such a font has no room for all: std+kr lacks 2,231 rare kanji, kr+tw 7,887 characters (tests/region_matrix.py). */
    const char *font = d.font;
    char safe[FONTID_MAX];
    font_family fam = fontrule_family_of_region(region);
    int whole = 0;
    if (g_hw && g_user.home_swap && strcmp(d.font, console)) {
        Handle t;
        u32 sz;
        if (open_font(d.font, &t, &sz) == 0) FSFILE_Close(t), whole = 1;
    }
    if (g_user.home_safe && !whole && fontid_home_safe(d.font, fam, safe, sizeof safe) == 1) {
        Handle t;
        u32 sz;
        if (open_font(safe, &t, &sz) == 0 ||
            (fontid_home_safe_alt(d.font, fam, safe, sizeof safe) == 1 && open_font(safe, &t, &sz) == 0))
            FSFILE_Close(t), font = safe, lg(" home-safe "), lg(safe);
        else lg(" (home-safe font missing; HOME may lack the console script after exit)");
    }
    /* a font in the console font's own layout, if the SD has it: "unified" for every game, else two views */
    char own[FONTID_MAX] = "";
    if (g_user.unified || (strcmp(d.font, console) && !strchr(d.font, '+'))) {
        Handle t;
        u32 sz;
        strcpy(own, console);
        strcat(own, g_user.unified ? "=" : "@");
        strcat(own, g_user.unified ? fontid_family_name(FONT_KR) : d.font);
        if (open_font(own, &t, &sz) == 0) FSFILE_Close(t), font = own, lg(" in-place "), lg(own);
        else if (g_user.unified) lg(" (no unified font for this console)");
    }
    /* A US/European game right after a Korean one: the two-view font still has every character such a game uses (only rare
     * kanji are missing), so nothing needs writing. Japanese and region-free games get the console's own font back. */
    int treg = fontrule_title_region(region, lockout, g_locale[0] ? g_locale : NULL);
    if (!strcmp(font, console) && treg >= 1 && treg <= 3 && block_in_place()) {
        show_view(0);
        lg(" (kept)");
        goto done;
    }
    apply(font, console);
    if (in_place(g_now)) {
        if (g_user.unified) goto done; /* written once per boot, never changed: nothing to do on HOME or exit */
        show_view(1);
    }
    /* Also for a font that has the console's characters: HOME keeps text it has already laid out as positions in the glyph
     * sheets, so any other font shows wrong letters there (New 3DS). */
    if (events_start(font, console, g_user.home_swap)) { write_log(); return; }
done:
    if (g_mem) svcCloseHandle(g_mem);
log:
    write_log();
out:
    if (g_fs) svcCloseHandle(g_fs);
    svcCloseHandle(g_srv);
}

#ifndef FSWP_HOST_TEST
/* Luma3DS (pluginLoader.s) calls this with the stack only 4-byte aligned; the compiler expects 8. */
static void __attribute__((used)) run_aligned(void) { run(); }
void __attribute__((section(".text.start"), used, naked)) _start(void) {
    __asm__ volatile("push {r4, lr}\n mov r4, sp\n bic sp, sp, #7\n bl run_aligned\n mov sp, r4\n pop {r4, pc}");
}
#endif
