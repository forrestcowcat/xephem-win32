#!/usr/bin/env python3
# CowKit 0.16.4 (requested by Forrest Cowcat): X's 9x15 and 7x13B bitmap fonts for cowkit_motif
# (Xlib/fixedFonts_qt), from the Consed Qt port (skeleton29_v29.2.5.64/fonts), where they were
# the port's own work: its bdf2ttf.py (a BDF bitmap font as a TrueType font, each pixel a
# square) and the two fonts it made, "Consed 9x15" and "Consed 7x13B", from misc-fixed's
# 9x15.bdf and 7x13B.bdf (public domain: "Public domain font.  Share and enjoy.").  Run:
#   python3 -I tools/move_from_consed/move_fonts.py <consed dir> <cowkit dir> <9x15.bdf> <7x13B.bdf>
# The BDFs: Debian / Ubuntu's xfonts-base (misc/9x15.pcf.gz, misc/7x13B.pcf.gz), unpacked and
# turned back into BDF with pcf2bdf.  Needs fontTools.  Every change is here:
#  1. tools/bdf2ttf.py: Consed's script with CowKit's header; the font's copyright notice (name
#     ID 0) taken from the BDF's COPYRIGHT; fixed creation / modification dates (the same file
#     every time); post.isFixedPitch 1 (Consed's two fonts have it; its script in 29.2.5.64 no
#     longer sets it); each glyph's left side bearing its outline's xMin (Consed's: 0, and the
#     letters were drawn too far left by that much).
#  2. cowkit_motif/Xlib/fonts/CowKit9x15.ttf, CowKit7x13B.ttf made with it, families "CowKit
#     9x15" and "CowKit 7x13B" (public domain glyphs, kept in CowKit by Forrest Cowcat's choice).
#  3. Checked: every glyph's pixels, every advance (in pixels) and the character map the same as
#     in Consed's two fonts, so the fonts are Consed's, renamed, with the left side bearings put
#     right and (0.16.5) 64 units per pixel (bdf2ttf.py: widths in whole pixels; with 1000 units
#     per em 7x13B's letters were 6.994 pixels wide and a line was laid out one pixel short after
#     the first letter).
#  4. tests: cowkit_motif/tests/fixed_fonts_bitmaps.h, every letter's pixels from the BDF, for
#     fixed_fonts_test.cpp to compare the drawn letters with.
import os, subprocess, sys, tempfile

SRC, DST, BDF9, BDF7 = sys.argv[1:5]
HEADER = open(os.path.join(DST, 'tools/cowkit_motif_header.txt'), encoding='utf-8').read().rstrip('\n')

def once(t, old, new):
    n = t.count(old)
    if n != 1: sys.exit(f'expected 1 match, found {n}: {old[:80]!r}')
    return t.replace(old, new)

t = open(os.path.join(SRC, 'fonts/bdf2ttf.py'), encoding='utf-8').read()
shebang, rest = t.split('\n', 1)
assert shebang == '#!/usr/bin/env python3'
header_py = '\n'.join('# ' + l[3:] if l.startswith(' * ') else '#' for l in HEADER.split('\n')[1:-1])
t = (shebang + '\n' + header_py + '\n'
     '# CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, fonts/bdf2ttf.py), where it was the\n'
     "# port's own code; it made Consed's fonts and makes CowKit's (tools/move_from_consed/move_fonts.py).\n"
     '#   python3 tools/bdf2ttf.py <font.bdf> <font.ttf> "<family>" <style>\n' + rest)
t = once(t, """    m = re.search(r'FONTBOUNDINGBOX (-?\\d+) (-?\\d+) (-?\\d+) (-?\\d+)', text)
""", """    m = re.search(r'FONTBOUNDINGBOX (-?\\d+) (-?\\d+) (-?\\d+) (-?\\d+)', text)
    # CowKit 0.16.4: the font's own copyright notice goes into the TrueType font (name ID 0)
    global COPYRIGHT
    c = re.search(r'^COPYRIGHT "(.*)"$', text, re.M)
    COPYRIGHT = c.group(1) if c else ''
""")
t = once(t, "UPM = 1000", "COPYRIGHT = ''  # CowKit 0.16.4: the BDF's COPYRIGHT (parse_bdf)\n# CowKit 0.16.4: fixed dates, so that the same BDF gives the same file (2026-12-01)\n"
         "FIXED_TIME = 3879532800  # seconds since 1904-01-01 (TrueType's epoch)\nUPM = 1000")
t = once(t, """        'version': 'Version 1.0',
    })""", """        'version': 'Version 1.0',
        'copyright': COPYRIGHT,   # CowKit 0.16.4
    })""")
