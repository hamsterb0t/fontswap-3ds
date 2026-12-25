"""본체(std) 글꼴의 칸 배치를 그대로 둔 채 한글을 넣은 글꼴 두 가지를 만든다(플러그인 전용).

  python -I tools/inplace.py --std std.bcfnt --kr kr.bcfnt --out <dir>

HOME 은 이미 배치한 글자를 글꼴 그림 안의 '칸 위치'로 기억한다. 그래서 std 글자의 칸은 하나도 옮기지 않고, 잘 안 쓰는
한자(JIS 2수준 이하부터) 칸에만 한국판 글자를 넣는다. 이렇게 하면 HOME 을 열 때 글꼴을 다시 쓸 필요가 없다.
  dual_std_kr.bcfnt  자동 전환용. 표가 두 벌: HOME 표(std 글자 + 한글), 게임 표(한국판 글자·폭 그대로 + 남은 한자·가나).
                     플러그인은 머리글의 표 주소만 바꾼다.
  uni_std_kr.bcfnt   통합 글꼴용. 표가 한 벌(std 글자 + 한글). 한자를 더 많이 남긴다. 한 번 넣고 바꾸지 않는다.

파일 = std 파일 그대로(한자 칸만 바뀜) + 새 CWDH + CMAP(HOME) + CMAP(게임). 머리글 빈자리 0x5C 에
"FSV1", 새 표 시작, HOME cwdh, HOME cmap, 게임 cwdh, 게임 cmap(파일 오프셋). 결과물은 콘솔 글꼴이므로 커밋 금지."""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cfnt  # noqa: E402
import fontbuild  # noqa: E402

EXT = 0x5C
LIMIT = fontbuild.DEFAULT_LIMIT


def read_maps(d: bytes) -> tuple[dict[int, int], dict[int, tuple[int, int, int]]]:
    """FINF 에서 시작해 cmap {글자: 칸}, cwdh {칸: 폭}."""
    cmap, widths = {}, {}
    o = struct.unpack_from("<I", d, 0x2C)[0]
    while o:
        s, e, typ, _, nx = struct.unpack_from("<4HI", d, o)
        if typ == 0:
            b = struct.unpack_from("<H", d, o + 12)[0]
            cmap.update({c: b + c - s for c in range(s, e + 1)})
        elif typ == 1:
            t = struct.unpack_from(f"<{e - s + 1}H", d, o + 12)
            cmap.update({s + i: v for i, v in enumerate(t) if v != 0xFFFF})
        else:
            n = struct.unpack_from("<H", d, o + 12)[0]
            t = struct.unpack_from(f"<{2 * n}H", d, o + 14)
            cmap.update({c: v for c, v in zip(t[::2], t[1::2]) if v != 0xFFFF})
        o = nx
    o = struct.unpack_from("<I", d, 0x28)[0]
    while o:
        s, e, nx = struct.unpack_from("<HHI", d, o)
        for i in range(s, e + 1):
            widths[i] = struct.unpack_from("<bBB", d, o + 8 + 3 * (i - s))
        o = nx
    return cmap, widths


def cmap_sections(cmap: dict[int, int], at: int) -> bytes:
    """CMAP 섹션들(연결 주소는 파일 오프셋). 칸 번호는 순서가 없어도 된다."""
    codes = sorted(cmap)
    blocks, scan = [], []
    for kind, a, b in cfnt.cmap_plan(codes):
        if kind == "scan":
            scan += codes[a:b + 1]
            continue
        first, last = codes[a], codes[b]
        if kind == "direct" and all(cmap[first + i] == cmap[first] + i for i in range(last - first + 1)):
            blocks.append(struct.pack("<4HI2H", first, last, 0, 0, 0, cmap[first], 0))
        else:
            t = [cmap.get(c, 0xFFFF) for c in range(first, last + 1)]
            body = struct.pack(f"<{len(t)}H", *t)
            blocks.append(struct.pack("<4HI", first, last, 1, 0, 0) + body + b"\0" * (-len(body) % 4))
    if scan:
        body = struct.pack("<H", len(scan)) + b"".join(struct.pack("<2H", c, cmap[c]) for c in scan)
        blocks.append(struct.pack("<4HI", 0, 0xFFFF, 2, 0, 0) + body + b"\0" * (-len(body) % 4))
    out = bytearray()
    for i, b in enumerate(blocks):
        nxt = at + len(out) + 8 + len(b) + 8 if i + 1 < len(blocks) else 0
        out += b"CMAP" + struct.pack("<I", 8 + len(b)) + b[:8] + struct.pack("<I", nxt) + b[12:]
    return bytes(out)


def rare_hangul(c: int) -> bool:
    """한글 음절이지만 KS X 1001 의 2,350자가 아님"""
    try:
        return 0xAC00 <= c <= 0xD7A3 and len(chr(c).encode("euc_kr")) != 2
    except UnicodeEncodeError:
        return True


