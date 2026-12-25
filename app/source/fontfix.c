/* See fontfix.h. The download is the one of 3ds-kor-feature-unlock (source/install.c), which has run on a real console. */
#include "fontfix.h"
#include "fixlib.h"
#include <arpa/inet.h>
#include <errno.h>
#include <malloc.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#if __has_include("fontswap_3gx_bin.h") /* made by the Makefile when ../plugin/fontswap.3gx is there */
#include "fontswap_3gx_bin.h"
#define HAVE_PLUGIN 1
#endif

/* ---------------------------------------------------------------- fonts */
int fix_file_ok(const char *path) {
    u8 h[16];
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int ok = fread(h, 1, sizeof h, f) == sizeof h && !fseek(f, 0, SEEK_END);
    long n = ok ? ftell(f) : -1;
    fclose(f);
    return n > 0 && fx_cfnt_ok(h, (size_t)n);
}

/* a font on the SD Card that is still packed */
static u8 *load_lz(const char *path, u32 cap, u32 *size) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    u8 *b = n > 0x80 && n < 0x1000000 ? malloc((size_t)n) : NULL, *u = NULL;
    size_t m = 0;
    if (b && fread(b, 1, (size_t)n, f) == (size_t)n) u = fx_lz11(b, (size_t)n, &m);
    fclose(f), free(b);
    if (u && m < cap) {
        u8 *big = realloc(u, cap);
        if (!big) free(u);
        u = big;
    }
    *size = (u32)m;
    return u;
}

int fix_load(font_family f, font_family own, u32 cap, u8 **out, u32 *size, u32 *code) {
    static const char *const BASE[FONT_COUNT] = {"cbf_std", "cbf_zh-Hans-CN", "cbf_ko-Hang-KR", "cbf_zh-Hant-TW"};
    char p[120];
    int why = sfont_stock(f, cap, out, size, code);
    if (!why && fx_cfnt_ok(*out, *size)) return FE_OK;
    free(*out), *out = NULL;
    if (why == FE_MEM) return why;
    if (!why) why = FE_READ; /* unpacked, but no font */
    for (int i = 0; i < 3; i++) {
        if (i == 0) snprintf(p, sizeof p, FS_FONTS "/%s.bcfnt", fontid_family_name(f));
        if (i == 1) snprintf(p, sizeof p, "sdmc:/3ds/ukbd/cache/%s.bcfnt", BASE[f]);                                                 /* Multilingual Keyboard */
        if (i == 2) snprintf(p, sizeof p, "sdmc:/3ds/kor-feature-unlock/source/%016llX/%s.bcfnt.lz", fontrule_archive_tid(f), BASE[f]); /* its GodMode9 copy */
        u8 *b = i < 2 ? sfont_load_file_cap(p, cap, size) : load_lz(p, cap, size);
        if (b && *size > 0x80 && fx_cfnt_ok(b, *size)) {
            slog("font %s: from %s (console: %d, %08lX)", fontid_family_name(f), p, why, *code);
            *out = b;
            return FE_OK;
        }
        free(b);
    }
    if (f == own && (*out = sfont_load_shared(f, cap, size))) {
        slog("font %s: from memory (console: %d, %08lX)", fontid_family_name(f), why, *code);
        return FE_OK;
    }
    return why;
}

/* ---------------------------------------------------------------- the missing title */
int fix_absent(font_family f) {
    u32 n = 0, got = 0;
    int there = 0;
    if (R_FAILED(AM_GetTitleCount(MEDIATYPE_NAND, &n)) || !n) return 0; /* cannot tell: then nothing is installed */
    u64 *t = malloc(n * sizeof *t);
    int ok = t && R_SUCCEEDED(AM_GetTitleList(&got, MEDIATYPE_NAND, n, t)) && got == n;
    for (u32 i = 0; ok && i < got; i++) there |= t[i] == fontrule_archive_tid(f);
    free(t);
    return ok && !there;
}

/* The app speaks HTTP itself: Nimbus patches the system's HTTP service to send every *.nintendowifi.net address to Pretendo,
 * which has no copy of the update server. */
#define HOST "nus.cdn.c.shop.nintendowifi.net"
#define CDN "/ccs/download/"
#define CHUNK 0x10000
#define WAIT 20000 /* ms without data before a download is given up */
#define SOC_SIZE 0x100000

