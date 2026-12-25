# Build

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `3ds-dev` packages, and Python 3.11 or newer.

```
make -C plugin
python -I tools/mk3gx.py plugin/build/fontswap.elf plugin/fontswap.3gx
make -C app
python -I tools/make_release.py --version 1.2
```

Build the plugin first: the app carries a copy of it, to put it back when it is missing.

The result is `dist/sd` (copy its content to the root of the SD Card) and a zip with the same content.

## How it works

See [how-it-works/en.md](how-it-works/en.md). `app/source/fontmake.c` makes the fonts on the console; `tools/inplace.py` does exactly the same on a PC.

## Tests on a PC

You need GCC, make and Python. The tests use made-up fonts only.

```
make test
```