def build(std: bytes, kr: bytes, dual: bool) -> tuple[bytes, dict]:
    f, k = cfnt.Font.from_bytes(std), cfnt.Font.from_bytes(kr)
    sw, sh, ncol, nrow = f.layout
    tglp, _cw, _cm = struct.unpack_from("<3I", std, 0x24)
    if tglp != 0x3C or struct.unpack_from("<I", std, 0x50)[0] != 0x80 or any(std[EXT:0x80]):
        raise SystemExit("std 글꼴의 머리글 배치가 예상과 다름")
    cmap, widths = read_maps(std)
    nsheets, per, ssize = struct.unpack_from("<H", std, 0x44)[0], ncol * nrow, sw * sh // 2
    cells = nsheets * per
    placed, cropped = {}, 0
    for c, g in k.glyphs.items():
        placed[c], cut = fontbuild.place(g, k.cw, k.ch, k.base, f.cw, f.ch, f.base)
        cropped += cut
    # 한국판 게임이 거의 안 쓰는 글자는 std 칸을 같이 쓴다(그만큼 한자를 덜 뺀다)
    share = {c for c in placed if c in cmap and fontbuild.category(c) in ("kana", "greek", "cyr")}
    same = {c for c, g in placed.items() if c in f.glyphs and g.bitmap == f.glyphs[c].bitmap and g.widths == widths[cmap[c]]}
    need = [c for c in sorted(placed) if c not in cmap or (dual and c not in same and c not in share)]
    lv1, _lv2 = fontbuild.han_levels()["std"]
    han = [c for c in cmap if fontbuild.category(c) == "han"]
    used = {}
    for c, i in cmap.items():
        used.setdefault(i, []).append(c)
    spare = [i for i in range(cells) if i not in used]
    # 덜 쓰는 한자부터: JIS 2수준 밖 -> 2수준 -> 1수준. 같은 칸을 두 글자가 쓰면 건드리지 않는다
    rare = sorted((c for c in han if len(used[cmap[c]]) == 1), key=lambda c: (c in lv1, cmap[c]))
    # 한글 글꼴이 순정보다 많은 글자를 가졌을 때(11,172자 전부, 한자): 1수준 한자를 빼기 전에 그 글꼴의 드문 글자를 뺀다
    room = len(spare) + sum(c not in lv1 for c in rare)
    for kind in (lambda c: fontbuild.category(c) == "han", rare_hangul):
        for c in sorted(filter(kind, need), reverse=True)[:max(0, len(need) - room)]:
            need.remove(c)
            del placed[c]
    drop = rare[:max(0, len(need) - len(spare))]
    if len(spare) + len(drop) < len(need):
        raise SystemExit("한자 칸이 모자람")
    free = sorted(spare + [cmap[c] for c in drop])[:len(need)]
    cell_of = dict(zip(need, free))
    out = bytearray(std)
    slots = cfnt._slot_index(sw, f.cw, f.ch, ncol, nrow)
    for c, i in cell_of.items():
        base = 0x80 + (i // per) * ssize
        for px, v in zip(slots[i % per], placed[c].bitmap):
            b = out[base + (px >> 1)]
            out[base + (px >> 1)] = (b & 0x0F) | v << 4 if px & 1 else (b & 0xF0) | v
        widths[i] = placed[c].widths
    gone = set(drop)
    home = {c: i for c, i in cmap.items() if c not in gone}
    home.update({c: i for c, i in cell_of.items() if c not in cmap})
    game = dict(home)
    if dual:
        game.update({c: cell_of.get(c, cmap.get(c)) for c in placed})
    out += b"\0" * (-len(out) % 4)
    lo = len(out)
    body = struct.pack("<HHI", 0, cells - 1, 0) + b"".join(struct.pack("<bBB", *widths.get(i, f.default_widths)) for i in range(cells))
    body += b"\0" * (-len(body) % 4)
    out += b"CWDH" + struct.pack("<I", 8 + len(body)) + body
    hm = len(out) + 8
    out += cmap_sections(home, len(out))
    gm = hm
    if dual:
        gm = len(out) + 8
        out += cmap_sections(game, len(out))
    struct.pack_into("<4s5I", out, EXT, b"FSV1", lo, lo + 8, hm, lo + 8, gm)
    struct.pack_into("<2I", out, 0x28, lo + 8, hm)
    struct.pack_into("<I", out, 0x0C, len(out))
    if len(out) > LIMIT:
        raise SystemExit(f"블록보다 큼 {len(out)} > {LIMIT}")
    rep = {"size": len(out), "tables": len(out) - lo, "new_cells": len(need), "same_as_std": len(same), "cropped": cropped,
           "han_kept": len(han) - len(drop), "han_lv1_dropped": sum(c in lv1 for c in drop), "home": home, "game": game, "drop": gone}
    return bytes(out), rep


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--std", required=True)
    ap.add_argument("--kr", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    std, kr = Path(a.std).read_bytes(), Path(a.kr).read_bytes()
    Path(a.out).mkdir(parents=True, exist_ok=True)
    for name, dual in (("dual_std_kr", True), ("uni_std_kr", False)):
        data, rep = build(std, kr, dual)
        (Path(a.out) / f"{name}.bcfnt").write_bytes(data)
        print(name, {k: v for k, v in rep.items() if not isinstance(v, (dict, set))})
    return 0


if __name__ == "__main__":
    sys.exit(main())