/* the title lists are pinned by their SHA-256; the console checks the content against them when it installs */
static const struct { u16 version; u32 size; u8 sha[32]; } NEED[FONT_COUNT] = {
    [FONT_STD] = {0, 1466880, {0x9e, 0x43, 0x87, 0x98, 0x20, 0x33, 0x8e, 0xae, 0x39, 0x3f, 0xa6, 0x23, 0x1d, 0x33, 0xac, 0x8d, 0xdd, 0xfe, 0xfd, 0x85, 0x7c, 0xb0, 0xf8, 0x0a, 0x20, 0x0a, 0x9c, 0xd4, 0x0e, 0x6e, 0xf9, 0x30}},
    [FONT_CN] = {1024, 1540608, {0x9b, 0x7c, 0x6b, 0x18, 0xce, 0x58, 0x4f, 0xc0, 0x30, 0xe5, 0x2d, 0xce, 0xb1, 0x63, 0x2f, 0xcc, 0xa6, 0x03, 0x6b, 0x18, 0xe9, 0x32, 0x39, 0xee, 0xcd, 0x42, 0xc8, 0xcb, 0x32, 0x4c, 0x73, 0x4e}},
    [FONT_KR] = {1024, 545280, {0x02, 0x47, 0x22, 0x39, 0x2f, 0x74, 0x72, 0xe1, 0xde, 0x9f, 0x00, 0xe9, 0xfc, 0x6a, 0xff, 0x12, 0xc4, 0xdb, 0x8a, 0x10, 0x62, 0xc6, 0x7e, 0x26, 0x95, 0xc6, 0xd8, 0xef, 0x9c, 0x45, 0x8e, 0x01}},
    [FONT_TW] = {1024, 1856000, {0xe8, 0x0c, 0x51, 0x55, 0xe1, 0x05, 0xdc, 0x09, 0x7b, 0xcb, 0x68, 0x20, 0x54, 0x17, 0xea, 0x31, 0xa1, 0x70, 0x4f, 0xd2, 0x79, 0x25, 0x2d, 0xff, 0x03, 0xe8, 0x09, 0xfc, 0xa1, 0xf8, 0xe9, 0x54}},
};

/* one download: into buf (cap bytes), or with a sink to that install at pos in whole CHUNKs (a real console takes the
 * encrypted content only in aligned pieces) */
typedef struct { u8 *buf; u32 cap, total, want, fill; Handle sink; u64 pos; } dl;
static struct in_addr g_ip;
static int g_resolved;
static void (*g_step)(int);

static Result flush(dl *d) {
    u32 w = 0;
    if (!d->fill) return 0;
    Result r = FSFILE_Write(d->sink, &w, d->pos, d->buf, d->fill, 0);
    if (R_FAILED(r)) return r;
    if (w != d->fill) return -3;
    d->pos += d->fill, d->fill = 0;
    return 0;
}

static Result take(dl *d, const u8 *p, u32 n) {
    if (n > (d->sink ? d->want : d->cap) - d->total) return -2;
    if (!d->sink) {
        if (p != d->buf + d->total) memmove(d->buf + d->total, p, n);
        d->total += n;
        return 0;
    }
    while (n) {
        u32 k = CHUNK - d->fill < n ? CHUNK - d->fill : n;
        if (p != d->buf + d->fill) memmove(d->buf + d->fill, p, k);
        d->fill += k, d->total += k, p += k, n -= k;
        if (d->fill == CHUNK) { Result r = flush(d); if (R_FAILED(r)) return r; }
    }
    static u64 last;
    if (osGetTime() - last > 200 || d->total == d->want) last = osGetTime(), g_step((int)((u64)d->total * 100 / d->want));
    return 0;
}

/* 0xE1ss0000 | errno */
static Result failed(int step, const char *path) {
    static const char *const NAME[] = {"", "dns", "socket", "connect", "send", "receive", "header"};
    int e = errno;
    slog("net: %s %s: errno %d", NAME[step], path, e);
    return (Result)(0xE1000000u | (u32)step << 16 | (e & 0xFFFF));
}
static int readable(int s) { struct pollfd p = {s, POLLIN, 0}; return poll(&p, 1, WAIT) > 0; }

