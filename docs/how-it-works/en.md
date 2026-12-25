# How FontSwap works

**English** · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

This page explains what FontSwap does inside the console. You do not need it to use the app. For that, see the [guide](../tutorial/en.md).

## 1. The problem

A 3DS has one **shared font**. When the console starts, a system module (NS) unpacks the font of the console's region from the console's memory (NAND) into a fixed block of RAM. The HOME Menu and nearly all games draw their text with this one copy.

There are four such fonts:

| Short name | Region | Main letters |
|---|---|---|
| `std` | Japan, USA, Europe, Australia | Latin, kana, Japanese kanji |
| `kr` | Korea | Latin, Hangul |
| `cn` | China | Latin, simplified Chinese |
| `tw` | Taiwan | Latin, traditional Chinese |

A Korean game on a US console asks for Hangul, the `std` font has none, and the game shows boxes.

FontSwap puts the right font into this block of RAM just before the game starts, and puts the console's own font back for the HOME Menu. The NAND is only read. After a restart NS fills the block again, so nothing is left of the change.

## 2. The parts

| Part | Where | What it does |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | runs at the start of every game, chooses and writes the font |
| App | `3ds/fontswap.3dsx` | makes the font files once, makes region files, holds the settings |
| Font files | `3ds/fontswap/fonts/` | made on your console from its own fonts |

