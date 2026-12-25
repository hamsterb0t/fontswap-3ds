/* Self-repair: what the app can put right by itself instead of only naming the problem.
 * - a stock font that cannot be read from the console: a copy on the SD Card or the one in memory is used
 * - a stock font title that the console does not have at all: Nintendo's own one is installed from its update server
 *   (seen on a European New 3DS without 0004009B00014202). A title that is there is not touched.
 * - a Korean font title that is not the original one (a Korean + Japanese font installed over it): replaced only if the user says so
 * - no plugin file, Luma3DS settings that are off */
#pragma once
#include "app.h"

typedef enum { FF_OK, FF_MEM, FF_NET, FF_INSTALL, FF_NAND, FF_POWER, FF_LOST } fix_err; /* why an absent font could not be installed */

int fix_file_ok(const char *path); /* 1 = a whole font file. A cut or empty one counts as missing. */
int fix_file_odd(const char *path); /* 1 = the plugin cannot use it before fontmake_plain */
/* A stock font: the console's own, otherwise a copy; own = the font this console shows. Like sfont_stock: a buffer of at least
 * cap bytes, returns FE_* and *code of the console's own font. */
int fix_load(font_family f, font_family own, u32 cap, u8 **out, u32 *size, u32 *code);

int fix_absent(font_family f); /* 1 = the console certainly lacks this title */
/* Installs one absent stock font. step(percent) draws. *code: the console's or the server's answer. */
fix_err fix_install(font_family f, void (*step)(int percent), u32 *code);

int fix_kr_replaced(void); /* 1 = the console has the Korean font title, but surely with another font in it */
/* Puts the original Korean font over the one that is there. All of it is downloaded and checked first, and the system replaces the
 * title itself: the app never deletes it. FF_OK only when the original font can be read afterwards. The font in memory stays the
 * old one until a restart. FF_LOST: the font is missing or damaged now: the console must stay on and this be called again (no download then). */
fix_err fix_restore_kr(void (*step)(int percent), u32 *code);

int fix_luma_off(void); /* 1 = a Luma3DS setting that the plugin needs is off */
int fix_has_plugin(void); /* 1 = this build carries the plugin file */
int fix_setup(void); /* writes a missing plugin file, turns the settings on. 1 = all done; a restart is needed */
