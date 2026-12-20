/* plugin/source/main.c apply(): the game can be killed (HOME -> close, power) while a font is being copied into the shared
 * block. The next game's plugin must then see a damaged block and write a font again, not take the block for the
 * untouched console font. The "console" is a fake: the block is plain memory at the plugin's alias address. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#undef ALIAS
static void *map_at(size_t a, size_t n) { return VirtualAlloc((void *)a, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
#else
#include <sys/mman.h>
static void *map_at(size_t a, size_t n) {
    void *p = mmap((void *)a, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return p == MAP_FAILED ? NULL : p;
}
#endif
#include "3ds.h"
static u32 cmdbuf[64];
static int opens, reads, kill_at_read;
static jmp_buf killed;
u32 *getThreadCommandBuffer(void) { return cmdbuf; }
Result svcSendSyncRequest(Handle h) {
    (void)h;
    if (cmdbuf[0] >> 16 == 0x803) opens++, cmdbuf[3] = 7;
    cmdbuf[1] = 0;
    return 0;
}
/* a small font file: header, "glyph sheets" 0xEE.., one CWDH and two CMAP sections at the end */
enum { FILE_SIZE = 0x20000, TAB = 0x1C000 };
static u32 file[FILE_SIZE / 4];
static void make_font(void) {
    memset(file, 0xEE, sizeof file);
    memcpy(file, "CFNT", 4);
    file[0x24 / 4] = 0x3C, file[0x28 / 4] = TAB + 8, file[0x2C / 4] = TAB + 0x28, file[0x50 / 4] = 0x80;
    memset((char *)file + TAB, 0, FILE_SIZE - TAB);
    u32 *t = file + TAB / 4;
    t[1] = 0x20;                              /* CWDH size; next = 0 */
    t[9] = 0x20, t[12] = TAB + 0x48;          /* CMAP 1 -> CMAP 2 */
    t[17] = 0x20;
}
Result FSFILE_GetSize(Handle f, u64 *size) { (void)f; *size = FILE_SIZE; return 0; }
Result FSFILE_Read(Handle f, u32 *got, u64 off, void *buf, u32 size) {
    (void)f;
    if (kill_at_read && ++reads == kill_at_read) longjmp(killed, 1);
    memcpy(buf, (char *)file + off, size);
    *got = size;
    return 0;
}
/* the two Luma SVC wrappers are ARM assembly: here they just succeed */
#define naked unused
#define __asm__
#define volatile(x) return 0
#define FSWP_HOST_TEST
#include "../plugin/source/main.c"
#undef __asm__

static int fails;
#define CHECK(c) do { if (!(c)) printf("FAIL line %d: %s\n", __LINE__, #c), fails++; } while (0)

int main(void) {
    if (map_at(ALIAS, BLOCK) != (void *)(size_t)ALIAS) { puts("skip: cannot map the alias address"); return 0; }
    u8 *m = (u8 *)(size_t)ALIAS;
    g_mem = 1, g_addr = 0x18000000;

    make_font();
    span t;

    /* untouched since boot and the console font wanted: nothing to do */
    apply("kr", "kr");
    CHECK(opens == 0);

    /* killed while the game's font is being written: 1 = magic, 2 = header, 3 = tables, 4.. = sheets */
    kill_at_read = 5;
    if (!setjmp(killed)) { apply("std+kr", "kr"); CHECK(!"not killed"); }
    CHECK(m[0x80 + 0x100] == 0xEE);                        /* the block is half written ... */
    CHECK(live_tables((u32 *)(m + 0x80), g_addr + 0x80, &t) == 0); /* ... but HOME can still read its tables */

    /* next game, console font wanted: must be written again */
    kill_at_read = 0, opens = 0, g_loglen = 0;
    apply("kr", "kr");
    CHECK(opens > 0);
    CHECK(!strcmp(g_now, "kr"));
    CHECK(live_tables((u32 *)(m + 0x80), g_addr + 0x80, &t) == 0 && t.lo == TAB && t.hi == TAB + 0x60);

    /* same tables' place as the font in use: they must travel through the sheets, and end in their own place */
    apply("std+kr", "kr");
    CHECK(!strcmp(g_now, "std+kr"));
    CHECK(live_tables((u32 *)(m + 0x80), g_addr + 0x80, &t) == 0 && t.lo == TAB);
    CHECK(!memcmp(m + 0x80 + 0x80, (char *)file + 0x80, TAB - 0x80));

    /* a file with an impossible header: the block is not touched */
    static u8 before[FILE_SIZE + 0x80];
    memcpy(before, m, sizeof before);
    file[0x2C / 4] = FILE_SIZE + 0x100, file[0x28 / 4] = FILE_SIZE + 0x100;
    apply("kr", "kr");
    CHECK(!memcmp(before, m, sizeof before));
    CHECK(!strcmp(g_now, "std+kr"));

    /* a bad table chain, for the console font too: reported as damaged, yet HOME still has whole tables */
    make_font();
    file[(TAB + 0x30) / 4] = 0x00326D00;
    apply("kr", "kr");
    CHECK(!strcmp(g_now, "?"));
    CHECK(live_tables((u32 *)(m + 0x80), g_addr + 0x80, &t) == 0);
    make_font(), opens = 0;
    apply("kr", "kr");
    CHECK(opens > 0 && !strcmp(g_now, "kr"));
    puts(fails ? "test_plugin_apply FAILED" : "test_plugin_apply ok");
    return fails != 0;
}
