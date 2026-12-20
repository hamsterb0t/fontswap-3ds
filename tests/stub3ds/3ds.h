/* Just enough of libctru to compile plugin/source/main.c on a PC (tests/test_plugin_apply.c). 64-bit hosts: pointers
 * inside CFNT_s are 8 bytes here, so the font pointer rebasing is NOT covered, only the steps around it. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int32_t s32; typedef int64_t s64;
typedef s32 Result; typedef u32 Handle;
#define R_FAILED(r) ((r) < 0)
#define R_SUCCEEDED(r) ((r) >= 0)
typedef struct CWDH_s { u16 a, b; struct CWDH_s *next; } CWDH_s;
typedef struct CMAP_s { u16 a, b, c, d; struct CMAP_s *next; } CMAP_s;
typedef struct { u8 a[28]; u8 *sheetData; } TGLP_s;
typedef struct { u8 a[16]; TGLP_s *tglp; CWDH_s *cwdh; CMAP_s *cmap; } FINF_s;
typedef struct { u8 a[20]; FINF_s finf; } CFNT_s;
enum { ARCHIVE_SDMC = 9, PATH_EMPTY = 1, PATH_BINARY = 2, PATH_ASCII = 3 };
enum { FS_OPEN_READ = 1, FS_OPEN_WRITE = 2, FS_OPEN_CREATE = 4, FS_WRITE_FLUSH = 1 };
enum { MEMPERM_READ = 1, MEMPERM_DONTCARE = 0x10000000 };
enum { ARBITRATION_SIGNAL, ARBITRATION_WAIT_IF_LESS_THAN };
#define CUR_PROCESS_HANDLE 0xFFFF8001u
#define CUR_THREAD_HANDLE 0xFFFF8000u
#define IPC_MakeHeader(id, n, t) ((u32)(id) << 16 | (n) << 6 | (t))
#define IPC_Desc_CurProcessId() 0x20u
#define IPC_Desc_StaticBuffer(n, id) ((u32)(n) << 14 | (id) << 10 | 2)
u32 *getThreadCommandBuffer(void);
Result svcSendSyncRequest(Handle h);
Result FSFILE_Read(Handle f, u32 *got, u64 off, void *buf, u32 size);
Result FSFILE_GetSize(Handle f, u64 *size);
static inline Result FSFILE_SetSize(Handle f, u64 n) { (void)f, (void)n; return 0; }
static inline Result FSFILE_Write(Handle f, u32 *w, u64 o, const void *b, u32 n, u32 fl) { (void)f, (void)o, (void)b, (void)fl; *w = n; return 0; }
static inline Result FSFILE_Close(Handle f) { (void)f; return 0; }
static inline Result svcConnectToPort(Handle *h, const char *n) { (void)n; *h = 1; return 0; }
static inline Result svcCloseHandle(Handle h) { (void)h; return 0; }
static inline Result svcMapMemoryBlock(Handle h, u32 a, u32 p, u32 o) { (void)h, (void)a, (void)p, (void)o; return 0; }
static inline Result svcUnmapMemoryBlock(Handle h, u32 a) { (void)h, (void)a; return 0; }
static inline Result svcFlushProcessDataCache(Handle h, u32 a, u32 n) { (void)h, (void)a, (void)n; return 0; }
static inline Result svcGetProcessInfo(s64 *o, Handle h, u32 t) { (void)h, (void)t; *o = 0; return 0; }
static inline Result svcGetThreadPriority(s32 *o, Handle h) { (void)h; *o = 0x30; return 0; }
static inline Result svcCreateThread(Handle *t, void (*f)(void *), u32 a, u32 *s, s32 p, s32 c) { (void)f, (void)a, (void)s, (void)p, (void)c; *t = 1; return 0; }
static inline Result svcArbitrateAddress(Handle h, u32 a, int t, s32 v, s64 n) { (void)h, (void)a, (void)t, (void)v, (void)n; return 0; }
static inline Result svcGetSystemInfo(s64 *o, u32 t, s32 p) { (void)t, (void)p; *o = 1; return 0; } /* as an emulator */
static inline u64 svcGetSystemTick(void) { return 0; }
static inline void svcSleepThread(s64 n) { (void)n; }
static inline void svcExitThread(void) {}
static inline s32 __ldrex(s32 *a) { return *a; }
static inline int __strex(s32 *a, s32 v) { *a = v; return 0; }
