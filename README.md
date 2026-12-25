**English** · [한국어](docs/readme/ko.md) · [日本語](docs/readme/ja.md) · [简体中文](docs/readme/zh_cn.md) · [繁體中文](docs/readme/zh_tw.md) · [Français](docs/readme/fr.md) · [Deutsch](docs/readme/de.md) · [Italiano](docs/readme/it.md) · [Español](docs/readme/es.md) · [Português](docs/readme/pt.md) · [Nederlands](docs/readme/nl.md) · [Русский](docs/readme/ru.md)

# FontSwap for Nintendo 3DS

A 3DS has only the letters of its own region. Games from other regions can show empty boxes instead of text. FontSwap gives each game a font that has its letters, by itself, and puts the console's own font back afterwards.

**[Step-by-step guide](docs/tutorial/en.md)**: how to install and use it, with pictures.

| First start: touch **Make font files** | After that: nothing else to do |
|---|---|
| ![First start](docs/images/make-en.png) | ![Ready](docs/images/ready-en.png) |

Korean text with the font of an American console. This is a small test program in an emulator, not a game:

| Without FontSwap | With FontSwap |
|---|---|
| ![Without FontSwap](docs/images/without-fontswap.png) | ![With FontSwap](docs/images/with-fontswap.png) |

## What it does

- Reads the region of a game when it starts and swaps the shared font in memory
- Nothing to set up for each game. Advanced settings are there if you want them
- The font files are made **on your console**, from the fonts already inside it. No PC needed
- Nothing is written to the NAND. After a restart everything is as before. If a font the app needs is missing from the console, the app asks first and then installs Nintendo's original one from its update server (Wi-Fi needed). This is the only time it writes to the console's memory. A font that is there is only replaced if you choose it: when the Korean font on the console is not the original (for example a combined Korean and Japanese font), the app asks whether to **restore the original font** or **keep the current font** and make the files from that. After restoring, restart the console.
- App in 12 languages

## Install in short

1. You need a console with [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 or newer.
2. Download the zip from **Releases** and copy `luma` and `3ds` to the root of the SD Card.
3. Hold SELECT while turning the console on, switch on **Enable game patching** and press START.
4. Press L + Down + SELECT, set **Plugin Loader** to **[Enabled]** and choose **Save settings**.
5. Open **FontSwap** from the Homebrew Launcher. It makes the font files by itself. Then touch **Make region files** if it is shown.

If you already have another `luma/plugins/default.3gx`, rename it first. Only one can be used.

## What has been tested

| Console | System | Luma3DS | What was tested |
|---|---|---|---|
| New 3DS, USA | 11.17.0-50U | 13.3.3 | automatic mode with Korean and American games |
| Older 3DS, Korea | 11.16.0-42K | 13.5 | the button **Make font files**. The files were the same as the ones made on a PC. Games were not tried on this console |
| New 3DS XL, Europe | 11.17.0-50E | 13.5 | the button **Make font files** works (a user's report) |

The first two rows were tested with version 1.0. Version 1.1 changed how the font files are made and what the screen says when that fails; we tried this in an emulator only. The automatic repair added in version 1.2 was only tested on a PC, not on a console.

The wording on the app's screens was revised after these tests. The new wording was checked in an emulator only.

**Nothing else has been tested on a real console.** The button **Make font files** on American, Japanese, Chinese and Taiwanese consoles and the setting with one font for everything were tried in an emulator only. Games on older models and on consoles of other regions were tried by simulation only. Other versions of the system or of Luma3DS were not tried.

If you try it on another console, please open an issue and say how it went.

## No Nintendo files inside

Neither this repository nor the download contains fonts. Please do not share the font files made on your console, and do not attach them to issues.

## How it works

How the shared font of the 3DS works, how the plugin exchanges it while other programs read it, and why the HOME Menu keeps its letters.

**[Read how it works](docs/how-it-works/en.md)**

## For developers

See [docs/BUILD.md](docs/BUILD.md).

| Folder | Content |
|---|---|
| `plugin/` | the plugin that swaps the font when a game starts |
| `app/` | the FontSwap app |
| `src/`, `include/` | the rules for choosing a font (shared by both) |
| `tools/` | the same font making for a PC, plugin packer, release packer |
| `tests/` | tests that run on a PC |

## License

[MIT License](LICENSE). Libraries have their own licenses: [THIRD_PARTY.md](THIRD_PARTY.md).

This is an unofficial fan project. It is not made or supported by Nintendo. Nintendo 3DS is a trademark of Nintendo. Use it at your own risk and keep a backup.
