"""Build single / merged 3DS shared fonts from the user's own console fonts, with a coverage report.

  python -I tools/fontbuild.py --inputs <dir> --out <dir> [--preset ID ...] [--limit BYTES] [--cell auto|keep]
                               [--layout base|best] [--lz] [--preview]

Inputs: a folder with the four shared-font titles from the user's console - unencrypted NCCH contents
(0004009B000140x2, e.g. Azahar NAND or GodMode9-decrypted), or cbf_*.bcfnt / cbf_*.bcfnt.lz files.
Presets (ID): std kr cn tw | kr+std std+kr kr+cn kr+tw all | kr+ext std+ext cn+ext tw+ext, or any
"a+b[+c...][+ext]" spec. The first font is the base: its glyphs, widths and metrics are kept as they are and
only missing characters are filled from the next fonts. Every multi-language font (and "+ext") is also
filled with the Latin/European/Cyrillic/Greek/symbol/icon characters any other console font has.
Outputs <out>/<id>.bcfnt (+ .bcfnt.lz with --lz), report.md, report.json, missing/<id>.txt, preview/<id>.png.
Fonts are written outside the repository (outputs are console-derived data; never commit them).
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
import zlib
from operator import itemgetter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cfnt  # noqa: E402
from cfnt import Font, Glyph  # noqa: E402

LANGS = {"std": "cbf_std", "cn": "cbf_zh-Hans-CN", "kr": "cbf_ko-Hang-KR", "tw": "cbf_zh-Hant-TW"}
TITLE = {"std": "00014002", "cn": "00014102", "kr": "00014202", "tw": "00014302"}
EXT_ORDER = ["std", "cn", "tw", "kr"]
PRESETS = ["std", "kr", "cn", "tw", "kr+std", "std+kr", "kr+cn", "kr+tw", "all",
           "kr+ext", "std+ext", "cn+ext", "tw+ext"]
ALIAS = {"all": "kr+std+cn+tw"}
# Shared font memory block in Citra/Azahar's APT (0x332000) minus its 0x80-byte header. Not measured on
# hardware yet; the stock TW font (3,350,100 bytes) fits it with 300 bytes to spare.
DEFAULT_LIMIT = 0x332000 - 0x80

CATS = [  # (key, Korean label, ranges)
    ("hangul", "한글 음절", [(0xAC00, 0xD7A3)]),
    ("jamo", "한글 자모", [(0x1100, 0x11FF), (0x3130, 0x318F)]),
    ("kana", "가나", [(0x3040, 0x30FF), (0x31F0, 0x31FF), (0xFF66, 0xFF9F)]),
    ("han", "한자", [(0x3400, 0x4DBF), (0x4E00, 0x9FFF), (0xF900, 0xFAFF)]),
    ("latin", "기본 라틴", [(0x20, 0x7E)]),
    ("latinx", "라틴 확장(유럽)", [(0xA0, 0x24F), (0x1E00, 0x1EFF)]),
    ("greek", "그리스", [(0x370, 0x3FF)]),
    ("cyr", "키릴", [(0x400, 0x4FF)]),
    ("icon", "닌텐도 아이콘(PUA)", [(0xE000, 0xF8FF)]),
    ("sym", "기호·전각·기타", [(0, 0xFFFF)]),
]


def category(c: int) -> str:
    for key, _l, rs in CATS:
        if any(a <= c <= b for a, b in rs):
            return key
    return "sym"


def is_ext(c: int) -> bool:
    """Characters that '+ext' borrows from other fonts: everything except Hangul, kana and Han."""
    return category(c) not in ("hangul", "jamo", "kana", "han")


def _dbcs(codec: str, leads: range, trails: list[range]) -> list[int]:
    out = []
    for a in leads:
        for t in trails:
            for b in t:
                try:
                    s = bytes((a, b)).decode(codec)
                except UnicodeDecodeError:
                    continue
                if len(s) == 1 and category(ord(s)) == "han":
                    out.append(ord(s))
    return out


def han_levels() -> dict[str, tuple[set[int], set[int]]]:
    """Per language, (level 1, level 2) Han sets from the national standard charsets (frequency tiers)."""
    t = [range(0xA1, 0xFF)]
    b5 = [range(0x40, 0x7F), range(0xA1, 0xFF)]
    return {
        "kr": (set(_dbcs("euc_kr", range(0xCA, 0xFE), t)), set()),                    # KS X 1001 hanja
        "std": (set(_dbcs("euc_jp", range(0xB0, 0xD0), t)), set(_dbcs("euc_jp", range(0xD0, 0xF5), t))),  # JIS 1/2
        "cn": (set(_dbcs("gb2312", range(0xB0, 0xD8), t)), set(_dbcs("gb2312", range(0xD8, 0xF8), t))),   # GB2312 1/2
        "tw": (set(_dbcs("big5", range(0xA4, 0xC7), b5)), set(_dbcs("big5", range(0xC9, 0xFA), b5))),     # Big5 common/rare
    }


# ---------------- inputs ----------------
def load_inputs(folder: Path) -> dict[str, tuple[Font, int, str]]:
    import ncch_romfs
    found: dict[str, tuple[Font, int, str]] = {}
    for p in sorted(folder.rglob("*")):
        if not p.is_file():
            continue
        name = p.name.lower()
        blobs: list[tuple[str, bytes]] = []
        if name.endswith((".bcfnt", ".bcfnt.lz")):
            blobs.append((p.name, p.read_bytes()))
        elif name.endswith(".app"):
            try:
                blobs += list(ncch_romfs.romfs_files(p.read_bytes()).items())
            except ValueError:
                continue
        for fn, data in blobs:
            for lang, stem in LANGS.items():
                if fn.split("/")[-1].startswith(stem) and lang not in found:
                    raw = cfnt.lz11_decompress(data)
                    found[lang] = (Font.from_bytes(raw), len(raw), str(p))
    return found


# ---------------- glyph conversion ----------------
def scale_glyph(g: Glyph, cw: int, ch: int, base: int, r: float) -> tuple[Glyph, int, int, int]:
    """Resample a glyph by r (box filter over 4x4 sub-samples). Returns (glyph, w, h, baseline)."""
    if r == 1:
        return g, cw, ch, base
    W, H = max(1, round(cw * r)), max(1, round(ch * r))
    getters = _scale_getters(cw, ch, r, W, H)
    out = bytes((sum(v) + 8) >> 4 for v in zip(*(gt(g.bitmap) for gt in getters)))
    left, gw, chw = g.widths
    return Glyph(out, (round(left * r), max(0, round(gw * r)), max(0, round(chw * r)))), W, H, round(base * r)


_SCALE_CACHE: dict = {}


def _scale_getters(cw: int, ch: int, r: float, W: int, H: int):
    """16 item getters (one per 4x4 sub-sample) mapping a cw*ch bitmap to W*H source pixels."""
    key = (cw, ch, r)
    if key not in _SCALE_CACHE:
        gs = []
        for sy in range(4):
            for sx in range(4):
                idx = [min(ch - 1, int((y + (sy + 0.5) / 4) / r)) * cw + min(cw - 1, int((x + (sx + 0.5) / 4) / r))
                       for y in range(H) for x in range(W)]
                gs.append(itemgetter(*idx))
        _SCALE_CACHE[key] = gs
    return _SCALE_CACHE[key]


def ink_rows(bm: bytes, w: int, h: int) -> tuple[int, int] | None:
    rows = [y for y in range(h) if any(bm[y * w:(y + 1) * w])]
    return (rows[0], rows[-1]) if rows else None


def place(g: Glyph, w: int, h: int, gb: int, ocw: int, och: int, ob: int) -> tuple[Glyph, bool]:
    """Put a glyph (w*h, baseline gb) into an ocw*och cell with baseline ob. Returns (glyph, ink_cropped)."""
    out = bytearray(ocw * och)
    cropped = False
    for y in range(h):
        dy = y - gb + ob
        row = g.bitmap[y * w:(y + 1) * w]
        if not any(row):
            continue
        if not 0 <= dy < och or any(row[ocw:]):
            cropped = True
        if 0 <= dy < och:
            n = min(w, ocw)
            out[dy * ocw:dy * ocw + n] = row[:n]
    return Glyph(bytes(out), g.widths), cropped


SHEETS = [(sw, sh) for sw in (64, 128, 256) for sh in (32, 64, 128, 256, 512, 1024)]


def layouts(cw: int, ch: int) -> list[tuple[int, int, int, int]]:
    out = []
    for sw, sh in SHEETS:
        ncol, nrow = (sw - 1) // (cw + 1), (sh - 1) // (ch + 1)
        if ncol >= 1 and nrow >= 1:
            out.append((sw, sh, ncol, nrow))
    return out


def sheets_bytes(n: int, lay: tuple[int, int, int, int]) -> int:
    sw, sh, ncol, nrow = lay
    return -(-n // (ncol * nrow)) * (sw * sh // 2)


def font_size(codes: list[int], lay: tuple[int, int, int, int]) -> int:
    """Exact size of the file Font.to_bytes() writes for these codes in this layout."""
    cs = sorted(codes)
    size = 0x80 + sheets_bytes(len(cs), lay) + 8 + (8 + 3 * len(cs) + 3) // 4 * 4
    size += cfnt.cmap_size(cs)
    return size


# ---------------- build ----------------
def parse(spec: str, have: set[str]) -> tuple[list[str], bool]:
    spec = ALIAS.get(spec, spec)
    parts = spec.split("+")
    langs = [p for p in parts if p != "ext"]
    for p in langs:
        if p not in LANGS:
            raise SystemExit(f"unknown font '{p}' in '{spec}'")
        if p not in have:
            raise SystemExit(f"input font '{p}' not found")
    return langs, ("ext" in parts or len(langs) > 1)


def build(pid: str, fonts: dict[str, Font], levels, args) -> tuple[Font, dict]:
    langs, ext = parse(pid, set(fonts))
    base = fonts[langs[0]]
    union = set().union(*(f.glyphs for f in fonts.values()))
    # candidates: (code, source lang)
    chosen: dict[int, str] = {c: langs[0] for c in base.glyphs}
    for lang in langs[1:]:
        for c in fonts[lang].glyphs:
            chosen.setdefault(c, lang)
    if ext:
        for lang in [x for x in EXT_ORDER if x in fonts and x not in langs]:
            for c in fonts[lang].glyphs:
                if is_ext(c):
                    chosen.setdefault(c, lang)

    # convert added glyphs to the base font's size. A glyph that would not fit the base cell (e.g. tall
    # European capitals of STD, or TW glyphs scaled up 1.25x) is (1) for non-Han characters taken from another
    # console font whose glyph fits, else (2) if it was rescaled anyway, nudged vertically to fit; only what
    # is left makes --cell auto grow the cell (which costs room for other glyphs).
    A, B = base.base, base.ch - base.base
    conv: dict[int, tuple[Glyph, int, int, int]] = {}
    swapped, nudged = [], []
    all_src = langs + [x for x in EXT_ORDER if x in fonts and x not in langs]

    def convert(lang: str, c: int):
        src = fonts[lang]
        r = base.width / src.width
        g, w, h, gb = scale_glyph(src.glyphs[c], src.cw, src.ch, src.base, r)
        ink = ink_rows(g.bitmap, w, h)
        return (g, w, h, gb), (ink is None or (gb - ink[0] <= A and ink[1] + 1 - gb <= B)), ink, r

    for c, lang in list(chosen.items()):
        if lang == langs[0]:
            continue
        cv, ok, ink, r = convert(lang, c)
        if not ok and category(c) != "han":
            for alt in all_src:
                if alt != lang and alt != langs[0] and c in fonts[alt].glyphs:
                    cv2, ok2, _i, _r = convert(alt, c)
                    if ok2:
                        cv, ok, lang = cv2, True, alt
                        chosen[c] = alt
                        swapped.append(c)
                        break
        if not ok and r != 1 and ink[1] - ink[0] + 1 <= A + B:
            g, w, h, gb = cv
            gb = min(max(gb, ink[1] + 1 - B), ink[0] + A)
            cv = (g, w, h, gb)
            nudged.append(c)
        conv[c] = cv

    # priority tiers for trimming: 0 base, 1 non-Han, then level-1 Han per language, level-2, rest
    # (the base font's own level-2/rare Han may be trimmed too, after the other scripts: e.g. std+kr keeps all
    # Hangul and JIS level 1 kanji but drops some JIS level 2 kanji when the memory limit is reached)
    def tier(c: int) -> int:
        if c == base.alter_code or category(c) != "han":
            return 0 if chosen[c] == langs[0] else 1
        if chosen[c] == langs[0] and (c in levels[langs[0]][0] or not levels[langs[0]][0]):
            return 0
        for i, lang in enumerate(langs):
            if c in levels[lang][0]:
                return 2 + i
        for i, lang in enumerate(langs):
            if c in levels[lang][1]:
                return 2 + len(langs) + i
        return 2 + 2 * len(langs)

    order = sorted(chosen, key=lambda c: (tier(c), c))

    def geometry(codes) -> tuple[int, int, int]:
        above, below = base.base, base.ch - base.base
        if args.cell == "auto":
            for c in codes:
                if c in conv:
                    g, w, h, gb = conv[c]
                    ink = ink_rows(g.bitmap, w, h)
                    if ink:
                        above, below = max(above, gb - ink[0]), max(below, ink[1] + 1 - gb)
        return base.cw, above + below, above

    def fit(codes):
        cw, ch, ob = geometry(codes)
        cands = layouts(cw, ch)
        same = [l for l in cands if l == base.layout or (l[0], l[1]) == base.layout[:2]]
        best = min(cands, key=lambda l: (sheets_bytes(len(codes), l), l != base.layout))
        lay = same[0] if args.layout == "base" and same else best
        size = font_size(codes, lay)
        if size > args.limit and lay != best:
            lay, size = best, font_size(codes, best)
        return (cw, ch, ob, lay), size

    n = len(order)
    geo, size = fit(order)
    if size > args.limit:  # binary search the longest prefix that fits
        lo, hi = sum(1 for c in order if tier(c) == 0), n
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if fit(order[:mid])[1] <= args.limit:
                lo = mid
            else:
                hi = mid - 1
        n = lo
        geo, size = fit(order[:n])
    keep, dropped = order[:n], order[n:]
    ocw, och, ob, lay = geo

    out = Font(font_type=base.font_type, linefeed=base.linefeed, alter_code=base.alter_code,
               default_widths=base.default_widths, encoding=base.encoding, height=base.height,
               width=base.width, ascent=base.ascent, cw=ocw, ch=och, base=ob, layout=lay)
    cropped = []
    for c in keep:
        if c in conv:
            g, w, h, gb = conv[c]
        else:
            g, w, h, gb = base.glyphs[c], base.cw, base.ch, base.base
        out.glyphs[c], cut = place(g, w, h, gb, ocw, och, ob)
        if cut:
            cropped.append(c)
    out.maxw = max(base.maxw, max(g.widths[1] for g in out.glyphs.values()))

    have = set(out.glyphs)
    info = {
        "id": pid, "fonts": langs, "ext": ext, "base": langs[0],
        "cell": [ocw, och], "baseline": ob, "base_cell": [base.cw, base.ch], "base_baseline": base.base,
        "layout": list(lay), "glyphs": len(have), "est_size": size,
        "by_category": {k: sum(1 for c in have if category(c) == k) for k, _l, _r in CATS},
        "by_source": {lang: sum(1 for c in keep if chosen[c] == lang) for lang in LANGS if any(chosen[c] == lang for c in keep)},
        "scaled": sum(1 for c in keep if c in conv and fonts[chosen[c]].width != base.width),
        "cropped": [f"U+{c:04X}" for c in cropped],
        "swapped_source": [f"U+{c:04X}" for c in swapped if c in have],
        "nudged": len([c for c in nudged if c in have]),
        "dropped": [f"U+{c:04X}" for c in dropped],
        "dropped_by_category": {k: sum(1 for c in dropped if category(c) == k) for k, _l, _r in CATS},
        "missing_vs_union": {k: sum(1 for c in union - have if category(c) == k) for k, _l, _r in CATS},
        "missing_codes": sorted(union - have),
    }
    return out, info


# ---------------- preview ----------------
SAMPLE = ["한국어 다람쥐 헌 쳇바퀴에 타고파", "日本語 ひらがな カタカナ 漢字表示", "简体中文 汉字 显示 测试",
          "繁體中文 漢字 顯示 測試", "Àéîõü ÇÑßØÆ «€£¥» Ÿ", "Привет мир Ωμέγα αβγ", "★♪→←↑↓①②③ "]


def preview(font: Font, path: Path, scale: int = 1) -> None:
    lines = SAMPLE
    lh = font.linefeed
    W, H = 8 + 30 * 24, 8 + lh * len(lines)
    img = [bytearray([255] * W) for _ in range(H)]
    for li, text in enumerate(lines):
        x, y0 = 4, 4 + li * lh + font.ascent - font.base
        for ch in text:
            g = font.glyphs.get(ord(ch)) or font.glyphs[font.alter_code]
            left, gw, cw = g.widths
            for yy in range(font.ch):
                for xx in range(font.cw):
                    v = g.bitmap[yy * font.cw + xx]
                    px, py = x + left + xx, y0 + yy
                    if v and 0 <= px < W and 0 <= py < H:
                        img[py][px] = min(img[py][px], 255 - v * 17)
            x += cw
    raw = b"".join(b"\0" + bytes(r) for r in img)

    def chunk(t: bytes, d: bytes) -> bytes:
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 0, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


# ---------------- report ----------------
def report_md(inputs, results, limit) -> str:
    L = ["# 통합 글꼴 빌드 보고서", "",
         f"메모리 한도: {limit:,} B (Azahar/Citra 공유 글꼴 영역 0x332000 − 헤더 0x80, **실기 미측정**).", "",
         "## 입력(사용자 본체 순정 글꼴)", "",
         "| ID | 타이틀 | 글자 | 셀 | 기준선 | 시트 | 크기 |", "|---|---|---|---|---|---|---|"]
    for lang, (f, sz, _p) in inputs.items():
        L.append(f"| {lang} | 0004009B{TITLE[lang]} | {len(f.glyphs):,} | {f.cw}×{f.ch} | {f.base} | "
                 f"{f.layout[0]}×{f.layout[1]} ({f.layout[2]}×{f.layout[3]}) | {sz:,} |")
    union = set().union(*(f.glyphs for f, _s, _p in inputs.values()))
    L += ["", f"4종 합집합: **{len(union):,}자**", ""]
    hdr = "| 글꼴 | 크기(B) | 한도 대비 | 글자 | " + " | ".join(l for _k, l, _r in CATS) + " | 빠짐(합집합 대비) | 잘라낸 글자 |"
    L += ["## 결과 요약", "", hdr, "|" + "---|" * (len(CATS) + 6)]
    for info in results:
        miss = sum(info["missing_vs_union"].values())
        L.append(f"| `{info['id']}` | {info['size']:,} | {info['size'] * 100 / limit:.1f}% | {info['glyphs']:,} | "
                 + " | ".join(f"{info['by_category'][k]:,}" for k, _l, _r in CATS)
                 + f" | {miss:,} | {len(info['dropped']):,} |")
    L += ["", "## 글꼴별 상세", ""]
    for info in results:
        L.append(f"### `{info['id']}` = {' → '.join(info['fonts'])}{' + ext' if info['ext'] else ''}")
        L.append(f"- 셀 {info['cell'][0]}×{info['cell'][1]} 기준선 {info['baseline']} (기준 글꼴 {info['base_cell'][0]}×"
                 f"{info['base_cell'][1]} 기준선 {info['base_baseline']}), 시트 {info['layout'][0]}×{info['layout'][1]}")
        L.append("- 출처별 글자: " + ", ".join(f"{k} {v:,}" for k, v in info["by_source"].items()))
        if info["scaled"]:
            L.append(f"- 크기 비율 조정한 글자(기준 글꼴과 공칭 크기가 다른 TW↔24px 글꼴): {info['scaled']:,}")
        if info["swapped_source"]:
            L.append(f"- 기준 셀에 안 맞아 다른 순정 글꼴 자형으로 바꾼 비한자 글자: {len(info['swapped_source'])} — {' '.join(info['swapped_source'][:30])}")
        if info["nudged"]:
            L.append(f"- 비율 조정 후 셀에 맞게 위아래 위치를 1~2px 보정한 글자: {info['nudged']:,}")
        if info["cropped"]:
            L.append(f"- 셀 밖으로 잉크가 잘린 글자: {len(info['cropped'])} — {' '.join(info['cropped'][:40])}")
        miss = {k: v for k, v in info["missing_vs_union"].items() if v}
        if miss:
            L.append("- 합집합 대비 빠진 글자: " + ", ".join(f"{dict((k, l) for k, l, _r in CATS)[k]} {v:,}" for k, v in miss.items())
                     + f" (목록 `missing/{info['id'].replace('+', '_')}.txt`)")
        if info["dropped"]:
            dd = {k: v for k, v in info["dropped_by_category"].items() if v}
            L.append(f"- **메모리 한도로 잘라낸 글자 {len(info['dropped']):,}자**: "
                     + ", ".join(f"{dict((k, l) for k, l, _r in CATS)[k]} {v:,}" for k, v in dd.items())
                     + " (자르는 순서: 기준 글꼴 전부 → 한자 외 문자 → 각 언어 1수준 한자(KS X 1001·JIS 1수준·GB2312 1급·Big5 상용) → 2수준 → 나머지)")
        L.append("")
    return "\n".join(L)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--inputs", required=True, type=Path)
    ap.add_argument("--out", required=True, type=Path)
    ap.add_argument("--preset", nargs="*", default=None, help="IDs to build (default: all presets)")
    ap.add_argument("--limit", type=lambda s: int(s, 0), default=DEFAULT_LIMIT)
    ap.add_argument("--cell", choices=["auto", "keep"], default="auto",
                    help="auto: grow the cell height when added glyphs need it; keep: base cell, crop ink")
    ap.add_argument("--layout", choices=["base", "best"], default="base")
    ap.add_argument("--lz", action="store_true", help="also write LZ11-compressed .bcfnt.lz (slow)")
    ap.add_argument("--preview", action="store_true", help="write preview/<id>.png")
    args = ap.parse_args()

    inputs = load_inputs(args.inputs)
    if not inputs:
        raise SystemExit("no shared fonts found in --inputs")
    fonts = {k: v[0] for k, v in inputs.items()}
    levels = han_levels()
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "missing").mkdir(exist_ok=True)
    results = []
    for pid in args.preset or PRESETS:
        langs, ext = parse(pid, set(fonts))
        fname = pid.replace("+", "_")
        if len(langs) == 1 and not ext:
            out, info = fonts[langs[0]], build(pid, fonts, levels, args)[1]
            data = cfnt.lz11_decompress(Path(inputs[langs[0]][2]).read_bytes()) \
                if inputs[langs[0]][2].endswith((".bcfnt", ".lz")) else out.to_bytes()
        else:
            out, info = build(pid, fonts, levels, args)
            data = out.to_bytes()
            assert len(data) == info["est_size"], (len(data), info["est_size"])
            check = Font.from_bytes(data)
            assert set(check.glyphs) == set(out.glyphs) and all(check.glyphs[c] == out.glyphs[c] for c in out.glyphs)
        info["size"] = len(data)
        info["over_limit"] = len(data) > args.limit
        (args.out / f"{fname}.bcfnt").write_bytes(data)
        if args.lz:
            (args.out / f"{fname}.bcfnt.lz").write_bytes(cfnt.lz11_compress(data))
        (args.out / "missing" / f"{fname}.txt").write_text(
            "\n".join(f"U+{c:04X}\t{chr(c)}\t{category(c)}" for c in info.pop("missing_codes")) + "\n", encoding="utf-8")
        if args.preview:
            (args.out / "preview").mkdir(exist_ok=True)
            preview(out, args.out / "preview" / f"{fname}.png")
        results.append(info)
        print(f"{pid:10s} {info['glyphs']:6,d} glyphs {len(data):10,d} B  cell {info['cell'][0]}x{info['cell'][1]}"
              f"  dropped {len(info['dropped']):,}{'  OVER LIMIT' if info['over_limit'] else ''}")
    (args.out / "report.json").write_text(json.dumps(results, ensure_ascii=False, indent=1), encoding="utf-8")
    (args.out / "report.md").write_text(report_md(inputs, results, args.limit), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
