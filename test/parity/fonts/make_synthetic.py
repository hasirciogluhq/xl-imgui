#!/usr/bin/env python3
"""Writes synthetic.ttc next to this file: a TrueType collection of small fonts made for the parity test of
src/stb/truetype*.xl. It reaches what the real fonts do not: every cmap format, CFF and CID-keyed fonts with their
charstring operators, scaled composite glyphs and boxes that are wrong. The fonts are only meant for stb_truetype.

Run it after a change, then test/parity/run.sh for a new golden file."""

import math
import os
import struct


def u8(v):
    return struct.pack(">B", v & 0xFF)


def u16(v):
    return struct.pack(">H", v & 0xFFFF)


def u32(v):
    return struct.pack(">I", v & 0xFFFFFFFF)


# --- glyf -------------------------------------------------------------------------------------------------------------

def simple(contours, box=None):
    """A simple glyph. A contour is a list of (x, y, on_curve)."""
    points = [p for c in contours for p in c]
    if box is None:
        box = (min(p[0] for p in points), min(p[1] for p in points),
               max(p[0] for p in points), max(p[1] for p in points))
    out = struct.pack(">hhhhh", len(contours), *box)
    end = -1
    for c in contours:
        end += len(c)
        out += u16(end)
    out += u16(2) + b"\0\0"  # two bytes of instructions, skipped by the reader

    flags, xs, ys = [], b"", b""
    px = py = 0
    for x, y, on in points:
        flag = 1 if on else 0
        for delta, short, same, which in ((x - px, 2, 16, "x"), (y - py, 4, 32, "y")):
            if delta == 0:
                data, bits = b"", same
            elif -255 <= delta <= 255:
                data, bits = u8(abs(delta)), short | (same if delta > 0 else 0)
            else:
                data, bits = struct.pack(">h", delta), 0
            flag |= bits
            if which == "x":
                xs += data
            else:
                ys += data
        flags.append(flag)
        px, py = x, y

    packed, i = b"", 0
    while i < len(flags):
        run = 1
        while i + run < len(flags) and flags[i + run] == flags[i] and run < 256:
            run += 1
        if run > 1:
            packed += u8(flags[i] | 8) + u8(run - 1)
        else:
            packed += u8(flags[i])
        i += run
    return out + packed + xs + ys


def compound(components, box):
    """A composite glyph. A component is (glyph, dx, dy, transform, extra_flags): the transform is () for none,
    (s,), (sx, sy) or (a, b, c, d)."""
    out = struct.pack(">hhhhh", -1, *box)
    for n, (glyph, dx, dy, transform, extra) in enumerate(components):
        flags = 2 | extra  # ARGS_ARE_XY_VALUES
        words = not (-128 <= dx <= 127 and -128 <= dy <= 127)
        if words:
            flags |= 1
        flags |= {0: 0, 1: 1 << 3, 2: 1 << 6, 4: 1 << 7}[len(transform)]
        if n + 1 < len(components):
            flags |= 1 << 5  # MORE_COMPONENTS
        out += u16(flags) + u16(glyph)
        out += struct.pack(">hh" if words else ">bb", dx, dy)
        for value in transform:
            out += struct.pack(">h", int(value * 16384))
    return out


def circle(cx, cy, r, n, clockwise=False):
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n * (-1 if clockwise else 1)
        pts.append((cx + round(r * math.cos(a)), cy + round(r * math.sin(a)), False))
    return pts


