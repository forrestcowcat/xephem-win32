#!/usr/bin/env python3
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_motif: things Motif, Xt and Xlib give a program and Qt does not, written from scratch
# (first for Forrest Cowcat's Qt port of Consed, where they were the port's own code; no Consed,
# Motif or X code is used). Names are Motif's / X's own (XmDrawingArea, XSetFunction ...),
# in namespace cowkit::motif, so that ported code keeps its call sites. Needs Qt (Widgets).
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# Permission is hereby granted, free of charge, to any person obtaining a copy of this software
# and associated documentation files, to deal in the software without restriction, subject to
# the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
# CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, fonts/bdf2ttf.py), where it was the
# port's own code; it made Consed's fonts and makes CowKit's (tools/move_from_consed/move_fonts.py).
#   python3 tools/bdf2ttf.py <font.bdf> <font.ttf> "<family>" <style>
"""Convert a BDF bitmap font to a TTF, tracing each 'on' pixel as a unit
square outline. Renders pixel-perfect when displayed at (or very near) the
font's own native pixel size with antialiasing disabled -- exactly how this
project's soConsedBaseFont() already configures Qt to draw text."""
import sys
import re
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

COPYRIGHT = ''  # CowKit 0.16.4: the BDF's COPYRIGHT (parse_bdf)
# CowKit 0.16.4: fixed dates, so that the same BDF gives the same file (2026-12-01)
FIXED_TIME = 3879532800  # seconds since 1904-01-01 (TrueType's epoch)
UPM = 1000  # units-per-em; scale factor chosen below from the BDF's own pixel size


def parse_bdf(path):
    with open(path, 'r', encoding='latin-1') as f:
        text = f.read()

    m = re.search(r'FONTBOUNDINGBOX (-?\d+) (-?\d+) (-?\d+) (-?\d+)', text)
    # CowKit 0.16.4: the font's own copyright notice goes into the TrueType font (name ID 0)
    global COPYRIGHT
    c = re.search(r'^COPYRIGHT "(.*)"$', text, re.M)
    COPYRIGHT = c.group(1) if c else ''
    fb_w, fb_h, fb_xoff, fb_yoff = map(int, m.groups())

    glyphs = {}  # codepoint -> dict(dwidth, bbx=(w,h,xoff,yoff), rows=[bitmask ints])
    for block in text.split('STARTCHAR')[1:]:
        enc_m = re.search(r'ENCODING (-?\d+)', block)
        if not enc_m:
            continue
        code = int(enc_m.group(1))
        if code < 0:
            continue
        dwidth_m = re.search(r'DWIDTH (-?\d+) (-?\d+)', block)
        dwidth = int(dwidth_m.group(1)) if dwidth_m else fb_w
        bbx_m = re.search(r'BBX (-?\d+) (-?\d+) (-?\d+) (-?\d+)', block)
        bw, bh, bxoff, byoff = map(int, bbx_m.groups())
        bmp_m = re.search(r'BITMAP\n(.*?)\nENDCHAR', block, re.S)
        if not bmp_m:
            continue
        rows = []
        for line in bmp_m.group(1).strip('\n').split('\n'):
            line = line.strip()
            if not line:
                continue
            nbytes = (bw + 7) // 8
            hexstr = line.ljust(nbytes * 2, '0')
            val = int(hexstr, 16)
            rows.append(val)
        glyphs[code] = dict(dwidth=dwidth, bw=bw, bh=bh, bxoff=bxoff, byoff=byoff, rows=rows)
    return fb_w, fb_h, fb_xoff, fb_yoff, glyphs


