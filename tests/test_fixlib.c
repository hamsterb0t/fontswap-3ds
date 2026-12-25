/* Host tests for app/source/fixlib.c. With a folder as argument, the CIA header is also made from the update server's
 * real <TID>.tmd and <TID>.cetk (not in this repository: they are Nintendo's files). */
#include "../app/source/fixlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails, total;
#define CHECK(c) ((void)(total++, (c) ? 0 : (fails++, printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c))))

static int hex_is(const uint8_t h[32], const char *want) {
    char b[65];
    for (int i = 0; i < 32; i++) sprintf(b + 2 * i, "%02x", h[i]);
    return !strcmp(b, want);
}
static void sha(void) {
    uint8_t h[32], *m = malloc(1000000);
    fx_sha256((const uint8_t *)"", 0, h), CHECK(hex_is(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    fx_sha256((const uint8_t *)"abc", 3, h), CHECK(hex_is(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    fx_sha256((const uint8_t *)"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, h);
    CHECK(hex_is(h, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
    memset(m, 'a', 1000000), fx_sha256(m, 1000000, h);
    CHECK(hex_is(h, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
    free(m);
}

static void cfnt(void) {
    uint8_t h[16] = {'C', 'F', 'N', 'T', 0xFF, 0xFE, 0x14, 0, 0, 0, 0, 3, 0x00, 0x10, 0x01, 0x00};
    CHECK(fx_cfnt_ok(h, 0x11000));
    CHECK(!fx_cfnt_ok(h, 0x10FFF)); /* cut off */
    CHECK(fx_cfnt_ok(h, 0x11001) && !fx_cfnt_ok(h, 0)); /* longer than its header says: usable */
    h[3] = 'U';
    CHECK(!fx_cfnt_ok(h, 0x11000)); /* the pointer form of the shared memory */
}

static void lz(void) {
    static const uint8_t a[] = {0x11, 9, 0, 0, 0x10, 'a', 'b', 'c', 0x50, 2};           /* abc + 6 from 3 back */
    static const uint8_t b[] = {0x11, 0x20, 0, 0, 0x40, 'x', 0x00, 0xE0, 0x00};         /* x + 0x1F */
    static const uint8_t far_[] = {0x11, 9, 0, 0, 0x10, 'a', 'b', 'c', 0x50, 3};        /* before the start */
    size_t n = 0;
    uint8_t *o = fx_lz11(a, sizeof a, &n);
    CHECK(o && n == 9 && !memcmp(o, "abcabcabc", 9)), free(o);
    o = fx_lz11(b, sizeof b, &n);
    CHECK(o && n == 0x20 && o[0] == 'x' && o[0x1F] == 'x'), free(o);
    CHECK(!fx_lz11(far_, sizeof far_, &n));
    for (size_t k = 0; k < sizeof a; k++) { /* cut anywhere; exact-size buffers for the sanitizer */
        uint8_t *c = malloc(k ? k : 1);
        memcpy(c, a, k);
        CHECK(!fx_lz11(c, k, &n));
        free(c);
    }
    srand(1);
    for (int r = 0; r < 20000; r++) { /* rubbish */
        size_t k = 5 + (size_t)rand() % 60;
        uint8_t *c = malloc(k);
        for (size_t i = 0; i < k; i++) c[i] = (uint8_t)rand();
        c[0] = 0x11, c[2] = c[3] = 0;
        free(fx_lz11(c, k, &n)), free(c);
    }
}

static int flag(const char *t, const char *key, size_t *at) { return fx_ini_flag(t, strlen(t), key, at); }
static void ini(void) {
    static const char T[] = "; Luma3DS configuration file\r\n[boot]\r\n; enable_game_patching = 1\r\nenable_game_patching = 0\r\n"
                            "app_launch_new_3ds_cpu = 0\r\n\r\n[rosalina]\r\nplugin_loader_enabled = 1\r\nplugin_loader_enabled_x = 0";
    size_t at = 0;
    CHECK(flag(T, "enable_game_patching", &at) == 0 && !strncmp(T + at - 23, "enable_game_patching = 0\r", 25));
    CHECK(flag(T, "plugin_loader_enabled", &at) == 1);
    CHECK(flag(T, "plugin_loader_enabled_x", &at) == 0 && at == strlen(T) - 1);
    CHECK(flag(T, "plugin_loader", &at) == -1 && flag("", "a", &at) == -1);
    CHECK(flag("a=0", "a", &at) == 0 && at == 2);
    CHECK(flag("\t a\t=\t0 ; off\n", "a", &at) == 0 && at == 6);
    CHECK(flag("a = 01\n", "a", &at) == -1 && flag("a = \n", "a", &at) == -1 && flag("a = 2", "a", &at) == -1 && flag("a =", "a", &at) == -1);
    CHECK(flag("a\nb = 0", "a", &at) == -1 && flag("xa = 0", "a", &at) == -1);
}

static size_t load(const char *dir, const char *tid, const char *ext, uint8_t *b, size_t cap) {
    char p[512];
    snprintf(p, sizeof p, "%s/%s.%s", dir, tid, ext);
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    size_t n = fread(b, 1, cap, f);
    fclose(f);
    return n;
}
static uint32_t le(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t up(uint32_t v) { return (v + 63) & ~63u; }

static void cia(const char *dir) {
    static const struct { const char *tid; unsigned ver; uint32_t id, size; const char *sha; } R[] = {
        {"0004009B00014002", 0, 0, 1466880, "9e43879820338eae393fa6231d33ac8dddfefd857cb0f80a200a9cd40e6ef930"},
        {"0004009B00014102", 1024, 1, 1540608, "9b7c6b18ce584fc030e52dceb1632fcca6036b18e93239eecd42c8cb324c734e"},
        {"0004009B00014202", 1024, 1, 545280, "024722392f7472e1de9f00e9fc6aff12c4db8a1062c67e2695c6d8ef9c458e01"},
        {"0004009B00014302", 1024, 1, 1856000, "e80c5155e105dc097bcb68205417ea31a1704fd279252dff03e809fca1f8e954"},
    };
    static uint8_t t[0x2000], k[0x1000], o[FX_CIA_HEAD];
    uint32_t id;
    uint64_t size;
    memset(t, 0, sizeof t), memset(k, 0, sizeof k);
    CHECK(!fx_cia_head(o, t, 4660, k, 2640, 0, 0, &id, &size)); /* an error page of the right length */
    if (!dir) { printf("fixlib: no FIX_CDN folder, the real files were not tried\n"); return; }
    for (int i = 0; i < 4; i++) {
        size_t nt = load(dir, R[i].tid, "tmd", t, sizeof t), nk = load(dir, R[i].tid, "cetk", k, sizeof k);
        uint64_t tid = strtoull(R[i].tid, NULL, 16);
        uint8_t h[32];
        fx_sha256(t, nt, h), CHECK(hex_is(h, R[i].sha));
        size_t n = fx_cia_head(o, t, nt, k, nk, tid, R[i].ver, &id, &size);
        CHECK(n && !(n & 63) && n <= sizeof o && id == R[i].id && size == R[i].size);
        /* the parts, found again the way an installer does it: each one starts at a multiple of 64 */
        uint32_t cert = up(le(o)), tik = cert + up(le(o + 8)), tmd = tik + up(le(o + 12)), con = tmd + up(le(o + 16));
        CHECK(le(o) == 0x2020 && con == n && le(o + 24) == R[i].size && o[32] == 0x80);
        CHECK(!memcmp(o + tik, k, 0x350) && !memcmp(o + tmd, t, nt - 0x700));
        CHECK(!strcmp((char *)o + cert + 0x240, "Root") && !strcmp((char *)o + cert + 0x284, "CA00000003"));
        CHECK(!memcmp(o + cert + 0x400 + 0x140, "Root-CA00000003", 16) && !memcmp(o + cert + 0x700 + 0x140, "Root-CA00000003", 16));
        CHECK(!strcmp((char *)o + cert + 0x400 + 0x184, "XS0000000c") && !strcmp((char *)o + cert + 0x700 + 0x184, "CP0000000b"));
        CHECK(!fx_cia_head(o, t, nt, k, nk, tid + 1, R[i].ver, &id, &size) && !fx_cia_head(o, t, nt, k, nk, tid, R[i].ver + 1, &id, &size));
        CHECK(!fx_cia_head(o, t, nt - 1, k, nk, tid, R[i].ver, &id, &size) && !fx_cia_head(o, t, nt, k, nk - 1, tid, R[i].ver, &id, &size));
    }
}

int main(int argc, char **argv) {
    sha(), cfnt(), lz(), ini(), cia(argc > 1 ? argv[1] : NULL);
    printf("fixlib: %d/%d passed\n", total - fails, total);
    return fails != 0;
}