/* GET HOST CDN path. Returns an error of the console, one of failed(), or -(status of the server). */
static Result fetch(const char *path, u8 *buf, u32 cap, u32 *got, Handle sink, u64 pos, u32 want) {
    static char head[0x1000];
    dl d = {buf, cap, 0, want, 0, sink, pos};
    u32 have = 0, len = 0, st = 0;
    int haslen = 0, chunked = 0, s, k;
    Result r = 0;
    char *end = NULL;
    *got = 0;
    if (!g_resolved) {
        struct hostent *h = gethostbyname(HOST);
        if (!h || h->h_addrtype != AF_INET || !h->h_addr_list[0]) { slog("net: dns failed"); return (Result)0xE1010000u; }
        memcpy(&g_ip, h->h_addr_list[0], 4), g_resolved = 1;
    }
    if ((s = socket(AF_INET, SOCK_STREAM, IPPROTO_IP)) < 0) return failed(2, path);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(80), .sin_addr = g_ip};
    if (connect(s, (struct sockaddr *)&a, sizeof a)) { r = failed(3, path); goto out; }
    k = snprintf(head, sizeof head, "GET " CDN "%s HTTP/1.1\r\nHost: " HOST "\r\nUser-Agent: CTR/P/1.0.0/r61631\r\nConnection: close\r\n\r\n", path);
    if (send(s, head, k, 0) != k) { r = failed(4, path); goto out; }
    while (!end) { /* the header */
        if (have == sizeof head - 1) { errno = 0; r = failed(6, path); goto out; }
        if (!readable(s) || (k = recv(s, head + have, sizeof head - 1 - have, 0)) <= 0) { r = failed(5, path); goto out; }
        have += k, head[have] = 0;
        end = strstr(head, "\r\n\r\n");
    }
    *end = 0;
    if (sscanf(head, "HTTP/1.%*d %lu", &st) != 1) { errno = 0; r = failed(6, path); goto out; }
    if (st != 200) { slog("net: %s: status %lu", path, st); r = -(Result)(st ? st : 1); goto out; }
    for (char *l = strstr(head, "\r\n"); l; l = strstr(l + 2, "\r\n")) {
        if (!strncasecmp(l + 2, "Content-Length:", 15)) len = strtoul(l + 17, NULL, 10), haslen = 1;
        if (!strncasecmp(l + 2, "Transfer-Encoding:", 18)) chunked = 1;
    }
    if (chunked) { errno = 0; r = failed(6, path); goto out; }
    end += 4;
    if (R_FAILED(r = take(&d, (u8 *)end, have - (u32)(end - head)))) goto out;
    while (!haslen || d.total < len) {
        u8 *to = sink ? buf + d.fill : buf + d.total;
        u32 room = sink ? CHUNK - d.fill : cap - d.total;
        if (!room) { r = -2; break; }
        if (!readable(s) || (k = recv(s, to, room, 0)) < 0) { r = failed(5, path); break; }
        if (!k) { if (haslen) errno = 0, r = failed(5, path); break; } /* closed before the end */
        if (R_FAILED(r = take(&d, to, (u32)k))) break;
    }
    if (R_SUCCEEDED(r) && sink) r = flush(&d);
out:
    closesocket(s);
    *got = d.total;
    return r;
}

/* not online yet: ask ac:u to connect with the saved settings and keep the session open while downloading */
static int g_ac;
static void online(void) {
    u32 st = 0;
    if (R_FAILED(acInit())) return;
    g_ac = 1;
    ACU_GetStatus(&st);
    if (st == 3) return;
    acuConfig cfg = {0};
    Handle ev = 0;
    Result c, w = 0;
    ACU_CreateDefaultConfig(&cfg);
    ACU_SetNetworkArea(&cfg, 2);
    ACU_SetAllowApType(&cfg, AC_AP_TYPE_SLOT1 | AC_AP_TYPE_SLOT2 | AC_AP_TYPE_SLOT3);
    ACU_SetRequestEulaVersion(&cfg);
    if (R_FAILED(svcCreateEvent(&ev, RESET_ONESHOT))) return;
    if (R_SUCCEEDED(c = ACU_ConnectAsync(&cfg, ev))) w = svcWaitSynchronization(ev, 60000000000LL);
    svcCloseHandle(ev);
    for (int i = 0; i < 50 && (R_FAILED(ACU_GetStatus(&st)) || st != 3); i++) svcSleepThread(100000000LL); /* up to 5 more seconds */
    slog("net: connect %08lX, wait %08lX, status %lu", c, w, st);
}

static fix_err install(font_family f, u8 *buf, u32 *code) {
    static u8 tmd[0x2000], cetk[0x1000], head[FX_CIA_HEAD];
    char url[80];
    u32 nt = 0, nk = 0, id = 0, n = 0, w = 0;
    u64 size = 0, tid = fontrule_archive_tid(f);
    u8 h[32];
    Handle cia;
    Result r;
    snprintf(url, sizeof url, "%016llX/tmd.%u", tid, NEED[f].version);
    if (R_FAILED(r = fetch(url, tmd, sizeof tmd, &nt, 0, 0, 0))) { *code = (u32)r; return FF_NET; }
    snprintf(url, sizeof url, "%016llX/cetk", tid);
    if (R_FAILED(r = fetch(url, cetk, sizeof cetk, &nk, 0, 0, 0))) { *code = (u32)r; return FF_NET; }
    fx_sha256(tmd, nt, h);
    size_t nh = memcmp(h, NEED[f].sha, 32) ? 0 : fx_cia_head(head, tmd, nt, cetk, nk, tid, NEED[f].version, &id, &size);
    if (!nh || size != NEED[f].size) { slog("net: %016llX: not the expected files", tid); *code = 0xE1070000u; return FF_NET; }
    if (!fix_absent(f)) { *code = 0; return FF_INSTALL; } /* never over a title that is there */
    if (R_FAILED(r = AM_StartCiaInstall(MEDIATYPE_NAND, &cia))) { *code = (u32)r; return FF_INSTALL; }
    r = FSFILE_Write(cia, &w, 0, head, nh, 0);
    if (R_FAILED(r) || w != nh) { *code = (u32)r; AM_CancelCIAInstall(cia); return FF_INSTALL; }
    snprintf(url, sizeof url, "%016llX/%08lX", tid, id);
    r = fetch(url, buf, CHUNK, &n, cia, nh, (u32)size);
    if (R_FAILED(r) || n != size) {
        slog("net: %s: %08lX, %lu bytes", url, r, n);
        *code = (u32)r;
        AM_CancelCIAInstall(cia);
        return FF_NET;
    }
    if (R_FAILED(r = AM_FinishCiaInstall(cia))) { *code = (u32)r; return FF_INSTALL; }
    return FF_OK;
}