The plugin uses the plugin loader of [Luma3DS](https://github.com/LumaTeam/Luma3DS). Luma3DS loads `default.3gx` into each game and runs it **before** the first instruction of the game. When the plugin is done, the game starts and finds the right font as if it had always been there.

## 3. What a font file looks like

```
header      height of a line, and where the other parts are
sheets      pictures with all letters in equal cells, 16 shades of grey
CWDH        the width of the letter in each cell
CMAP        which character is in which cell
```

To draw "A", a program looks in CMAP for the cell of "A", in CWDH for its width, and copies the cell from the sheet. In RAM the parts are joined by addresses, and the block has room for 3,350,400 bytes of font. Two complete fonts do not fit.

## 4. What happens when a game starts

1. The plugin asks Luma3DS for the title ID of the program it runs in. It goes on only for games and demos.
2. It looks for the block and checks that it really holds a font. If anything looks wrong, it writes nothing.
3. It reads the region of the console from the block itself (a number there says which of the four fonts was loaded at the start). It does not ask the system, because Luma3DS may answer with the region of the game (see section 8).
4. It reads the region of the game from the game's own icon file, which has a list of allowed regions.
5. It chooses the font. The first rule that fits is used:
   1. a font you chose for this game
   2. a preset that names this game
   3. a font you chose for the region of the game
   4. a preset for the region of the game
   5. the region in the game's region file, `locale.txt`
   6. the region in the game's icon
   7. the console's own font
6. If that font is already in the block, nothing is written. FontSwap leaves a small note (`FSWP` and the name of the font) in an unused place of the block so that it can tell.
7. Otherwise it writes the font, and the game starts.

Games that run on every region get the console's own font. What was decided is written to `3ds/fontswap/plugin.log`.

## 5. One font for two programs

The HOME Menu keeps running behind the game and uses the same block. This makes a simple exchange of fonts difficult: the HOME Menu remembers text it has already laid out as **places of cells**, not as characters. If another font is put in, the same cells hold other letters, and the HOME Menu shows wrong ones.

So for Korean games on Japanese, US and European consoles, the app makes a special font, `dual_std_kr.bcfnt`:

- It starts as an exact copy of the `std` font. Every letter that stays keeps its cell, so text the HOME Menu has laid out stays right.
- The Korean letters go into empty cells and into the cells of rare kanji. The order is fixed: first kanji outside the Japanese standard list of common ones (JIS level 1), and common ones only if that is not enough. Kana, Greek and Russian letters are shared.
- It has **two lists** (CMAP) for the same pictures. The HOME list has the `std` letters, and Hangul as well. The game list has the letters and widths of the Korean font, so the game's text has the width its makers planned.

```
                  ┌─ HOME list ─→ std letters + Hangul
one set of cells ─┤
                  └─ game list ─→ letters and widths of the Korean font
```

Switching between the HOME Menu and a game then means changing two numbers in the header, not writing 3 MB. If an American or European game follows a Korean one, the font may stay, because such games do not use the rare kanji.

For all other pairs, such as a Chinese game on a US console, the plugin writes the complete font of the game's region, and the console's own font again when the HOME Menu opens or the game ends.

**Unified font** (a setting) uses `uni_std_kr.bcfnt`. It has the `std` letters and Hangul with only one list and keeps more of the kanji. It is written once after the console starts and is then never changed.

## 6. Writing while others read

The HOME Menu can look up a letter at any moment, also in the middle of writing. If it followed a half-written address, it would crash. This really happened on a New 3DS with an early version. Now the plugin works in this order:

1. Leave the note "not finished" in the block. If the console is turned off or the game is killed now, the next run knows that it must write again.
2. Write the new tables (CWDH and CMAP) to a place nobody reads, and complete their addresses.
3. Change the header to the new tables in one go.
4. Wait 60 ms, longer than any lookup takes, before the old tables are overwritten.
5. Write the pictures. In the worst case a letter looks wrong for a moment, but nothing can crash.
6. Change the note to the name of the font.

If reading the font file fails half-way, the console's own font is put back.

**How the plugin reaches the block.** For games the block is read-only. Luma3DS opens a window to the physical memory for plugins, and the block is always at the start of the system's part of it. The plugin writes through this window. The address space of the game stays exactly as it was, which matters: with an early version that changed it, a game stopped right at its start.

## 7. Back to the console's font

Luma3DS tells the plugin when the HOME Menu opens, when the game goes on and when it ends. A small second thread waits for these messages and changes the font each time. Luma3DS works them out from the game's own calls, so the message "the game goes on" can come a little early. With the font of section 5 this does no harm. With a complete exchange the HOME Menu can show wrong letters for a moment.

## 8. Region files

Some games ask the console for its region at the start and stop if it is not their own. Luma3DS can give another answer to one game, if there is a file `luma/titles/<title ID>/locale.txt` with, for example, `KOR KO`. **Make region files** writes this file for installed games of another region. It uses the language of your console if games of that region have it. Files that are already there are never changed. Luma3DS reads them only if **Enable game patching** is on.

## 9. Why the fonts are made on your console

The fonts belong to Nintendo, so the download has none. But a console keeps fonts of other regions in its NAND as well, as ordinary system data that an app may open. A font that is not there is left out. **Make font files** unpacks them, makes the special fonts and saves everything on the SD Card. Each file gets its name only when it is complete, so a half-written file is never used. If a font the app needs is missing from the console, the app asks first and then installs Nintendo's original one from its update server (Wi-Fi needed). This is the only time it writes to the console's memory. A font that is there is only replaced if you choose it: when the Korean font on the console is not the original (for example a combined Korean and Japanese font), the app asks whether to **restore the original font** or **keep the current font** and make the files from that. After restoring, restart the console.

The same program code exists for the PC (`tools/inplace.py`). The tests compare both, and on a Korean console the files were the same, byte for byte.

## 10. Limits

- Only the shared font is exchanged. A game that brings its own font does not need it, and one that expects letters no font has cannot be helped.
- Luma3DS runs only one plugin in a game. If a game has its own in `luma/plugins/<title ID>/`, FontSwap does not run there.
- Emulators have no window to the physical memory. There the plugin maps the block in another way, and the messages about the HOME Menu do not exist.
- What was tested on a real console, and what was not, is in the [README](../../README.md#what-has-been-tested).

## Where to find it in the source code

| Subject | File |
|---|---|
| start of a game, writing, HOME Menu | `plugin/source/main.c` |
| choosing the font | `src/fontrule.c`, `src/fontrule_ex.c` |
| making the fonts | `app/source/fontmake.c`, the same for the PC in `tools/inplace.py` |
| region files | `app/source/main.c` |