def truetype_glyphs():
    rect = [(100, 0, True), (100, 700, True), (500, 700, True), (500, 0, True)]
    hole = [(200, 100, True), (400, 100, True), (400, 600, True), (200, 600, True)]
    glyphs = [
        simple([rect]),                                                                   # 0: .notdef
        b"",                                                                              # 1: space
        simple([rect, hole]),                                                             # 2: rect with a hole
        simple([circle(300, 300, 280, 8), circle(300, 300, 130, 6, True)]),               # 3: only off-curve points
        simple([[(50, 50, False), (300, 620, True), (640, 40, False), (400, -180, True),  # 4: starts off-curve
                 (200, -90, False)]]),
        simple([[(0, 0, True)] + [(10 + 40 * i, 500 + (i % 2) * 37, i % 3 != 0) for i in range(20)]
                + [(900, 0, True), (600, -200, True)]]),                                  # 5: long deltas, repeats
    ]
    glyphs.append(compound([(2, 10, -20, (), 0), (3, 100, 90, (), 0)], (100, -20, 700, 700)))       # 6: bytes
    glyphs.append(compound([(2, 500, 300, (0.5,), 0), (3, -300, 200, (0.75,), 0)], (-300, 0, 800, 700)))  # 7
    glyphs.append(compound([(3, 40, 50, (1.5, 0.6), 0)], (40, 60, 950, 420)))                       # 8: x and y
    glyphs.append(compound([(2, 700, 100, (0.6, 0.6, -0.6, 0.6), 1 << 11)], (-100, 0, 700, 800)))   # 9: 2x2, scaled
    glyphs.append(compound([(4, 300, 200, (0.7, 0.2, -0.3, 0.9), (1 << 11) | (1 << 12))], (0, 0, 900, 900)))  # 10
    glyphs.append(compound([(6, 0, 0, (0.5,), 0), (7, 400, 0, (), 0)], (-300, -10, 1200, 700)))     # 11: nested
    glyphs.append(compound([(1, 0, 0, (), 0), (2, 0, 0, (), 0)], (100, 0, 500, 700)))               # 12: empty part
    glyphs.append(struct.pack(">hhhhh", 0, 0, 0, 500, 500))                                         # 13: no contours
    glyphs.append(simple([[(100, 0, True), (104, 700, True), (108, 0, True)]]))                     # 14: sliver
    glyphs.append(simple([circle(1500, 900, 1600, 16)]))                                            # 15: wide
    star = [(500 + round(450 * math.cos(math.pi / 2 + i * 4 * math.pi / 7)),
             400 + round(450 * math.sin(math.pi / 2 + i * 4 * math.pi / 7)), True) for i in range(7)]
    glyphs.append(simple([star]))                                                                   # 16: star
    glyphs.append(simple([circle(400, 300, 390, 10)], box=(120, 60, 600, 520)))                     # 17: small box
    glyphs.append(simple([star], box=(300, 250, 640, 620)))                                         # 18: small box
    glyphs.append(simple([[(5, 5, True)]]))                                                         # 19: one point
    return glyphs


# --- cmap -------------------------------------------------------------------------------------------------------------

def cmap_table(subtables):
    out = u16(0) + u16(len(subtables))
    offset = 4 + 8 * len(subtables)
    body = b""
    for platform, encoding, data in subtables:
        out += u16(platform) + u16(encoding) + u32(offset + len(body))
        body += data
    return out + body


def cmap0(mapping):
    table = bytes(mapping.get(c, 0) for c in range(256))
    return u16(0) + u16(262) + u16(0) + table


def cmap4(segments):
    """A segment is (start, end, delta) or (start, end, delta, [glyph ids])."""
    segments = segments + [(0xFFFF, 0xFFFF, 1)]
    count = len(segments)
    selector = count.bit_length() - 1
    search = 2 << selector
    ids, range_offsets = [], []
    for i, segment in enumerate(segments):
        if len(segment) == 4:
            range_offsets.append(2 * (count - i + len(ids)))
            ids += segment[3]
        else:
            range_offsets.append(0)
    out = u16(count * 2) + u16(search) + u16(selector) + u16(count * 2 - search)
    out += b"".join(u16(s[1]) for s in segments) + u16(0)
    out += b"".join(u16(s[0]) for s in segments)
    out += b"".join(u16(s[2]) for s in segments)
    out += b"".join(u16(o) for o in range_offsets)
    out += b"".join(u16(i) for i in ids)
    return u16(4) + u16(len(out) + 6) + u16(0) + out


def cmap6(first, ids):
    return u16(6) + u16(10 + 2 * len(ids)) + u16(0) + u16(first) + u16(len(ids)) + b"".join(u16(i) for i in ids)


def cmap_groups(kind, groups):
    out = u16(kind) + u16(0) + u32(16 + 12 * len(groups)) + u32(0) + u32(len(groups))
    return out + b"".join(u32(a) + u32(b) + u32(c) for a, b, c in groups)


# --- CFF --------------------------------------------------------------------------------------------------------------

