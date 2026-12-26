/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt, Win32 + GDI in cowkit_x11/win32). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// text.cpp -- [patched] CowKit 0.37.17 (tier 3a-M6), requested by Forrest Cowcat.
// XDrawString(16) and XDrawImageString(16) by the X server's rules, with the X fonts' own bitmaps
// (core/fonts.cpp, core/fontdata.inc): the glyphs of one call are put into a depth-1 surface, and the
// backend fills the text's box through it (PaintState::textMask) -- with the GC's function, fill style,
// tile / stipple, plane mask, clip rectangles and clip mask, as for any fill.  So text comes out as the
// X server draws it on every backend, and a backend needs no fonts (tier 3a: GDI with no Qt).
//  - PolyText (XDrawString): each character's glyph at the pen, the pen moved by its width.
//  - ImageText (XDrawImageString): first the box (x, y - font ascent, the sum of the widths, font ascent +
//    descent) in the background, then the glyphs in the foreground, both GXcopy and FillSolid whatever
//    the GC says; the plane mask and clipping still apply (X protocol, ImageText8).
//  - A character the font does not have is drawn as the font's default character (0: a box, for these
//    fonts); with no default character it is skipped and moves nothing (X protocol, "Font").
#include "cowx11.h"

#include <vector>

namespace cowx11 {

namespace {

be::Surface glyphSurface = nullptr;   // depth 1; grows, never shrinks (only textMaskW x textMaskH counts)
int glyphW = 0, glyphH = 0;

const GlyphInfo* glyphOf(const GlyphFontData* f, unsigned code)
{
    if (code < 256 && f->glyphs[code].exists)
        return &f->glyphs[code];
    if (f->defaultChar >= 0 && f->defaultChar < 256 && f->glyphs[f->defaultChar].exists)
        return &f->glyphs[f->defaultChar];
    return nullptr;
}

bool ensureGlyphSurface(int w, int h)
{
    if (glyphSurface && w <= glyphW && h <= glyphH)
        return true;
    int nw = w > glyphW ? w : glyphW, nh = h > glyphH ? h : glyphH;
    if (!glyphSurface) {
        glyphSurface = be::newSurface(nw, nh, 1);
        if (!glyphSurface)
            return false;
    } else {
        be::resizeSurface(glyphSurface, nw, nh, 0);
    }
    glyphW = nw;
    glyphH = nh;
    return true;
}

}  // namespace

void drawText(const be::PaintState& st, int x, int y, const uint16_t* codes, int n, bool imageText)
{
    const GlyphFontData* f = static_cast<const GlyphFontData*>(st.font);
    if (!f || n <= 0 || st.clipAll)
        return;
    // where each glyph goes, and the box round all of them (drawable coordinates)
    struct Placed { const GlyphInfo* g; int left, top; };
    std::vector<Placed> placed;
    placed.reserve((size_t)n);
    int pen = x, bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
    bool any = false;
    for (int i = 0; i < n; ++i) {
        const GlyphInfo* gi = glyphOf(f, codes[i]);   // [patched] 0.37.21: was g (MSVC C4459)
        if (!gi)
            continue;
        if (gi->w > 0 && gi->h > 0) {
            Placed p = { gi, pen + gi->xoff, y - (gi->yoff + gi->h) };
            placed.push_back(p);
            if (!any) {
                bx0 = p.left; by0 = p.top; bx1 = p.left + gi->w; by1 = p.top + gi->h;
                any = true;
            } else {
                if (p.left < bx0) bx0 = p.left;
                if (p.top < by0) by0 = p.top;
                if (p.left + gi->w > bx1) bx1 = p.left + gi->w;
                if (p.top + gi->h > by1) by1 = p.top + gi->h;
            }
        }
        pen += gi->width;
    }
    if (imageText && pen > x) {
        be::PaintState back = st;
        back.function = GXcopy;
        back.fillStyle = FillSolid;
        back.fg = st.bg;
        be::Rect r = { x, y - f->ascent, pen - x, f->ascent + f->descent };
        be::fillRects(back, &r, 1);
    }
    if (!any)
        return;
    const int bw = bx1 - bx0, bh = by1 - by0;
    if (!ensureGlyphSurface(bw, bh))
        return;
    // the glyphs' bits into the depth-1 surface (0 / 1 values, row by row)
    std::vector<uint32_t> bits((size_t)bw * (size_t)bh, 0u);
    bool overlap = false;
    for (const Placed& p : placed) {
        const int stride = (p.g->w + 7) / 8;
        const unsigned char* rows = f->bits + p.g->offset;
        for (int r = 0; r < p.g->h; ++r)
            for (int c = 0; c < p.g->w; ++c)
                if (rows[r * stride + (c >> 3)] & (0x80u >> (c & 7))) {
                    uint32_t& b = bits[(size_t)(p.top - by0 + r) * (size_t)bw + (size_t)(p.left - bx0 + c)];
                    overlap = overlap || b;
                    b = 1u;
                }
    }
    // [patched] 0.37.35.02, found while porting XEphem (Times Italic 14 under GXxor, tests/xcanvas_test.cpp
    // against Xvfb): XDrawString's glyphs go one by one on the server (fb/fbglyph.c fbPolyGlyphBlt,
    // mi/miglblt.c miPolyGlyphBlt), so where the ink of two glyphs meets (italics) the pixel gets the GC's
    // function twice.  With GXcopy that is the same as once; otherwise each glyph is filled on its own.
    // (Image text: the server fills the box, then the glyphs with GXcopy -- once is right.)
    if (overlap && !imageText && st.function != GXcopy) {
        for (const Placed& p : placed) {
            const int stride = (p.g->w + 7) / 8;
            const unsigned char* rows = f->bits + p.g->offset;
            const int w = p.g->w, h = p.g->h;
            std::vector<uint32_t> gb((size_t)w * (size_t)h, 0u);
            for (int r = 0; r < h; ++r)
                for (int c = 0; c < w; ++c)
                    if (rows[r * stride + (c >> 3)] & (0x80u >> (c & 7)))
                        gb[(size_t)r * (size_t)w + (size_t)c] = 1u;
            be::PaintState gs;
            gs.surface = glyphSurface;
            gs.noClip = true;
            gs.function = GXcopy;
            gs.planeMask = 1;
            be::putPixels(gs, 0, 0, w, h, gb.data());
            be::PaintState fill = st;
            fill.textMask = glyphSurface;
            fill.textMaskX = st.ox + p.left;
            fill.textMaskY = st.oy + p.top;
            fill.textMaskW = w;
            fill.textMaskH = h;
            be::Rect box = { p.left, p.top, w, h };
            be::fillRects(fill, &box, 1);
        }
        return;
    }
    be::PaintState gs;
    gs.surface = glyphSurface;
    gs.noClip = true;
    gs.function = GXcopy;
    gs.planeMask = 1;
    be::putPixels(gs, 0, 0, bw, bh, bits.data());
    be::PaintState fill = st;
    if (imageText) {
        fill.function = GXcopy;
        fill.fillStyle = FillSolid;
    }
    fill.textMask = glyphSurface;
    fill.textMaskX = st.ox + bx0;
    fill.textMaskY = st.oy + by0;
    fill.textMaskW = bw;
    fill.textMaskH = bh;
    be::Rect box = { bx0, by0, bw, bh };
    be::fillRects(fill, &box, 1);
}

void textShutdown()
{
    if (glyphSurface)
        be::freeSurface(glyphSurface);
    glyphSurface = nullptr;
    glyphW = glyphH = 0;
}

}  // namespace cowx11
