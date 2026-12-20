"""PC tests for tools/cfnt.py and the size estimate in tools/fontbuild.py on synthetic fonts (no console data).

  python -I tests/test_cfnt.py
"""
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import cfnt  # noqa: E402
import fontbuild  # noqa: E402


def synth(codes, cw=24, ch=26, base=21, layout=(128, 1024, 5, 37), seed=1):
    rnd = random.Random(seed)
    f = cfnt.Font(cw=cw, ch=ch, base=base, layout=layout, alter_code=codes[0])
    for c in codes:
        f.glyphs[c] = cfnt.Glyph(bytes(rnd.randrange(16) for _ in range(cw * ch)),
                                 (rnd.randrange(-2, 3), rnd.randrange(cw), rnd.randrange(cw + 1)))
    return f


def main() -> int:
    fails = 0
    rnd = random.Random(7)
    cases = [
        ("dense", list(range(0x20, 0x7F)) + list(range(0xAC00, 0xAC00 + 300))),
        ("sparse", sorted(rnd.sample(range(0x4E00, 0x9FFF), 700))),
        ("mixed", sorted(set(list(range(0x3041, 0x3097)) + rnd.sample(range(0x4E00, 0x9FFF), 400) + [0xE000, 0xE001]))),
    ]
    for name, codes in cases:
        for lay, cell in (((128, 1024, 5, 37), (24, 26, 21)), ((64, 64, 3, 3), (20, 20, 14)), ((128, 32, 5, 1), (24, 30, 25))):
            f = synth(codes, *cell, layout=lay)
            data = f.to_bytes()
            g = cfnt.Font.from_bytes(data)
            ok = g.glyphs == f.glyphs and g.alter_code == f.alter_code and (g.cw, g.ch, g.base) == cell
            ok &= len(data) == fontbuild.font_size(codes, lay)
            ok &= cfnt.Font.from_bytes(cfnt.lz11_compress(data)).glyphs == f.glyphs
            print(f"{'OK ' if ok else 'FAIL'} {name:6s} layout {lay[0]}x{lay[1]} {len(codes)} glyphs {len(data)} B")
            fails += not ok
    # placement: baseline alignment between cells of different height
    g = cfnt.Glyph(bytes([0] * 24 * 4 + [15] * 24 + [0] * 24 * 25), (0, 24, 24))  # ink row 4 of a 30-row cell, base 25
    out, cut = fontbuild.place(g, 24, 30, 25, 24, 26, 21)
    ok = out.bitmap[24 * 0:24 * 1] == bytes([15] * 24) and not cut
    print(f"{'OK ' if ok else 'FAIL'} place: row 4 (base 25) -> row 0 (base 21)")
    fails += not ok
    print("all passed" if not fails else f"{fails} failed")
    return 1 if fails else 0


if __name__ == "__main__":
    raise SystemExit(main())
