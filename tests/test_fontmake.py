"""app/source/fontmake.c (the console's font maker) against its reference tools/inplace.py, byte for byte, on made-up fonts.

  python -I tests/test_fontmake.py build/fontmake_cli [std.bcfnt kr.bcfnt]   (two real fonts are optional and never shipped)
"""
import random
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "tools"))
import cfnt  # noqa: E402
import inplace  # noqa: E402


def synth(rnd, codes, cw, ch, base, layout, twin=None):
    f = cfnt.Font(cw=cw, ch=ch, base=base, layout=layout, alter_code=codes[0])
    for c in codes:
        f.glyphs[c] = cfnt.Glyph(bytes(rnd.randrange(16) for _ in range(cw * ch)), (rnd.randrange(-2, 3), rnd.randrange(cw), rnd.randrange(cw + 1)))
    for c in rnd.sample(sorted(twin.glyphs), len(twin.glyphs) // 3) if twin else []:
        if c in f.glyphs:
            f.glyphs[c] = twin.glyphs[c]        # the same letter in both fonts keeps its cell
    return f.to_bytes()


def main() -> int:
    exe, cases, fails = str(Path(sys.argv[1]).resolve()), [], 0
    for seed in range(8):
        rnd = random.Random(seed)
        latin, kana = list(range(0x20, 0x7F)), list(range(0x3041, 0x3097))
        han = rnd.sample(range(0x4E00, 0x9FB0), 500 + 100 * seed)
        std = sorted(set(latin + kana + han + list(range(0x410, 0x450)) + [0xE000, 0xE001]))
        kr = sorted(set(latin + kana[::2] + rnd.sample(han, 40) + rnd.sample(range(0xAC00, 0xD7A4), 300 + 30 * seed) + [0xE000]))
        lay = [(128, 256, 5, 9), (256, 128, 10, 4), (64, 64, 2, 2)][seed % 3]
        s = synth(rnd, std, 24, 26, 21, lay)
        kw, kh, kb = (24, 26, 21) if seed % 2 else (21, 24, 20)
        cases.append((f"made-up {seed}", s, synth(rnd, kr, kw, kh, kb, (128, 256, 5, 9), cfnt.Font.from_bytes(s) if seed % 2 else None)))
    if len(sys.argv) > 3:
        cases.append(("real", Path(sys.argv[2]).read_bytes(), Path(sys.argv[3]).read_bytes()))
    with tempfile.TemporaryDirectory() as t:
        s, k, d, u = (Path(t) / n for n in ("s", "k", "d", "u"))
        for name, std, kr in cases:
            s.write_bytes(std), k.write_bytes(kr)
            r = subprocess.run([exe, str(s), str(k), str(d), str(u), "60"], capture_output=True, text=True)
            ok = r.returncode == 0
            for f, dual in ((d, True), (u, False)):
                want, rep = inplace.build(std, kr, dual)
                ok = ok and f.read_bytes() == want
            fails += not ok
            print("ok  " if ok else "FAIL", name, rep["new_cells"], "new letters", r.stdout.strip().splitlines()[-1:] if ok else (r.returncode, r.stdout[-300:]))
    print("test_fontmake:", "FAIL" if fails else "ok")
    return bool(fails)


if __name__ == "__main__":
    sys.exit(main())
