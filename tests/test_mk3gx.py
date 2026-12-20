"""tools/mk3gx.py 시험: 작은 가짜 ELF를 패킹해 Luma3DS rosalina(3gx.c, file_loader.c)가 읽는 방식 그대로 다시 읽는다.
인자로 .3gx 를 주면 그 파일도 같은 규칙으로 검사한다. 실행: python -I tests/test_mk3gx.py [plugin/fontswap.3gx]"""
import os
import struct
import subprocess
import sys
import tempfile

MK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools", "mk3gx.py")
LOAD, NOP = 0x07000100, 0xE320F000


def luma_read(d: bytes, homebrew: bool = False) -> dict:
    assert d[:8] == b"3GX$0002", "Check_3gx_Magic"
    assert len(d) % 8 == 0, "header copy is placed at block end - file size"
    a = struct.unpack_from("<8I", d, 0x10)
    flags, checksum = struct.unpack_from("<II", d, 0x30)
    code, ro, data, ncode, nro, ndata, bss, func, _, _ = struct.unpack_from("<10I", d, 0x58)
    ntargets, _ = struct.unpack_from("<II", d, 0x80)
    for n, off in zip(a[::2], a[1::2]):
        assert off >= 0x94 and off + n <= len(d) and d[off + n - 1] == 0, "text"
    assert flags >> 4 & 3 != 1, "emulator only"
    assert bool(flags >> 9 & 1) == homebrew, "homebrew flag"
    assert ntargets == 0, "all titles"
    assert flags & 1, "This plugin requires a loading function"
    words = struct.unpack_from("<32I", d + bytes(128), func)
    assert NOP in words and words[:words.index(NOP)] == (0xE12FFF1E,), "bx lr, NOP end"
    assert checksum == LOAD, "r0 (= code address) comes back unchanged"
    assert ro == code + ncode and data == ro + nro, "segments are read in one go"
    assert code + ncode + nro + ndata <= len(d), "code inside file"
    assert 0x100 + ncode + nro + ndata + bss + 0x1000 < 2 << 20, "2 MiB block"
    return {"image": d[code:code + ncode + nro + ndata], "bss": bss, "title": d[a[3]:a[3] + a[2] - 1].decode()}


def elf(image: bytes, marks: dict) -> bytes:
    names = b"\0.text\0.symtab\0.strtab\0"
    strs, syms = b"\0", bytes(16)
    for k, v in marks.items():
        syms += struct.pack("<IIIBBH", len(strs), v, 0, 0x10, 0, 1)
        strs += k.encode() + b"\0"
    o1 = 0x34
    o2 = o1 + len(image)
    o3 = o2 + len(syms)
    o4 = o3 + len(strs)
    sh = [(0,) * 10, (1, 1, 2, LOAD, o1, len(image), 0, 0, 4, 0), (7, 2, 0, 0, o2, len(syms), 3, 1, 4, 16),
          (15, 3, 0, 0, o3, len(strs), 0, 0, 1, 0), (1, 3, 0, 0, o4, len(names), 0, 0, 1, 0)]
    head = b"\x7fELF\1\1\1" + bytes(9) + struct.pack("<HHIIIIIHHHHHH", 2, 40, 1, LOAD, 0, o4 + len(names), 0, 0x34, 0, 0, 40, 5, 4)
    return head + image + syms + strs + names + b"".join(struct.pack("<10I", *s) for s in sh)


img = bytes(range(64))
marks = {"_start": LOAD, "__rodata_start": LOAD + 32, "__data_start": LOAD + 48, "__bss_start": LOAD + 64, "__bss_end": LOAD + 80}
with tempfile.TemporaryDirectory() as t:
    e, o = os.path.join(t, "a.elf"), os.path.join(t, "a.3gx")
    open(e, "wb").write(elf(img, marks))
    for hb in (False, True):
        subprocess.run([sys.executable, "-I", MK, e, o] + ["--homebrew"] * hb, check=True, stdout=subprocess.DEVNULL)
        r = luma_read(open(o, "rb").read(), hb)
        assert r["image"] == img and r["bss"] == 16 and r["title"] == "FontSwap auto"
for p in sys.argv[1:]:
    print(p, "ok", luma_read(open(p, "rb").read())["title"])
print("test_mk3gx: ok")
