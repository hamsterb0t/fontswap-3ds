"""app/source/fontmake.c (the console's font maker) against its reference tools/inplace.py, byte for byte, on made-up fonts.

  python -I tests/test_fontmake.py build/fontmake_cli [std.bcfnt kr.bcfnt]   (two real fonts are optional and never shipped)
"""
import random
import struct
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


BPP = {0: 32, 4: 16, 5: 16, 8: 8, 9: 8}


def recode(d: bytes, fmt: int) -> bytes:
    """The same font with its pictures in another format (value v: alpha, or all channels)."""
    ssize, n = struct.unpack_from("<IH", d, 0x40)
    px = bytearray()
    for b in d[0x80:0x80 + ssize * n]:
        for v in (b & 15, b >> 4):
            a = v * 17
            px += {0: bytes((a, 9, 8, 7)), 4: bytes((v | 0x50, 0x33)), 5: bytes((a, 0x44)), 8: bytes((a,)), 9: bytes((v | 0xA0,))}[fmt]
    grow = len(px) - ssize * n
    out = bytearray(d[:0x80]) + px + d[0x80 + ssize * n:]
    struct.pack_into("<IHH", out, 0x40, ssize * BPP[fmt] // 4, n, fmt)
    return shift(out, 0x80 + ssize * n, grow)


def shift(out: bytearray, start: int, by: int) -> bytes:
    """Offsets into the tables (now by bytes further)."""
    for head, nxt in ((0x28, 4), (0x2C, 8)):
        at = head
        while (o := struct.unpack_from("<I", out, at)[0]):
            assert o >= start
            struct.pack_into("<I", out, at, o + by)
            at = o + by + nxt
    struct.pack_into("<I", out, 0x0C, len(out))
    return bytes(out)


def reorder(d: bytes) -> bytes:
    """FINF, tables, then TGLP and pictures: the order of some font tools."""
    ssize, n = struct.unpack_from("<IH", d, 0x40)
    end = 0x80 + ssize * n
    out = bytearray(d[:0x34]) + d[end:]
    out = bytearray(shift(out, end, 0x34 - end))
    out += b"\0" * (-len(out) % 4)
    t = len(out)
    out += d[0x34:0x54] + b"\0" * 0x1C + d[0x80:end]
    struct.pack_into("<I", out, 0x24, t + 8)
    struct.pack_into("<I", out, t + 0x1C, t + 0x3C)
    struct.pack_into("<I", out, t + 4, 0x3C + ssize * n)
    struct.pack_into("<I", out, 0x0C, len(out))
    return bytes(out)


def replaced(exe: str, t: Path) -> int:
    """Korean fonts that are not the stock one."""
    fails = 0
    rnd = random.Random(99)
    latin, han = list(range(0x20, 0x7F)), [chr(b) for b in range(0x4E00, 0x9FA6)]
    lv1 = [ord(c) for c in han if len(e := c.encode("euc_jp", "ignore")) == 2 and e[0] < 0xD0]
    std = sorted(set(latin + list(range(0x3041, 0x3097)) + rnd.sample(lv1, 400) + rnd.sample(range(0x4E00, 0x9FA6), 900)))
    s = synth(rnd, std, 24, 30, 25, (128, 256, 5, 8))
    ks = [c for c in range(0xAC00, 0xD7A4) if not inplace.rare_hangul(c)]
    some = sorted(latin + rnd.sample(ks, 300) + [0x3042])
    k = synth(rnd, some, 24, 26, 21, (128, 256, 5, 9))

    def run(name, a, b, check):
        nonlocal fails
        for n, data in (("s", a), ("k", b)):
            (t / n).write_bytes(data)
        r = subprocess.run([exe] + [str(t / n) for n in ("s", "k", "d", "u")] + ["40"], capture_output=True, text=True)
        ok = r.returncode == 0 and check((t / "d").read_bytes(), (t / "u").read_bytes())
        fails += not ok
        print("ok  " if ok else "FAIL", name, "" if ok else (r.returncode, r.stdout[-300:]))

    def same_as(b):
        want = [inplace.build(s, b, dual)[0] for dual in (True, False)]
        return lambda d, u: [d, u] == want

    odd = bytearray(k)
    odd[0x1D], odd[0x30:0x33] = odd[0x1D] + 5, bytes((33, 20, 28))
    run("other line height", s, bytes(odd), same_as(k))
    for fmt in BPP:
        run(f"picture format {fmt}", s, recode(k, fmt), same_as(k))
    run("other order", s, reorder(bytes(odd)), same_as(k))
    broken = bytearray(k)
    struct.pack_into("<I", broken, struct.unpack_from("<I", k, 0x28)[0] + 4, 0x7FFFFFF0)
    run("broken end of the widths", s, bytes(broken), same_as(k))

    big = synth(rnd, sorted(set(latin + ks[:500] + list(range(0xAC00, 0xAC00 + 1500)) + list(range(0x4E00, 0x4E00 + 400)))), 24, 26, 21, (128, 256, 5, 9))
    out, rep = inplace.build(s, big, False)
    assert rep["han_lv1_dropped"] == 0 and all(c in rep["home"] for c in ks[:500])
    run("more letters than room", s, big, same_as(big))

    def letters(d, u):
        ok = True
        for got, dual in ((d, True), (u, False)):
            a, b = inplace.build(s, k, dual)[0], got
            fa, fb = inplace.read_maps(a), inplace.read_maps(b)
            n = struct.unpack_from("<IH", a, 0x40)
            ok = ok and fa == fb and a[0x34:0x54] == b[0x34:0x54] and a[0x80:0x80 + n[0] * n[1]] == b[0x80:0x80 + n[0] * n[1]] and len(b) < len(a)
        return ok
    run("std in another order", reorder(s), k, letters)

    solid = cfnt.Font(cw=36, ch=39, base=31, layout=(256, 256, 6, 6), alter_code=0x41)
    for c in (0x41, 0xAC00, 0xAC01):
        solid.glyphs[c] = cfnt.Glyph(bytes(15 for _ in range(36 * 39)), (3, 36, 37))

    def smaller(d, u):
        cmap, w = inplace.read_maps(u)
        i = cmap[0xAC00]
        per, ssize = 5 * 8, 128 * 256 // 2
        px = [u[0x80 + i // per * ssize + (q >> 1)] >> (4 if q & 1 else 0) & 15 for q in cfnt._slot_index(128, 24, 30, 5, 8)[i % per]]
        rows = [px[y * 24:y * 24 + 24] for y in range(30)]
        full = [y for y, row in enumerate(rows) if all(v == 15 for v in row)]
        return w[i] == (2, 24, 25) and len(full) >= 25 and full[0] in (4, 5) and sum(map(any, rows)) <= 27
    run("larger letters", s, solid.to_bytes(), smaller)

    for name, d, needs in (("plain", k, 0), ("plain, other order", reorder(k), 1), ("plain, other format", recode(k, 8), 0)):
        (t / "k").write_bytes(d)
        r = subprocess.run([exe, "plain", str(t / "k"), str(t / "d")], capture_output=True, text=True)
        ok = r.returncode == 0 and r.stdout.split() == ["needs", str(needs), "rc", "0", "check", "0", "again", "0"]
        got = (t / "d").read_bytes() if ok else b""
        ok = ok and got[0x34:0x38] == b"TGLP" and got[0x50:0x54] == b"\x80\0\0\0" and inplace.read_maps(got)[0] == inplace.read_maps(k)[0]
        if ok and "format" not in name:
            ok = cfnt.Font.from_bytes(got).glyphs == cfnt.Font.from_bytes(k).glyphs
        fails += not ok
        print("ok  " if ok else "FAIL", name, "" if ok else (r.returncode, r.stdout))
    return fails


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
    with tempfile.TemporaryDirectory() as t:
        fails += replaced(exe, Path(t))
    print("test_fontmake:", "FAIL" if fails else "ok")
    return bool(fails)


if __name__ == "__main__":
    sys.exit(main())