fix_err fix_install(font_family f, void (*step)(int percent), u32 *code) {
    FS_ArchiveResource res;
    fix_err e = FF_NET;
    *code = 0;
    g_step = step;
    if (!fix_absent(f)) return FF_INSTALL;
    if (R_FAILED(FSUSER_GetArchiveResource(&res, SYSTEM_MEDIATYPE_CTR_NAND)) || (u64)res.freeClusters * res.clusterSize < NEED[f].size + 0x400000ULL) return FF_NAND;
    u8 *buf = malloc(CHUNK);
    u32 *soc = memalign(0x1000, SOC_SIZE);
    if (!buf || !soc) { free(buf), free(soc); return FF_MEM; }
    step(0);
    online();
    Result r = socInit(soc, SOC_SIZE);
    if (R_SUCCEEDED(r)) {
        for (int again = 0; again < 3; again++) { /* a weak connection: start over */
            if (again) svcSleepThread(1000000000LL), step(0);
            e = install(f, buf, code);
            if (e == FF_OK || *code == 0xE1070000u || !fix_absent(f)) break;
        }
        socExit();
    } else *code = (u32)r;
    if (g_ac) acExit(), g_ac = 0;
    g_resolved = 0;
    free(buf), free(soc);
    slog("install %016llX: %d %08lX", fontrule_archive_tid(f), e, *code);
    return e;
}

/* ---------------------------------------------------------------- the plugin and Luma3DS */
#define PLUGIN "sdmc:/luma/plugins/default.3gx"
#define LUMA_INI "sdmc:/luma/config.ini"
static const char *const FLAG[] = {"enable_game_patching", "plugin_loader_enabled"};

/* how many of the two settings are off; set = turn them on. Only the one digit in the file changes; -1 = could not write.
 * No file or no such line: left alone (another version of Luma3DS). */
static int luma(int set) {
    static char t[0x8000];
    int off = 0, bad = 0;
    FILE *f = fopen(LUMA_INI, "rb");
    if (!f) return 0;
    size_t n = fread(t, 1, sizeof t, f), at;
    fclose(f);
    for (int i = 0; i < 2; i++) {
        if (fx_ini_flag(t, n, FLAG[i], &at)) continue;
        off++;
        if (!set) continue;
        f = fopen(LUMA_INI, "r+b");
        int ok = f && !fseek(f, (long)at, SEEK_SET) && fwrite("1", 1, 1, f) == 1;
        if (f && fclose(f)) ok = 0;
        slog("luma %s: %s", FLAG[i], ok ? "turned on" : "not written");
        if (!ok) bad = 1;
    }
    return bad ? -1 : off;
}
int fix_luma_off(void) { return luma(0) > 0; }

int fix_has_plugin(void) {
#ifdef HAVE_PLUGIN
    return 1;
#else
    return 0;
#endif
}

int fix_setup(void) {
    int ok = 1;
#ifdef HAVE_PLUGIN
    struct stat st;
    if (stat(PLUGIN, &st)) { /* never over a file that is there: it may be another plugin */
        mkdir("sdmc:/luma", 0777), mkdir("sdmc:/luma/plugins", 0777);
        FILE *f = fopen(PLUGIN ".tmp", "wb");
        ok = f && fwrite(fontswap_3gx_bin, 1, fontswap_3gx_bin_size, f) == fontswap_3gx_bin_size;
        if (f && fclose(f)) ok = 0;
        if (ok && rename(PLUGIN ".tmp", PLUGIN)) ok = 0;
        if (!ok) remove(PLUGIN ".tmp");
        slog("plugin: %s", ok ? "written" : "not written");
    }
#endif
    return luma(1) >= 0 && ok;
}
