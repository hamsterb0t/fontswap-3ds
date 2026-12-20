"""BCFNT (CFNT) reader and writer for the 3DS shared system font. Python 3 standard library only.

A font is kept as {code: Glyph} with each glyph's A4 cell bitmap (values 0..15, row-major cw*ch) and its
CWDH widths, so glyphs from several fonts can be merged and written back as a new font. Only the A4 sheet
format (what all four shared fonts use) is written. Fonts are read from the user's own console; nothing
from a font is stored in the repository.
"""
from __future__ import annotations

import struct
from dataclasses import dataclass, field
from operator import itemgetter


def lz11_decompress(d: bytes) -> bytes:
    """LZ11 -> bytes (data that does not start with 0x11 is returned as is). Raises ValueError on corrupt data
    (truncated stream, or a back-reference before the start: Python's negative indexing would otherwise copy bytes
    from the end of the output and return a silently wrong font)."""
    if not d or d[0] != 0x11:
        return d
    try:
        return _lz11_decompress(d)
    except IndexError:
        raise ValueError("LZ11: truncated data") from None


def _lz11_decompress(d: bytes) -> bytes:
    n = int.from_bytes(d[1:4], "little")
    p = 4
    if n == 0:
        n = int.from_bytes(d[4:8], "little")
        p = 8
    o = bytearray()
    while len(o) < n:
        f = d[p]
        p += 1
        for i in range(8):
            if len(o) >= n:
                break
            if f & (0x80 >> i):
                b = d[p]
                t = b >> 4
                if t == 0:
                    ln = (((b & 15) << 4) | (d[p + 1] >> 4)) + 0x11
                    disp = ((d[p + 1] & 15) << 8) | d[p + 2]
                    p += 3
                elif t == 1:
                    ln = (((b & 15) << 12) | (d[p + 1] << 4) | (d[p + 2] >> 4)) + 0x111
                    disp = ((d[p + 2] & 15) << 8) | d[p + 3]
                    p += 4
                else:
                    ln = t + 1
                    disp = ((b & 15) << 8) | d[p + 1]
                    p += 2
                s = len(o) - disp - 1
                if s < 0:
                    raise ValueError(f"LZ11: back-reference before the start (output {len(o)}, distance {disp + 1})")
                for k in range(ln):
                    o.append(o[s + k])
            else:
                o.append(d[p])
                p += 1
    return bytes(o[:n])


def lz11_compress(d: bytes) -> bytes:
    """Greedy LZ11 with a 3-byte hash chain (window 4096). Output decompresses with any LZ11 decoder."""
    n = len(d)
    out = bytearray(b"\x11" + n.to_bytes(3, "little") if n < 1 << 24 else b"\x11\0\0\0" + n.to_bytes(4, "little"))
    heads: dict[bytes, list[int]] = {}
    p = 0
    while p < n:
        flag_at = len(out)
        out.append(0)
        flag = 0
        for bit in range(8):
            if p >= n:
                break
            best_len, best_disp = 0, 0
            if p + 3 <= n:
                key = d[p:p + 3]
                cand = heads.get(key)
                if cand:
                    lim = min(n - p, 0x10110)
                    for q in reversed(cand[-16:]):
                        if p - q > 0x1000:
                            break
                        ln = 3
                        while ln < lim and d[q + ln] == d[p + ln]:
                            ln += 1
                        if ln > best_len:
                            best_len, best_disp = ln, p - q
                            if ln == lim:
                                break
            if best_len >= 3:
                flag |= 0x80 >> bit
                ln, ds = best_len, best_disp - 1
                if ln <= 0x10:
                    out += bytes((((ln - 1) << 4) | (ds >> 8), ds & 0xFF))
                elif ln <= 0x110:
                    v = ln - 0x11
                    out += bytes((v >> 4, ((v & 15) << 4) | (ds >> 8), ds & 0xFF))
                else:
                    v = ln - 0x111
                    out += bytes((0x10 | (v >> 12), (v >> 4) & 0xFF, ((v & 15) << 4) | (ds >> 8), ds & 0xFF))
                step = best_len
            else:
                out.append(d[p])
                step = 1
            for k in range(p, min(p + step, n - 2)):
                heads.setdefault(d[k:k + 3], []).append(k)
            p += step
        out[flag_at] = flag
    while len(out) % 4:
        out.append(0)
    return bytes(out)