def index(items, off_size=None):
    if not items:
        return u16(0)
    offsets = [1]
    for item in items:
        offsets.append(offsets[-1] + len(item))
    if off_size is None:
        off_size = max(1, (offsets[-1].bit_length() + 7) // 8)
    out = u16(len(items)) + u8(off_size)
    out += b"".join(o.to_bytes(off_size, "big") for o in offsets)
    return out + b"".join(items)


def num(v):
    """A number of a charstring."""
    if v != int(v):
        return u8(255) + struct.pack(">i", int(v * 65536))
    v = int(v)
    if -107 <= v <= 107:
        return u8(v + 139)
    if 108 <= v <= 1131:
        v -= 108
        return u8(247 + v // 256) + u8(v)
    if -1131 <= v <= -108:
        v = -v - 108
        return u8(251 + v // 256) + u8(v)
    return u8(28) + struct.pack(">h", v)


OPS = {"hstem": 1, "vstem": 3, "vmoveto": 4, "rlineto": 5, "hlineto": 6, "vlineto": 7, "rrcurveto": 8,
       "callsubr": 10, "return": 11, "endchar": 14, "hstemhm": 18, "hintmask": 19, "cntrmask": 20, "rmoveto": 21,
       "hmoveto": 22, "vstemhm": 23, "rcurveline": 24, "rlinecurve": 25, "vvcurveto": 26, "hhcurveto": 27,
       "callgsubr": 29, "vhcurveto": 30, "hvcurveto": 31, "hflex": (12, 34), "flex": (12, 35), "hflex1": (12, 36),
       "flex1": (12, 37)}


def cs(*tokens):
    """A charstring from numbers, operator names and raw bytes."""
    out = b""
    for t in tokens:
        if isinstance(t, bytes):
            out += t
        elif isinstance(t, str):
            op = OPS[t]
            out += bytes(op) if isinstance(op, tuple) else u8(op)
        else:
            out += num(t)
    return out


GSUBR_COUNT = 1240  # the smallest count with the bias 1131


def gsubr(i):
    return num(i - 1131)


def lsubr(i):
    return num(i - 107)


def global_subrs():
    subrs = [cs("return")] * GSUBR_COUNT
    subrs[0] = cs(100, 0, 0, 100, -100, 0, "rlineto", "return")
    subrs[1] = cs(gsubr(0), "callgsubr", 30, 30, "rlineto", "return")
    subrs[2] = cs(gsubr(2), "callgsubr", "return")  # never returns: the depth limit
    subrs[1239] = cs(10, 20, 30, 40, 50, 60, "rrcurveto", "return")
    return subrs


LOCAL_SUBRS = [
    cs(0, 200, 200, 0, "rlineto", "return"),
    cs(lsubr(0), "callsubr", gsubr(0), "callgsubr", "return"),
    cs("endchar"),
]


def charstrings():
    m = (100, 100, "rmoveto")
    curve = (30, 80, 90, 60, 70, -40)
    return [
        cs(500, 100, 0, "rmoveto", 0, 700, 400, 0, 0, -700, "rlineto", "endchar"),            # 0: .notdef
        cs("endchar"),                                                                        # 1: space
        cs(*m, 400, "hlineto", 300, "vlineto", -100, 50, -100, "hlineto", "endchar"),         # 2
        cs(200, "vmoveto", 100, 200, 150, -50, -80, "vlineto", "endchar"),                    # 3
        cs(100, "hmoveto", *curve, *curve, 3, "rrcurveto", "endchar"),                        # 4
        cs(*m, 100, 60, 70, 80, "hvcurveto", 40, 50, 60, 70, 33, "hvcurveto", "endchar"),     # 5
        cs(*m, 100, 60, 70, 80, 90, -60, -50, -40, "vhcurveto",
           -90, 20, -30, -70, "vhcurveto", "endchar"),                                        # 6
        cs(*m, 100, 60, 70, 80, -90, 20, 30, -70, 25, "vhcurveto", "endchar"),                # 7
        cs(*m, *curve, *curve, -200, -100, "rcurveline", "endchar"),                          # 8
        cs(*m, 200, 10, 50, 150, *curve, "rlinecurve", "endchar"),                            # 9
        cs(*m, 30, 100, 60, 70, 80, -90, 20, 30, -70, "vvcurveto", "endchar"),                # 10
        cs(*m, 30, 100, 60, 70, 80, -90, 20, 30, -70, "hhcurveto", "endchar"),                # 11
        cs(*m, 80, 100, 90, 110, -40, "hhcurveto", 80, 100, 90, 110, "vvcurveto", "endchar"),
        cs(*m, 100, 90, 120, 110, 80, 90, 100, "hflex", "endchar"),                           # 13
        cs(*m, *curve, 40, -70, 90, -20, 60, 30, 50, "flex", "endchar"),                      # 14
        cs(*m, 100, 30, 90, 80, 70, 60, 90, -50, 100, "hflex1", "endchar"),                   # 15
        cs(*m, 100, 30, 90, 80, 70, 10, 60, -20, 90, -30, 80, "flex1", "endchar"),            # 16: wider
        cs(*m, 30, 100, 80, 90, 10, 70, -20, 60, -30, 90, 80, "flex1", "endchar"),            # 17: taller
        cs(10, 20, 30, 40, "hstemhm", 50, 60, "hintmask", b"\xe0", *m, "cntrmask", b"\x80",
           300, 0, 0, 300, "rlineto", "endchar"),                                             # 18
        cs(1, 2, "hstem", 3, 4, "vstem", 5, 6, "vstemhm", *m, 300, 0, -150, 300, "rlineto", "endchar"),
        cs(100.5, 100.25, "rmoveto", 333.75, -0.5, 1500, 800.125, -1800, 20, "rlineto", "endchar"),   # 20
        cs(*m, lsubr(1), "callsubr", gsubr(1), "callgsubr", gsubr(1239), "callgsubr", "endchar"),     # 21
        cs(*m, 50, 0, "rlineto", lsubr(2), "callsubr"),                                       # 22: endchar in subr
        cs(*m, 100, 0, "rlineto", u8(2), "endchar"),                                          # 23: reserved
        cs(5, "rmoveto", "endchar"),                                                          # 24: underflow
        cs(*m, 100, 100, "rlineto"),                                                          # 25: no endchar
        cs(*m, gsubr(2), "callgsubr", "endchar"),                                             # 26: recursion
        cs(*m, lsubr(50), "callsubr", "endchar"),                                             # 27: no such subr
        cs(*m, "return", "endchar"),                                                          # 28: return outside
        cs(*m, b"\x0c\x00", "endchar"),                                                       # 29: unknown escape
        cs(*([1] * 49), "endchar"),                                                           # 30: stack overflow
        cs(200, 0, "rlineto", 0, 200, "rlineto", "endchar"),                                  # 31: no moveto
        cs("endchar"),
    ]


def dict_int(v):
    return u8(29) + struct.pack(">i", v)


def cff_table(cid_format=None, cs_type=2):
    """A CFF table, CID-keyed when `cid_format` is the format of its FDSelect."""
    glyphs = charstrings()
    header = bytes([1, 0, 4, 4])
    names = index([b"Synthetic"])
    strings = index([])
    gsubrs = index(global_subrs())
    chars = index(glyphs)
    local = index(LOCAL_SUBRS)

    def private():
        body = dict_int(5) + u8(20)  # defaultWidthX
        return body + dict_int(len(body) + 6) + u8(19)

    priv = private()
    # FontMatrix with real numbers, which the reader has to skip.
    matrix = b"\x1e\x0a\x00\x1f" + u8(139) + u8(139) + b"\x1e\x0a\x00\x1f" + u8(139) + u8(139) + u8(12) + u8(7)

    def top_dict(chars_at, priv_at, fdarray_at, fdselect_at):
        out = matrix + dict_int(cs_type) + bytes([12, 6]) + dict_int(chars_at) + u8(17)
        if cid_format is None:
            out += dict_int(len(priv)) + dict_int(priv_at) + u8(18)
        else:
            out += dict_int(fdarray_at) + bytes([12, 36]) + dict_int(fdselect_at) + bytes([12, 37])
        return out

    head_size = len(header) + len(names) + len(index([top_dict(0, 0, 0, 0)])) + len(strings) + len(gsubrs)
    chars_at = head_size
    priv_at = chars_at + len(chars)
    fdarray_at = priv_at + len(priv) + len(local)

    fdarray, fdselect = b"", b""
    if cid_format is not None:
        # Two font dicts: one with local subroutines, one without.
        fdarray = index([dict_int(len(priv)) + dict_int(priv_at) + u8(18), dict_int(0) + dict_int(0) + u8(18)])
        if cid_format == 3:
            fdselect = u8(3) + u16(3) + u16(0) + u8(0) + u16(22) + u8(1) + u16(27) + u8(0) + u16(len(glyphs))
        else:
            fdselect = u8(0) + bytes(1 if 22 <= g < 27 else 0 for g in range(len(glyphs)))
    fdselect_at = fdarray_at + len(fdarray)

    top = index([top_dict(chars_at, priv_at, fdarray_at, fdselect_at)])
    out = header + names + top + strings + gsubrs
    assert len(out) == head_size
    return out + chars + priv + local + fdarray + fdselect, len(glyphs)


# --- the collection ---------------------------------------------------------------------------------------------------

def head_table(loc_format):
    return (u32(0x00010000) + u32(0) + u32(0) + u32(0x5F0F3CF5) + u16(0) + u16(1000) + bytes(16)
            + struct.pack(">hhhh", -300, -200, 3100, 2500) + u16(0) + u16(8) + u16(2) + u16(loc_format) + u16(0))


def hhea_table(long_metrics):
    return (u32(0x00010000) + struct.pack(">hhh", 800, -200, 90) + u16(2000) + struct.pack(">hhh", -10, -10, 1900)
            + bytes(16) + u16(long_metrics))


def hmtx_table(glyphs, long_metrics):
    out = b"".join(u16(600 + 7 * g) + u16(10 - g) for g in range(long_metrics))
    return out + b"".join(u16(g - 9) for g in range(long_metrics, glyphs))


def truetype_font(cmap, loc_format=0, maxp=True):
    glyphs = truetype_glyphs()
    data, offsets = b"", []
    for g in glyphs:
        offsets.append(len(data))
        data += g + bytes(-len(g) % 2)
    offsets.append(len(data))
    loca = b"".join(u16(o // 2) if loc_format == 0 else u32(o) for o in offsets)
    tables = [(b"cmap", cmap), (b"glyf", data), (b"head", head_table(loc_format)), (b"hhea", hhea_table(12)),
              (b"hmtx", hmtx_table(len(glyphs), 12)), (b"loca", loca)]
    if maxp:
        tables.append((b"maxp", u32(0x00010000) + u16(len(glyphs))))
    return b"\0\1\0\0", tables


def cff_font(cmap, **kwargs):
    table, glyphs = cff_table(**kwargs)
    tables = [(b"CFF ", table), (b"cmap", cmap), (b"head", head_table(0)), (b"hhea", hhea_table(glyphs)),
              (b"hmtx", hmtx_table(glyphs, glyphs)), (b"maxp", u32(0x00005000) + u16(glyphs))]
    return b"OTTO", tables


def collection(fonts):
    header_size = 12 + 4 * len(fonts)
    offsets, body = [], b""
    for version, tables in fonts:
        start = header_size + len(body)
        offsets.append(start)
        directory = version + u16(len(tables)) + bytes(6)
        data_at = start + 12 + 16 * len(tables)
        data = b""
        for tag, table in tables:
            directory += tag + u32(0) + u32(data_at + len(data)) + u32(len(table))
            data += table + bytes(-len(table) % 4)
        body += directory + data
    return b"ttcf" + u32(0x00010000) + u32(len(fonts)) + b"".join(u32(o) for o in offsets) + body


def main():
    by_letter = {ord("A") + g: g for g in range(20)}
    # Segments with a delta, with an idRangeOffset, with a missing id in it, and enough of them for the search.
    segments = [(32, 32, 1 - 32), (48, 57, 2 - 48), (65, 84, 0 - 65),
                (97, 106, 3, [2, 3, 0, 5, 6, 7, 8, 9, 10, 11]), (160, 163, -150)]
    segments += [(0x100 + 16 * i, 0x103 + 16 * i, (i % 8) - 0x100 - 16 * i) for i in range(9)]
    segments += [(0x4E00, 0x4E04, 0, [15, 16, 17, 18, 19]), (0xFF00, 0xFF05, 2 - 0xFF00)]
    format4 = cmap4(segments)
    groups = [(32, 32, 1), (65, 84, 0), (0x4E00, 0x4E05, 2), (0x1F600, 0x1F607, 8), (0x20000, 0x20001, 16)]
    cff_groups = cmap_table([(3, 10, cmap_groups(12, [(32, 32, 1), (33, 63, 2), (65, 84, 0)]))])

    fonts = [
        truetype_font(cmap_table([(3, 0, cmap0(by_letter))])),                                           # 0
        truetype_font(cmap_table([(1, 0, cmap0({})), (3, 1, format4)]), loc_format=1),                   # 1
        truetype_font(cmap_table([(0, 3, cmap6(65, list(range(20)) + [0, 5]))])),                        # 2
        truetype_font(cmap_table([(3, 10, cmap_groups(12, groups))]), loc_format=1),                     # 3
        truetype_font(cmap_table([(3, 10, cmap_groups(13, [(32, 126, 2), (0x3000, 0x30FF, 3)]))])),      # 4
        truetype_font(cmap_table([(3, 1, format4)]), maxp=False),                                        # 5
        truetype_font(cmap_table([(3, 1, format4)]), loc_format=2),                                      # 6
        cff_font(cff_groups),                                                                            # 7
        cff_font(cff_groups, cid_format=3),                                                              # 8
        cff_font(cff_groups, cid_format=0),                                                              # 9
        cff_font(cff_groups, cs_type=1),                                                                 # 10: refused
        truetype_font(cmap_table([(1, 0, cmap0(by_letter))])),                                           # 11: refused
    ]
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "synthetic.ttc")
    with open(path, "wb") as f:
        f.write(collection(fonts))


if __name__ == "__main__":
    main()