t = once(t, """    fb.setupPost()
""", """    fb.setupPost(isFixedPitch=1)   # CowKit 0.16.4: a fixed-pitch font (as Consed's two fonts)
    fb.updateHead(created=FIXED_TIME, modified=FIXED_TIME)   # CowKit 0.16.4
""")
# each glyph's left side bearing (hmtx) is where its outline starts (glyf xMin), as TrueType
# requires: Consed's script left it 0, and FreeType then puts the outline's left edge at the pen
# position, so a letter whose first pixel is not in the cell's first column was drawn that many
# pixels too far left (measured: 9x15's A one pixel)
t = once(t, """    metrics = {gname: (advance_widths[gname], 0) for gname in glyph_order}""",
         """    # CowKit 0.16.4: the left side bearing is where the outline starts (its xMin), as TrueType
    # requires (was 0: FreeType drew a letter that many pixels too far left)
    def lsb(glyph):
        return min(x for x, y in glyph.coordinates) if glyph.numberOfContours > 0 else 0
    metrics = {gname: (advance_widths[gname], lsb(glyph_outlines[gname])) for gname in glyph_order}""")
# the save would put today's date back into head.modified: fontTools does that unless told not to
t = once(t, """    fb.save(ttf_path)""", """    fb.font.recalcTimestamp = False   # CowKit 0.16.4: keep FIXED_TIME
    fb.save(ttf_path)""")
# CowKit 0.16.5: 64 font units per pixel.  With 1000 units per em a pixel is 1000 / height units
# (13 pixels: 76.92), the advance width is cut to whole units (7 pixels: 538, 6.994 pixels), and
# Qt, laying a line out with those widths, put each letter after the first one pixel too far left
# (measured: a line in a 7-pixel test font).  A whole number of units per pixel is not enough
# either (77 x 13 = 1001: FreeType's scale 13 x 64 / 1001 is rounded in its fixed-point numbers,
# and 7x13B's line was still one pixel short, measured).  With 64 units per pixel the units per em
# are 64 x height (15 pixels: 960; 13: 832) and at the font's own pixel size one unit is exactly
# 1/64 pixel, FreeType's own unit: every width and height is whole pixels, with no rounding.
t = once(t, """    px_scale = UPM / fb_h
""", """    px_scale = UPM / fb_h
    # CowKit 0.16.5: 64 units per pixel (FreeType's 1/64 pixel at the font's own size), so that
    # widths are whole pixels with no rounding anywhere
    px_scale = 64
    upm = px_scale * fb_h
""")
t = once(t, "    fb = FontBuilder(UPM, isTTF=True)", "    fb = FontBuilder(upm, isTTF=True)   # CowKit 0.16.5: was UPM")
t = once(t, "glyphs, upm={UPM}, '", "glyphs, upm={upm}, '")
p = os.path.join(DST, 'tools/bdf2ttf.py')
open(p, 'w', encoding='utf-8').write(t)
os.chmod(p, 0o755)
print('wrote tools/bdf2ttf.py')

from fontTools.ttLib import TTFont
import re
def bdf2ttf_parse(path):   # the BDF's pixel height
    return int(re.search(r'FONTBOUNDINGBOX -?\d+ (-?\d+)', open(path, encoding='latin-1').read()).group(1))
# CowKit 0.16.5: X's misc-fixed glyphs are not Forrest Cowcat's work; they are public domain and
# he chose to keep them in CowKit (2026-12-01: "放回猫包去吧 这样以后别人把 x11 搬到 qt 能直接用"),
# with their notice (cowkit_motif/Xlib/fonts/NOTICE.txt)
FONTS = os.path.join(DST, 'cowkit_motif/Xlib/fonts')
os.makedirs(FONTS, exist_ok=True)
for bdf, out, family, style, consed in [(BDF9, 'CowKit9x15.ttf', 'CowKit 9x15', 'Regular', 'Consed9x15.ttf'),
                                        (BDF7, 'CowKit7x13B.ttf', 'CowKit 7x13B', 'Bold', 'Consed7x13B.ttf')]:
    dst = os.path.join(FONTS, out)
    subprocess.run([sys.executable, '-I', p, bdf, dst, family, style], check=True)
    a, b = TTFont(dst), TTFont(os.path.join(SRC, 'fonts', consed))
    # 0.16.5: the units per pixel differ (Consed: 1000 / height; CowKit: a whole number), so the
    # glyphs are compared in pixels: every square of every glyph, every advance, the character map
    fb_h = bdf2ttf_parse(bdf)
    sa, sb = a['head'].unitsPerEm / fb_h, 1000 / fb_h
    assert a['head'].unitsPerEm % fb_h == 0 and b['head'].unitsPerEm == 1000, out
    assert a.getGlyphOrder() == b.getGlyphOrder() and a['cmap'].getBestCmap() == b['cmap'].getBestCmap(), out
    def pixels(font, g, scale):
        glyph = font['glyf'][g]
        if glyph.numberOfContours <= 0: return []
        coords, ends, _ = glyph.getCoordinates(font['glyf'])
        return sorted(tuple((round(x / scale), round(y / scale)) for x, y in coords[s0:e + 1])
                      for s0, e in zip([0] + [e + 1 for e in ends[:-1]], ends))
    nLsb = 0
    for g in a.getGlyphOrder():
        assert pixels(a, g, sa) == pixels(b, g, sb), f'{out}: glyph {g}'
        assert a['hmtx'][g][0] == round(b['hmtx'][g][0] / sb) * sa, f'{out}: advance of {g}'
        assert a['hmtx'][g][0] % sa == 0, f'{out}: advance of {g} not whole pixels'
        xMin = getattr(a['glyf'][g], 'xMin', 0) if a['glyf'][g].numberOfContours > 0 else 0
        assert a['hmtx'][g][1] == xMin, f'{out}: left side bearing of {g}'
        nLsb += b['hmtx'][g][1] != a['hmtx'][g][1]
    assert a['hhea'].ascent % sa == 0 and -a['hhea'].descent % sa == 0, out
    assert a['post'].isFixedPitch == b['post'].isFixedPitch == 1
    assert a['name'].getDebugName(1) == family and a['name'].getDebugName(0) == 'Public domain font.  Share and enjoy.'
    # a second run gives the same file
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([sys.executable, '-I', p, bdf, os.path.join(d, out), family, style], check=True, capture_output=True)
        assert open(os.path.join(d, out), 'rb').read() == open(dst, 'rb').read(), out + ': not the same file again'
    print('wrote', out, '(every glyph\'s pixels, advances and character map as', consed + ';', nLsb, 'left side bearings put right; units per em', a['head'].unitsPerEm, ')')

