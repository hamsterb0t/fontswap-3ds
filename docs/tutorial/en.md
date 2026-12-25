# FontSwap for Nintendo 3DS

[한국어](ko.md) · **English** · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

A 3DS only has complete fonts for the letters of its own region. For example, a Korean game on an American console can show empty boxes instead of text. FontSwap switches to the right font when you start a game, and puts the console's own font back when you quit the game.

- Works automatically with every game
- Detects the region of each game, so there is nothing to set up
- Changes only the font in the working memory. Nothing is written to the console's own memory (NAND), and restarting the console brings everything back
- The font files are made on your own console from the fonts already inside it

## 1. What you need

- A console with **Luma3DS 13 or newer** (custom firmware). If you do not have it yet, follow [3ds.hacks.guide](https://3ds.hacks.guide/) first
- About 20 MB of free space on the SD Card

## 2. Copy the files

1. Download `fontswap-3ds-v1.3.zip` from the Releases page and unzip it.
2. Turn the console off and put the SD Card into your PC.
3. If the file `luma/plugins/default.3gx` already exists on the SD Card, rename it first. Only one plugin of this kind can be used at a time.
4. Copy the folders `luma` and `3ds` from the zip to the root of the SD Card. If you are asked, merge the folders.
5. Put the SD Card back. **Hold SELECT** while you turn the console on.
6. In the Luma3DS menu, turn on **Enable game patching**, then press START to save.

## 3. Turn on the plugin loader

1. Press **L + Down + SELECT** at the same time (Down on the +Control Pad). The Rosalina menu opens.
2. Set **Plugin Loader** to **[Enabled]**.
3. If your Luma3DS version has a **Save settings** entry, choose it so that Plugin Loader stays on after a restart.
4. Press B to leave the menu.

## 4. Make the font files (once)

The fonts belong to Nintendo, so they are not included in the download. The app makes the files from the fonts on your own console. No PC is needed.

1. Open the Homebrew Launcher and start **FontSwap**.
2. FontSwap makes the font files by itself. Wait until it says **Font files made**. Do not turn the power off. If a font is missing from the console, the app asks whether to install it: touch **Install**.
3. If the **Make region files** button is shown, touch it too. Games from other regions need these small files to start correctly.
4. When the top screen says **All set. Nothing else to do.**, press START to quit.

![Make font files](../images/make-en.png) ![All set. Nothing else to do.](../images/ready-en.png)

## 5. Play

Just start a game. That is all. After you install new games from other regions, open FontSwap again and touch **Make region files** if it is shown.

- **Automatic (recommended)**: each game gets a font with the letters of its own region
- **Unified font (always the same)**: one Korean and Japanese font is used all the time. Rare Japanese characters may be missing. Not tested on a real console yet, and it can be used only on Japanese, American and European consoles

## 6. Turn it off or remove it

In the Rosalina menu, set Plugin Loader to [Disabled], or delete `luma/plugins/default.3gx`. Then restart the console. You can also delete the folder `3ds/fontswap`.

## 7. If something goes wrong

**The text in the game is still missing**  
Check that Plugin Loader is [Enabled] and that FontSwap says "All set. Nothing else to do."

**A game freezes while starting**  
Open FontSwap and touch Make region files. If the game still freezes, set Plugin Loader to [Disabled] while you play that game. Also check that Enable game patching is on (to see it, hold SELECT while you turn the console on).

**"Outdated plugin loader" appears**  
Update Luma3DS to the newest version.

**Making the font files fails**  
Check that the SD Card has enough free space and is not write-protected, then try again. If a font the app needs is missing from the console, the app asks first and then installs Nintendo's original one from its update server (Wi-Fi needed). This is the only time it writes to the console's memory. A font that is there is only replaced if you choose it: when the Korean font on the console is not the original (for example a combined Korean and Japanese font), the app asks whether to **restore the original font** or **keep the current font** and make the files from that. After restoring, restart the console.

**Some menus show the wrong letters**  
Restart the console. This loads the original font again.

## 8. Tested consoles

Only these real consoles were used for testing:

| Console | System version | Luma3DS | What was tested |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Korean and American games in automatic mode |
| Older 3DS (Korea) | 11.16.0-42K | 13.5 | Making the font files with the button in the app (tested on this console only). Games were not tried on this console |
| New 3DS XL, Europe | 11.17.0-50E | 13.5 | the button Make font files works (a user's report) |

The first two rows were tested with version 1.0. Version 1.1 changed how the font files are made and what the screen says when that fails; we tried this in an emulator only. The automatic repair added in version 1.2 was only tested on a PC, not on a console.

**Nothing else has been tested on a real console.** Other regions, models and versions were only tried in an emulator or a simulation, or not at all. Back up your SD Card first, and please open an issue to tell us how it went.
