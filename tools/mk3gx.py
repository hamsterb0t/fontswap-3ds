#!/usr/bin/env python3
"""ELF(링크 주소 0x07000100) -> Luma3DS/Azahar 플러그인 로더용 .3gx (형식 3GX$0002) 패커.

자체 구현. 형식은 Luma3DS rosalina(include/plugin/3gx.h, v13.0~v13.5 모두 같음)의 구조체 정의를 읽고 맞춤:
  magic "3GX$0002", version, reserved, infos(0x48), executable(0x28), targets, symtable -> 헤더 0x94 바이트.
  "3GX$0003"은 Azahar만 읽는다. 실기 Luma는 "Outdated plugin loader"로 거절한다(실기에서 확인).
  코드·rodata·data 를 연속으로 두고 bss 크기만 적는다.
로더는 0x07000000 에 0x100 바이트 PluginHeader 를 쓰고 그 뒤(0x07000100)에 text/rodata/data 를 차례로 둔 뒤
부트로더가 0x07000100 을 blx 로 호출한다(돌아오면 게임 시작).

부트로더는 '실행 파일 검사 함수(exe_load_func)'를 r0=코드 시작, r1=끝 으로 부르고, 돌아온 r0 를
exe_load_checksum 과 비교해 다르면 플러그인을 버린다. 여기서는 함수 = 'bx lr' 하나 -> r0 = 0x07000100 이므로
checksum = 0x07000100 으로 둔다.

사용: python -I tools/mk3gx.py plugin/build/fontswap.elf plugin/fontswap.3gx [--homebrew]
"""
import argparse
import struct
import sys

LOAD = 0x07000100
NOP = 0xE320F000
BX_LR = 0xE12FFF1E


def elf_sections(data):
    if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
        raise SystemExit("ELF32 LE 아님")
    e_shoff, = struct.unpack_from("<I", data, 0x20)
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x2E)
    secs = []
    for i in range(e_shnum):
        secs.append(struct.unpack_from("<IIIIIIIIII", data, e_shoff + i * e_shentsize))
    strtab = secs[e_shstrndx]
    out = []
    for s in secs:
        name_off, typ, flags, addr, off, size, link, info, align, entsize = s
        n = data[strtab[4] + name_off:data.index(b"\0", strtab[4] + name_off)].decode()
        out.append(dict(name=n, type=typ, flags=flags, addr=addr, off=off, size=size, link=link, entsize=entsize))
    return out


def elf_symbols(data, secs):
    syms = {}
    for s in secs:
        if s["type"] != 2:  # SHT_SYMTAB
            continue
        strs = secs[s["link"]]
        for i in range(s["size"] // 16):
            name_off, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", data, s["off"] + i * 16)
            if name_off:
                n = data[strs["off"] + name_off:data.index(b"\0", strs["off"] + name_off)].decode()
                syms[n] = value
    return syms


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("out")
    ap.add_argument("--homebrew", action="store_true", help="홈브루(3dsx)에서도 로드 허용 (Azahar 시험용)")
    ap.add_argument("--title", default="FontSwap auto")
    a = ap.parse_args()
    data = open(a.elf, "rb").read()
    secs = elf_sections(data)
    sym = elf_symbols(data, secs)
    for k in ("_start", "__rodata_start", "__data_start", "__bss_start", "__bss_end"):
        if k not in sym:
            raise SystemExit(f"링커 심볼 {k} 없음")
    if sym["_start"] & ~1 != LOAD:
        raise SystemExit(f"_start 가 0x{LOAD:08X} 이 아님: 0x{sym['_start']:08X}")
    img_end = sym["__bss_start"]
    img = bytearray(img_end - LOAD)
    for s in secs:
        if not (s["flags"] & 2) or s["size"] == 0:  # SHF_ALLOC
            continue
        if s["addr"] < LOAD or s["addr"] + s["size"] > sym["__bss_end"]:
            raise SystemExit(f"구역 {s['name']} 이 플러그인 범위 밖: 0x{s['addr']:08X}")
        if s["type"] == 8:  # NOBITS
            if s["addr"] < img_end:
                raise SystemExit(f"bss 구역 {s['name']} 이 이미지 안에 있음")
            continue
        img[s["addr"] - LOAD:s["addr"] - LOAD + s["size"]] = data[s["off"]:s["off"] + s["size"]]
    code_size = sym["__rodata_start"] - LOAD
    rodata_size = sym["__data_start"] - sym["__rodata_start"]
    data_size = sym["__bss_start"] - sym["__data_start"]
    bss_size = sym["__bss_end"] - sym["__bss_start"]

    strings = bytearray()

    def s(t):
        off = HDR + len(strings)
        b = t.encode() + b"\0"
        strings.extend(b)
        return len(b), off

    HDR = 0x94
    author = s("FontSwap")
    title = s(a.title)
    summary = s("게임 시작 시 titles.ini·프리셋 판정대로 공유 글꼴 교체")
    desc = s("sdmc:/3ds/fontswap 설정을 읽어 공유 글꼴 메모리를 교체한다.")
    while len(strings) % 4 or (HDR + len(strings) + len(img)) % 8:  # 파일 크기 8의 배수: Luma는 헤더를 (블록 끝 - 파일 크기)에 둔다
        strings.append(0)
    func_off = HDR + len(strings)
    func = struct.pack("<II", BX_LR, NOP)
    code_off = func_off + len(func)
    flags = (1 << 0)          # embedded_exe_func
    flags |= (1 << 2)         # memory_region_size = 1 (2 MiB, 가장 작음)
    flags |= (2 << 4)         # compatibility = CONSOLE_CITRA
    flags |= (1 << 7)         # swap_not_needed (HOME 진입 때 플러그인 메모리 저장 불필요)
    if a.homebrew:
        flags |= (1 << 9)     # allow_homebrew_load
    infos = struct.pack("<8I", author[0], author[1], title[0], title[1], summary[0], summary[1], desc[0], desc[1])
    infos += struct.pack("<II", flags, LOAD) + b"\0" * 32
    exe = struct.pack("<10I", code_off, code_off + code_size, code_off + code_size + rodata_size,
                      code_size, rodata_size, data_size, bss_size, func_off, 0, 0)
    hdr = b"3GX$0002" + struct.pack("<II", 1, 0) + infos + exe
    hdr += struct.pack("<II", 0, 0)        # targets: 0개 = 모든 타이틀
    hdr += struct.pack("<III", 0, 0, 0)    # symtable 없음
    assert len(hdr) == HDR, hex(len(hdr))
    out = hdr + strings + func + bytes(img)
    assert len(out) % 8 == 0
    open(a.out, "wb").write(out)
    print(f"{a.out}: {len(out)} 바이트 (code {code_size} rodata {rodata_size} data {data_size} bss {bss_size}"
          f"{', homebrew 허용' if a.homebrew else ''})")


if __name__ == "__main__":
    sys.exit(main())