# 4. every letter's pixels, from the BDF, in the font's cell (baseline at the ascent): one bit per
#    pixel, the cell's first column in bit 0
import importlib.util
sys.dont_write_bytecode = True   # (no __pycache__ in tools/)
spec = importlib.util.spec_from_file_location('bdf2ttf_cowkit', p)
bdf2ttf = importlib.util.module_from_spec(spec); spec.loader.exec_module(bdf2ttf)
codes = list(range(32, 127)) + list(range(160, 256))   # as bdf2ttf.py's
out = [HEADER,
       '// fixed_fonts_bitmaps.h -- CowKit 0.16.4: made by tools/move_from_consed/move_fonts.py from',
       "// misc-fixed's 9x15.bdf and 7x13B.bdf (public domain: \"Public domain font.  Share and enjoy.\"):",
       "// every letter of CowKit's two fonts, as X draws it, in the font's cell (its width and height,",
       '// the baseline at the ascent); one row per entry, the first column in bit 0.  For',
       '// fixed_fonts_test.cpp.',
       '#ifndef COWKIT_MOTIF_TESTS_FIXED_FONTS_BITMAPS_H', '#define COWKIT_MOTIF_TESTS_FIXED_FONTS_BITMAPS_H', '']
for bdf, name in [(BDF9, '9x15'), (BDF7, '7x13B')]:
    fb_w, fb_h, fb_xoff, fb_yoff, glyphs = bdf2ttf.parse_bdf(bdf)
    ascent = fb_h + fb_yoff
    ident = 'x' + name
    out.append(f'// {name}: cell {fb_w} x {fb_h}, ascent {ascent}')
    out.append(f'struct FixedFontBitmap{ident} {{ unsigned short usCode; unsigned short ausRows[ {fb_h} ]; }};')
    out.append(f'const int nFixedFontCell{ident}[ 3 ] = {{ {fb_w}, {fb_h}, {ascent} }};   // width, height, ascent')
    out.append(f'const FixedFontBitmap{ident} aFixedFontBitmaps{ident}[] = {{')
    n = 0
    for code in codes:
        g = glyphs.get(code)
        if g is None: continue
        assert g['dwidth'] == fb_w
        cell = [0] * fb_h
        nbits = ((g['bw'] + 7) // 8) * 8
        for r, rowval in enumerate(g['rows']):
            y = ascent - (g['byoff'] + g['bh']) + r
            for bit in range(g['bw']):
                if (rowval >> (nbits - 1 - bit)) & 1:
                    x = g['bxoff'] + bit
                    assert 0 <= x < fb_w and 0 <= y < fb_h, (name, code)
                    cell[y] |= 1 << x
        out.append('   { %d, { %s } },' % (code, ', '.join('0x%x' % v for v in cell)))
        n += 1
    out.append('};')
    out.append(f'const int nFixedFontBitmaps{ident} = {n};')
    out.append('')
out += ['#endif', '']
open(os.path.join(DST, 'cowkit_motif/tests/fixed_fonts_bitmaps.h'), 'w', encoding='utf-8').write('\n'.join(out))
print('wrote cowkit_motif/tests/fixed_fonts_bitmaps.h')