def build_glyph(pen_glyph_set, code, g, px_scale, glyph_name):
    pen = TTGlyphPen(None)
    bw, bh, bxoff, byoff = g['bw'], g['bh'], g['bxoff'], g['byoff']
    rows = g['rows']
    nbits = ((bw + 7) // 8) * 8
    for row_idx, rowval in enumerate(rows):
        # BDF rows go top-to-bottom; y (font units) increases upward.
        y_top = byoff + (bh - row_idx)
        y_bot = y_top - 1
        for bit in range(bw):
            # MSB-first: bit 0 of the row is the leftmost pixel.
            shift = nbits - 1 - bit
            if (rowval >> shift) & 1:
                x_left = bxoff + bit
                x_right = x_left + 1
                pen.moveTo((x_left * px_scale, y_bot * px_scale))
                pen.lineTo((x_right * px_scale, y_bot * px_scale))
                pen.lineTo((x_right * px_scale, y_top * px_scale))
                pen.lineTo((x_left * px_scale, y_top * px_scale))
                pen.closePath()
    return pen.glyph()


def convert(bdf_path, ttf_path, family_name, style_name, code_range):
    fb_w, fb_h, fb_xoff, fb_yoff, glyphs = parse_bdf(bdf_path)
    # Scale so 1 BDF pixel == UPM/fb_h font units -- makes the font's own
    # "pixel size" line up with fb_h when displayed at UPM-equivalent point
    # size, keeping the squares' own integer-pixel shape exact.
    px_scale = UPM / fb_h
    # CowKit 0.16.5: 64 units per pixel (FreeType's 1/64 pixel at the font's own size), so that
    # widths are whole pixels with no rounding anywhere
    px_scale = 64
    upm = px_scale * fb_h

    glyph_order = ['.notdef']
    char_map = {}
    advance_widths = {}
    glyph_outlines = {}

    notdef_pen = TTGlyphPen(None)
    notdef_pen.moveTo((0, 0))
    notdef_pen.lineTo((int(fb_w * px_scale), 0))
    notdef_pen.lineTo((int(fb_w * px_scale), int(fb_h * px_scale)))
    notdef_pen.lineTo((0, int(fb_h * px_scale)))
    notdef_pen.closePath()
    glyph_outlines['.notdef'] = notdef_pen.glyph()
    advance_widths['.notdef'] = int(fb_w * px_scale)

    for code in code_range:
        g = glyphs.get(code)
        if g is None:
            continue
        gname = f'uni{code:04X}' if code > 32 else f'space' if code == 32 else f'g{code}'
        glyph_order.append(gname)
        char_map[code] = gname
        glyph_outlines[gname] = build_glyph(None, code, g, px_scale, gname)
        advance_widths[gname] = int(g['dwidth'] * px_scale)

    fb = FontBuilder(upm, isTTF=True)   # CowKit 0.16.5: was UPM
    fb.setupGlyphOrder(glyph_order)
    fb.setupCharacterMap(char_map)
    fb.setupGlyf(glyph_outlines)
    # CowKit 0.16.4: the left side bearing is where the outline starts (its xMin), as TrueType
    # requires (was 0: FreeType drew a letter that many pixels too far left)
    def lsb(glyph):
        return min(x for x, y in glyph.coordinates) if glyph.numberOfContours > 0 else 0
    metrics = {gname: (advance_widths[gname], lsb(glyph_outlines[gname])) for gname in glyph_order}
    fb.setupHorizontalMetrics(metrics)
    ascent = int((fb_h + fb_yoff) * px_scale)
    descent = int(fb_yoff * px_scale)
    fb.setupHorizontalHeader(ascent=ascent, descent=descent)
    fb.setupNameTable({
        'familyName': family_name,
        'styleName': style_name,
        'uniqueFontIdentifier': f'{family_name}-{style_name}',
        'fullName': f'{family_name} {style_name}',
        'psName': f'{family_name}-{style_name}'.replace(' ', ''),
        'version': 'Version 1.0',
        'copyright': COPYRIGHT,   # CowKit 0.16.4
    })
    fb.setupOS2(sTypoAscender=ascent, sTypoDescender=descent,
                usWinAscent=ascent, usWinDescent=-descent,
                # Real bug fix, real diagnostic result
                # (addApplicationFont returned id -1 on real
                # Windows -- font rejected outright): ulCodePageRange1
                # left at its own real fontTools default of 0 tells
                # real Windows this font claims to support NO
                # codepages at all, which real Windows' own font
                # enumeration can reject/hide entirely. Bit 0 = Latin 1
                # (1252), the real minimum any Western/ASCII font
                # should declare.
                ulCodePageRange1=1,
                # Real: explicitly marks this a real, plain regular
                # weight/style font (bit 6) -- some real strict
                # parsers check this rather than inferring it from the
                # real absence of the italic/bold bits.
                fsSelection=0x40)
    fb.setupPost(isFixedPitch=1)   # CowKit 0.16.4: a fixed-pitch font (as Consed's two fonts)
    fb.updateHead(created=FIXED_TIME, modified=FIXED_TIME)   # CowKit 0.16.4
    fb.font.recalcTimestamp = False   # CowKit 0.16.4: keep FIXED_TIME
    fb.save(ttf_path)
    print(f'{ttf_path}: {len(glyph_order)-1} glyphs, upm={upm}, '
          f'native pixel height={fb_h}, ascent={ascent}, descent={descent}')


if __name__ == '__main__':
    bdf_path, ttf_path, family_name, style_name = sys.argv[1:5]
    # ASCII printable range plus a modest Latin-1 supplement, more than
    # enough for any real Consed base/UI character this project draws.
    code_range = list(range(32, 127)) + list(range(160, 256))
    convert(bdf_path, ttf_path, family_name, style_name, code_range)