def _swz(sw: int, x: int, y: int) -> int:
    """Pixel index inside a 3DS GPU texture (8x8 tiles, Morton order inside a tile)."""
    tile = ((y >> 3) * (sw >> 3) + (x >> 3)) * 64
    return tile + ((x & 1) | (((x >> 1) & 1) << 2) | (((x >> 2) & 1) << 4)
                   | ((y & 1) << 1) | (((y >> 1) & 1) << 3) | (((y >> 2) & 1) << 5))


def _slot_index(sw: int, cw: int, ch: int, ncol: int, nrow: int) -> list[list[int]]:
    """For every cell slot of a sheet, the texture pixel indices of its cw*ch pixels (row-major)."""
    out = []
    for k in range(ncol * nrow):
        x0 = (k % ncol) * (cw + 1) + 1
        y0 = (k // ncol) * (ch + 1) + 1
        out.append([_swz(sw, x0 + x, y0 + y) for y in range(ch) for x in range(cw)])
    return out


_LO = bytes(b & 15 for b in range(256))
_HI = bytes(b >> 4 for b in range(256))


def cmap_plan(codes: list[int], window: int = 64) -> list[tuple[str, int, int]]:
    """Split sorted codes into CMAP blocks with minimal size: ('direct'|'table'|'scan', first, last index).

    Costs incl. the 8-byte section and 12-byte block header: direct 24, table 20 + 2 * span (4-aligned),
    scan 4 per code (+ one shared block). Dynamic programming over runs of consecutive codes."""
    runs = []
    i = 0
    while i < len(codes):
        j = i
        while j + 1 < len(codes) and codes[j + 1] == codes[j] + 1:
            j += 1
        runs.append((i, j))
        i = j + 1
    inf = float("inf")
    best = [0] + [inf] * len(runs)
    how: list = [None] * (len(runs) + 1)
    for k, (a, b) in enumerate(runs):
        for cost, choice in ((best[k] + 4 * (b - a + 1), ("scan", k)), (best[k] + 24, ("direct", k))):
            if cost < best[k + 1]:
                best[k + 1], how[k + 1] = cost, choice
        for i in range(max(0, k - window), k):
            span = codes[b] - codes[runs[i][0]] + 1
            cost = best[i] + 20 + (2 * span + 3) // 4 * 4
            if cost < best[k + 1]:
                best[k + 1], how[k + 1] = cost, ("table", i)
    plan = []
    k = len(runs)
    while k:
        kind, i = how[k]
        if kind == "table":
            plan.append(("table", runs[i][0], runs[k - 1][1]))
            k = i
        else:
            plan.append((kind, runs[k - 1][0], runs[k - 1][1]))
            k -= 1
    return plan[::-1]


def cmap_size(codes: list[int]) -> int:
    """Bytes of all CMAP sections Font.to_bytes() writes for these sorted codes."""
    size, scan = 0, 0
    for kind, a, b in cmap_plan(codes):
        if kind == "direct":
            size += 24
        elif kind == "table":
            size += 20 + (2 * (codes[b] - codes[a] + 1) + 3) // 4 * 4
        else:
            scan += b - a + 1
    return size + (20 + (2 + 4 * scan + 3) // 4 * 4 if scan else 0)


@dataclass
class Glyph:
    bitmap: bytes                    # cw*ch, values 0..15 (A4 alpha), row-major
    widths: tuple[int, int, int]     # (left, glyph width, char width)


@dataclass
class Font:
    font_type: int = 1
    linefeed: int = 30
    alter_code: int = 0x3F
    default_widths: tuple[int, int, int] = (0, 24, 24)
    encoding: int = 1
    height: int = 30
    width: int = 25
    ascent: int = 25
    cw: int = 24
    ch: int = 26
    base: int = 21
    maxw: int = 24
    layout: tuple[int, int, int, int] = (128, 1024, 5, 37)   # sheet w, sheet h, columns, rows
    glyphs: dict[int, Glyph] = field(default_factory=dict)

    # ---- read ----
    @classmethod
    def from_bytes(cls, data: bytes) -> "Font":
        d = lz11_decompress(data)
        if d[:4] != b"CFNT" or d[4:6] != b"\xff\xfe":
            raise ValueError("not a little-endian CFNT")
        hs, _ver, _fs, nb = struct.unpack_from("<HIII", d, 6)
        blocks: dict[bytes, list[int]] = {}
        p = hs
        for _ in range(nb):
            magic, sz = d[p:p + 4], struct.unpack_from("<I", d, p + 4)[0]
            blocks.setdefault(magic, []).append(p)
            p += sz
        f = cls()
        fi = blocks[b"FINF"][0]
        (f.font_type, f.linefeed, alter, dl, dg, dc, f.encoding, _t, _w, _m, f.height, f.width,
         f.ascent) = struct.unpack_from("<BBHbBBBIIIBBB", d, fi + 8)
        f.default_widths = (dl, dg, dc)
        t = blocks[b"TGLP"][0]
        (f.cw, f.ch, f.base, f.maxw, ssize, nsheets, fmt, ncol, nrow, sw, sh, off) = \
            struct.unpack_from("<BBBBIHHHHHHI", d, t + 8)
        if fmt != 11:
            raise NotImplementedError(f"sheet format {fmt} (only A4=11)")
        f.layout = (sw, sh, ncol, nrow)
        widths: dict[int, tuple[int, int, int]] = {}
        for c in blocks.get(b"CWDH", []):
            s, e, _nx = struct.unpack_from("<HHI", d, c + 8)
            for i in range(s, e + 1):
                widths[i] = struct.unpack_from("<bBB", d, c + 16 + (i - s) * 3)
        cmap: dict[int, int] = {}
        for c in blocks.get(b"CMAP", []):
            s, e, typ = struct.unpack_from("<HHH", d, c + 8)
            if typ == 0:
                b0 = struct.unpack_from("<H", d, c + 20)[0]
                for code in range(s, e + 1):
                    cmap[code] = b0 + code - s
            elif typ == 1:
                for code in range(s, e + 1):
                    idx = struct.unpack_from("<H", d, c + 20 + (code - s) * 2)[0]
                    if idx != 0xFFFF:
                        cmap[code] = idx
            elif typ == 2:
                cnt = struct.unpack_from("<H", d, c + 20)[0]
                for i in range(cnt):
                    code, idx = struct.unpack_from("<HH", d, c + 22 + i * 4)
                    cmap[code] = idx
        per = ncol * nrow
        slots = [itemgetter(*ix) for ix in _slot_index(sw, f.cw, f.ch, ncol, nrow)]
        cache: dict[int, bytearray] = {}

        def sheet_px(i: int) -> bytearray:
            if i not in cache:
                raw = d[off + i * ssize: off + (i + 1) * ssize]
                px = bytearray(len(raw) * 2)
                px[0::2] = raw.translate(_LO)
                px[1::2] = raw.translate(_HI)
                cache.clear()
                cache[i] = px
            return cache[i]

        for code, gi in sorted(cmap.items(), key=lambda kv: kv[1]):
            if gi >= nsheets * per:
                continue
            bm = bytes(slots[gi % per](sheet_px(gi // per)))
            f.glyphs[code] = Glyph(bm, widths.get(gi, f.default_widths))
        alt = [c for c, gi in cmap.items() if gi == alter]
        f.alter_code = min(alt) if alt else 0x3F
        return f

    # ---- helpers ----
    def glyph_bytes(self) -> int:
        """Bytes per glyph in the current sheet layout."""
        sw, sh, ncol, nrow = self.layout
        return sw * sh // 2 // (ncol * nrow)

    def file_size_for(self, n: int) -> int:
        """Approximate output size for n glyphs (header + CWDH + CMAP estimate + sheets)."""
        sw, sh, ncol, nrow = self.layout
        per = ncol * nrow
        return 0x80 + -(-n // per) * (sw * sh // 2) + n * 3 + n * 4 + 0x400

    # ---- write ----
    def to_bytes(self) -> bytes:
        sw, sh, ncol, nrow = self.layout
        if ncol * (self.cw + 1) + 1 > sw or nrow * (self.ch + 1) + 1 > sh:
            raise ValueError("cells do not fit the sheet layout")
        codes = sorted(self.glyphs)
        if self.alter_code not in self.glyphs:
            raise ValueError("alter char missing")
        index = {c: i for i, c in enumerate(codes)}
        per = ncol * nrow
        nsheets = max(1, -(-len(codes) // per))
        ssize = sw * sh // 2
        slots = _slot_index(sw, self.cw, self.ch, ncol, nrow)
        sheets = bytearray()
        for s in range(nsheets):
            px = bytearray(sw * sh)
            for k, code in enumerate(codes[s * per:(s + 1) * per]):
                bm = self.glyphs[code].bitmap
                if len(bm) != self.cw * self.ch:
                    raise ValueError(f"glyph U+{code:04X} bitmap size mismatch")
                for i, v in zip(slots[k], bm):
                    px[i] = v
            lo, hi = px[0::2], px[1::2]
            sheets += bytes(a | (b << 4) for a, b in zip(lo, hi))

        cmap_blocks: list[bytes] = []
        scan: list[int] = []
        for kind, a, b in cmap_plan(codes):
            if kind == "direct":
                cmap_blocks.append(struct.pack("<HHHHI", codes[a], codes[b], 0, 0, 0) + struct.pack("<HH", a, 0))
            elif kind == "table":
                tab = [0xFFFF] * (codes[b] - codes[a] + 1)
                for i in range(a, b + 1):
                    tab[codes[i] - codes[a]] = i
                body = struct.pack(f"<{len(tab)}H", *tab)
                body += b"\0" * (-len(body) % 4)
                cmap_blocks.append(struct.pack("<HHHHI", codes[a], codes[b], 1, 0, 0) + body)
            else:
                scan.extend(codes[a:b + 1])
        if scan:
            body = struct.pack("<H", len(scan)) + b"".join(struct.pack("<HH", c, index[c]) for c in scan)
            body += b"\0" * (-len(body) % 4)
            cmap_blocks.append(struct.pack("<HHHHI", 0, 0xFFFF, 2, 0, 0) + body)

        cwdh = struct.pack("<HHI", 0, len(codes) - 1, 0) + b"".join(
            struct.pack("<bBB", *self.glyphs[c].widths) for c in codes)
        cwdh += b"\0" * (-len(cwdh) % 4)

        # layout: header 0x14, FINF 0x20, TGLP header 0x20 + pad to 0x80, sheets, CWDH, CMAPs
        finf_at, tglp_at = 0x14, 0x34
        sheet_at = 0x80
        cwdh_at = sheet_at + len(sheets)
        cmap_at = cwdh_at + 8 + len(cwdh)
        cmap_pos = []
        p = cmap_at
        for b in cmap_blocks:
            cmap_pos.append(p)
            p += 8 + len(b)
        total = p
        out = bytearray()
        out += b"CFNT" + struct.pack("<HHIII", 0xFEFF, 0x14, 0x03000000, total, 3 + len(cmap_blocks))
        dl, dg, dc = self.default_widths
        out += b"FINF" + struct.pack("<I", 0x20) + struct.pack(
            "<BBHbBBBIIIBBBB", self.font_type, self.linefeed, index[self.alter_code], dl, dg, dc, self.encoding,
            tglp_at + 8, cwdh_at + 8, cmap_at + 8, self.height, self.width, self.ascent, 0)
        out += b"TGLP" + struct.pack("<I", sheet_at - tglp_at + len(sheets)) + struct.pack(
            "<BBBBIHHHHHHI", self.cw, self.ch, self.base, self.maxw, ssize, nsheets, 11, ncol, nrow, sw, sh, sheet_at)
        out += b"\0" * (sheet_at - len(out))
        out += sheets
        out += b"CWDH" + struct.pack("<I", 8 + len(cwdh)) + cwdh
        for k, b in enumerate(cmap_blocks):
            nxt = cmap_pos[k + 1] + 8 if k + 1 < len(cmap_blocks) else 0
            b = b[:8] + struct.pack("<I", nxt) + b[12:]
            out += b"CMAP" + struct.pack("<I", 8 + len(b)) + b
        assert len(out) == total
        return bytes(out)
