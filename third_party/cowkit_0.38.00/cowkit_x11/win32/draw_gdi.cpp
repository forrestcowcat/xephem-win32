/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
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
// draw_gdi.cpp -- [patched] CowKit 0.37.12 (tier 3a-M2), requested by Forrest Cowcat.  See draw_gdi.h.
// 0.37.12's pieces: surfaces as DIB sections; solid fills (every line of width 0 too: xraster.cpp
// picks the X server's pixels and hands them here as runs); CopyArea; Put/GetImage's pixels.  Each
// with all 16 GC functions and X's clip rectangles.
// [patched] 0.37.14 (tier 3a-M3), requested by Forrest Cowcat: the rest of what a fill and a copy can
// carry -- tiles (a pattern brush at the tile origin), stipples (transparent: MaskBlt with the
// stipple as the mask, the background raster operation leaving the pixel; opaque: a pattern brush of
// the foreground and background colours), clip masks (MaskBlt; with a stipple both masks together),
// plane masks (the planes left alone are put back afterwards from a copy, as X defines them), any GC
// function for PutImage, and CopyPlane (the plane as foreground / background colours, then a copy).
#include "draw_gdi.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#undef PaintState   // as in backend_win32.cpp

#include <algorithm>
#include <cstring>
#include <vector>

namespace cowx11 {
namespace be {
namespace gdi {

bool keepTopByte = false;

namespace {

enum { xGXcopy = 3, xGXnoop = 5, xFillSolid = 0, xFillTiled = 1, xFillStippled = 2, xFillOpaqueStippled = 3 };

// X's GC function (X.h: GXclear 0 .. GXset 15) as a ternary raster operation.  GDI's operation
// number is the result for P (or S) = 0xF0 (0xCC), D = 0xAA; the low word is Windows' own encoding
// of the same operation (the table in "Ternary Raster Operations").
const DWORD kPatRop[16] = {
    0x00000042,   // GXclear         0             BLACKNESS
    0x00A000C9,   // GXand           P & D         DPa
    0x00500325,   // GXandReverse    P & ~D        PDna
    0x00F00021,   // GXcopy          P             PATCOPY
    0x000A0329,   // GXandInverted   ~P & D        DPna
    0x00AA0029,   // GXnoop          D
    0x005A0049,   // GXxor           P ^ D         PATINVERT
    0x00FA0089,   // GXor            P | D         DPo
    0x000500A9,   // GXnor           ~(P | D)      DPon
    0x00A50065,   // GXequiv         ~(P ^ D)      PDxn
    0x00550009,   // GXinvert        ~D            DSTINVERT
    0x00F50225,   // GXorReverse     P | ~D        PDno
    0x000F0001,   // GXcopyInverted  ~P            Pn
    0x00AF0229,   // GXorInverted    ~P | D        DPno
    0x005F00E9,   // GXnand          ~(P & D)      DPan
    0x00FF0062,   // GXset           1             WHITENESS
};
const DWORD kSrcRop[16] = {
    0x00000042,   // GXclear                       BLACKNESS
    0x008800C6,   // GXand           S & D         SRCAND
    0x00440328,   // GXandReverse    S & ~D        SRCERASE
    0x00CC0020,   // GXcopy          S             SRCCOPY
    0x00220326,   // GXandInverted   ~S & D        DSna
    0x00AA0029,   // GXnoop          D
    0x00660046,   // GXxor           S ^ D         SRCINVERT
    0x00EE0086,   // GXor            S | D         SRCPAINT
    0x001100A6,   // GXnor           ~(S | D)      NOTSRCERASE
    0x00990066,   // GXequiv         ~(S ^ D)      DSxn
    0x00550009,   // GXinvert        ~D            DSTINVERT
    0x00DD0228,   // GXorReverse     S | ~D        SDno
    0x00330008,   // GXcopyInverted  ~S            NOTSRCCOPY
    0x00BB0226,   // GXorInverted    ~S | D        MERGEPAINT
    0x007700E6,   // GXnand          ~(S & D)      DSan
    0x00FF0062,   // GXset                         WHITENESS
};
const DWORD kRopDest = 0x00AA0029;   // D: what MaskBlt does where the mask is 0

// MaskBlt's two operations in one: foreground where the mask is 1, background where it is 0
DWORD rop4(DWORD fore, DWORD back) { return ((back << 8) & 0xFF000000u) | fore; }

COLORREF colorOf(uint32_t pixel)
{
    return RGB((pixel >> 16) & 0xff, (pixel >> 8) & 0xff, pixel & 0xff);
}

Surface* surf(be::Surface s) { return s ? of(s) : nullptr; }

int posMod(int a, int m) { int r = a % m; return r < 0 ? r + m : r; }

// the parts of r (surface coordinates) inside the clip rectangles and the surface, one call each
template <class F> void clipped(const PaintState& st, const Surface* d, RECT r, F f)
{
    RECT bounds = { 0, 0, d->width, d->height };
    if (!IntersectRect(&r, &r, &bounds))
        return;
    if (st.noClip) {
        f(r);
        return;
    }
    for (const Rect& c : st.clip) {
        RECT cr = { c.x, c.y, c.x + c.w, c.y + c.h }, piece;
        if (IntersectRect(&piece, &r, &cr))
            f(piece);
    }
}

void topByte(const Surface* d, const RECT& r)
{
    if (!keepTopByte)
        return;
    for (LONG y = r.top; y < r.bottom; ++y) {
        uint32_t* p = d->bits + (size_t)y * (size_t)d->width;
        for (LONG x = r.left; x < r.right; ++x)
            p[x] |= 0xff000000u;
    }
}

// (0.37.14) X's plane mask: the planes the mask leaves out keep their old values.  GDI has no plane
// mask, so the pixels a call may touch (box) are saved first and those planes put back after.
struct PlaneMask {
    const Surface* d;
    uint32_t keep = 0;      // planes to put back (0: none)
    RECT box = { 0, 0, 0, 0 };
    std::vector<uint32_t> old;
    PlaneMask(const PaintState& st, const Surface* surface, const RECT& b) : d(surface), box(b)
    {
        const uint32_t all = d->depth == 1 ? 1u : 0xffffffu;
        keep = ~st.planeMask & all;
        RECT bounds = { 0, 0, d->width, d->height };
        if (!keep || !IntersectRect(&box, &box, &bounds)) {
            keep = 0;
            return;
        }
        GdiFlush();
        const LONG w = box.right - box.left;
        old.resize((size_t)w * (size_t)(box.bottom - box.top));
        for (LONG y = box.top; y < box.bottom; ++y)
            std::memcpy(&old[(size_t)(y - box.top) * (size_t)w], d->bits + (size_t)y * (size_t)d->width + (size_t)box.left, (size_t)w * 4);
    }
    void restore()
    {
        if (!keep)
            return;
        GdiFlush();
        const LONG w = box.right - box.left;
        for (LONG y = box.top; y < box.bottom; ++y) {
            uint32_t* p = d->bits + (size_t)y * (size_t)d->width + (size_t)box.left;
            const uint32_t* o = &old[(size_t)(y - box.top) * (size_t)w];
            for (LONG x = 0; x < w; ++x)
                p[x] = (p[x] & ~keep) | (o[x] & keep);
        }
    }
};

RECT boundsOf(const PaintState& st, const Rect* r, int n)
{
    RECT b = { 0, 0, 0, 0 };
    bool any = false;
    for (int i = 0; i < n; ++i) {
        if (r[i].w <= 0 || r[i].h <= 0)
            continue;
        RECT a = { st.ox + r[i].x, st.oy + r[i].y, st.ox + r[i].x + r[i].w, st.oy + r[i].y + r[i].h };
        if (!any) b = a; else UnionRect(&b, &b, &a);
        any = true;
    }
    return b;
}

// (0.37.14) a monochrome mask for the piece p (surface coordinates): 1 where the call may draw --
// the stipple's 1 bits (transparent stipple) and / or the clip mask's 1 bits
// ([patched] 0.37.17, requested by Forrest Cowcat) and / or the text's glyph bits (PaintState::textMask)
HBITMAP maskFor(const PaintState& st, const RECT& p, bool useStipple)
{
    const Surface* stip = useStipple ? surf(st.stipple) : nullptr;
    const Surface* cm = surf(st.clipMask);
    const Surface* tm = surf(st.textMask);
    GdiFlush();   // 0.37.17: the masks' bits are read directly (the glyphs were just put there)
    const int w = p.right - p.left, h = p.bottom - p.top;
    const int stride = ((w + 15) / 16) * 2;   // CreateBitmap's rows: whole 16-bit words
    std::vector<uint8_t> bits((size_t)stride * (size_t)h, 0);
    for (int j = 0; j < h; ++j) {
        const int Y = p.top + j;
        for (int i = 0; i < w; ++i) {
            const int X = p.left + i;
            bool on = true;
            if (stip) {
                const int sx = posMod(X - (st.ox + st.tsx), stip->width), sy = posMod(Y - (st.oy + st.tsy), stip->height);
                on = (stip->bits[(size_t)sy * (size_t)stip->width + (size_t)sx] & 1u) != 0;
            }
            if (on && cm) {
                const int mx = X - st.clipMaskX, my = Y - st.clipMaskY;
                on = mx >= 0 && my >= 0 && mx < cm->width && my < cm->height &&
                     (cm->bits[(size_t)my * (size_t)cm->width + (size_t)mx] & 1u) != 0;
            }
            if (on && tm) {
                const int mx = X - st.textMaskX, my = Y - st.textMaskY;
                on = mx >= 0 && my >= 0 && mx < st.textMaskW && my < st.textMaskH && mx < tm->width && my < tm->height &&
                     (tm->bits[(size_t)my * (size_t)tm->width + (size_t)mx] & 1u) != 0;
            }
            if (on)
                bits[(size_t)j * (size_t)stride + (size_t)(i >> 3)] |= (uint8_t)(0x80u >> (i & 7));
        }
    }
    return CreateBitmap(w, h, 1, 1, bits.data());
}

// (0.37.14) the brush of a fill: the foreground colour, the tile, or an opaque stipple's two colours
// (a transparent stipple fills with the foreground through a mask, maskFor)
HBRUSH brushFor(const PaintState& st, const Surface* d)
{
    const Surface* pat = nullptr;
    if (st.fillStyle == xFillTiled)
        pat = surf(st.tile);
    else if (st.fillStyle == xFillOpaqueStippled)
        pat = surf(st.stipple);
    if (!pat)
        return CreateSolidBrush(colorOf(st.fg));
    GdiFlush();
    // a packed DIB (header + pixels, bottom-up as pattern brushes are made from) of the pattern
    const int w = pat->width, h = pat->height;
    std::vector<uint8_t> dib(sizeof(BITMAPINFOHEADER) + (size_t)w * (size_t)h * 4);
    // [patched] CowKit 0.37.40.00, requested by Forrest Cowcat ("警告没必要留着"): the header filled in a variable of its
    // own and copied in.  Writing it through a pointer into the vector made g++ 13 -O3 warn (-Warray-bounds: it
    // cannot see that the vector is that long); the bytes are the same.
    BITMAPINFOHEADER head;
    std::memset(&head, 0, sizeof head);
    head.biSize = sizeof(BITMAPINFOHEADER);
    head.biWidth = w;
    head.biHeight = h;
    head.biPlanes = 1;
    head.biBitCount = 32;
    head.biCompression = BI_RGB;
    std::memcpy(dib.data(), &head, sizeof head);
    uint32_t* px = reinterpret_cast<uint32_t*>(dib.data() + sizeof(BITMAPINFOHEADER));
    const bool stipple = st.fillStyle == xFillOpaqueStippled;
    const uint32_t mask = d->depth == 1 ? 1u : 0xffffffu;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const uint32_t v = pat->bits[(size_t)y * (size_t)w + (size_t)x];
            px[(size_t)(h - 1 - y) * (size_t)w + (size_t)x] = stipple ? ((v & 1u) ? st.fg : st.bg) & mask : v & 0xffffffu;
        }
    return CreateDIBPatternBrushPt(dib.data(), DIB_RGB_COLORS);
}

// the source part of a copy: s's (x0, y0, w, h) to the drawable's (dx, dy), clipped, by the GC's
// function, through the clip mask if there is one
void copyFrom(const PaintState& st, Surface* d, const Surface* s, int x0, int y0, int w, int h, int dx, int dy)
{
    int ddx = st.ox + dx, ddy = st.oy + dy;
    // the source rectangle cut to its surface (X's CopyArea leaves the destination alone where the
    // source has no pixels; the X side sends GraphicsExpose for those)
    if (x0 < 0) { ddx -= x0; w += x0; x0 = 0; }
    if (y0 < 0) { ddy -= y0; h += y0; y0 = 0; }
    w = std::min(w, s->width - x0);
    h = std::min(h, s->height - y0);
    if (w <= 0 || h <= 0)
        return;
    GdiFlush();
    const DWORD rop = kSrcRop[st.function];
    HDC dc = static_cast<HDC>(d->dc), sdc = static_cast<HDC>(s->dc);
    RECT a = { ddx, ddy, ddx + w, ddy + h };
    PlaneMask pm(st, d, a);
    // one BitBlt per clip piece; on one surface (scrolling) BitBlt itself takes care of the overlap
    clipped(st, d, a, [&](const RECT& p) {
        const int sx = x0 + (p.left - ddx), sy = y0 + (p.top - ddy);
        if (st.clipMask) {
            HBITMAP m = maskFor(st, p, false);
            MaskBlt(dc, p.left, p.top, p.right - p.left, p.bottom - p.top, sdc, sx, sy, m, 0, 0, rop4(rop, kRopDest));
            DeleteObject(m);
        } else {
            BitBlt(dc, p.left, p.top, p.right - p.left, p.bottom - p.top, sdc, sx, sy, rop);
        }
    });
    GdiFlush();
    pm.restore();
    clipped(st, d, a, [&](const RECT& p) { topByte(d, p); });
}

}  // namespace

Surface* create(int w, int h, int depth, uint32_t fillPixel)
{
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    BITMAPINFO bi;
    std::memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;   // top-down: row 0 first, as X and QImage
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bm = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bm || !bits)
        return nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) {
        DeleteObject(bm);
        return nullptr;
    }
    Surface* s = new Surface;
    s->dc = dc;
    s->bitmap = bm;
    s->oldBitmap = SelectObject(dc, bm);
    s->bits = static_cast<uint32_t*>(bits);
    s->width = w;
    s->height = h;
    s->depth = depth;
    const uint32_t v = (fillPixel & 0xffffffu) | (keepTopByte ? 0xff000000u : 0u);
    std::fill(s->bits, s->bits + (size_t)w * (size_t)h, v);
    return s;
}

void destroy(Surface* s)
{
    if (!s)
        return;
    GdiFlush();
    SelectObject(static_cast<HDC>(s->dc), static_cast<HGDIOBJ>(s->oldBitmap));
    DeleteDC(static_cast<HDC>(s->dc));
    DeleteObject(static_cast<HGDIOBJ>(s->bitmap));
    delete s;
}

bool resize(Surface* s, int w, int h, uint32_t fillPixel)
{
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (s->width == w && s->height == h)
        return true;
    Surface* n = create(w, h, s->depth, fillPixel);
    if (!n)
        return false;
    GdiFlush();
    const int cw = std::min(w, s->width), ch = std::min(h, s->height);
    for (int y = 0; y < ch; ++y)
        std::memcpy(n->bits + (size_t)y * (size_t)w, s->bits + (size_t)y * (size_t)s->width, (size_t)cw * 4);
    std::swap(*s, *n);   // s keeps its address (the owner's handle), n takes the old pixels away
    destroy(n);
    return true;
}

bool fillRects(const PaintState& st, const Rect* r, int n)
{
    Surface* d = surf(st.surface);
    if (!d || st.function < 0 || st.function > 15)
        return false;
    // (0.37.14) a tile or stipple that is not there: as before, the other drawing path decides
    if ((st.fillStyle == xFillTiled && !surf(st.tile)) ||
        ((st.fillStyle == xFillStippled || st.fillStyle == xFillOpaqueStippled) && !surf(st.stipple)))
        return false;
    if (st.clipAll || st.function == xGXnoop || n <= 0)
        return true;
    HDC dc = static_cast<HDC>(d->dc);
    HBRUSH brush = brushFor(st, d);
    if (!brush)
        return false;
    HGDIOBJ old = SelectObject(dc, brush);
    POINT oldOrg;
    if (st.fillStyle == xFillTiled || st.fillStyle == xFillOpaqueStippled) {
        // the pattern's (0, 0) at the GC's tile / stipple origin (drawable coordinates)
        const Surface* pat = surf(st.fillStyle == xFillTiled ? st.tile : st.stipple);
        SetBrushOrgEx(dc, posMod(st.ox + st.tsx, pat->width), posMod(st.oy + st.tsy, pat->height), &oldOrg);
    } else {
        SetBrushOrgEx(dc, 0, 0, &oldOrg);
    }
    const DWORD rop = kPatRop[st.function];
    const bool masked = st.fillStyle == xFillStippled || st.clipMask || st.textMask;   // 0.37.17: text
    const bool patterned = st.fillStyle == xFillTiled || st.fillStyle == xFillOpaqueStippled;
    PlaneMask pm(st, d, boundsOf(st, r, n));
    for (int i = 0; i < n; ++i) {
        if (r[i].w <= 0 || r[i].h <= 0)
            continue;
        RECT a = { st.ox + r[i].x, st.oy + r[i].y, st.ox + r[i].x + r[i].w, st.oy + r[i].y + r[i].h };
        clipped(st, d, a, [&](const RECT& p) {
            if (masked && patterned) {
                // a tile or opaque stipple through a clip mask: the pattern alone (PATCOPY) on a piece of its own,
                // then that piece through the mask as a source, with the GC function as a source operation --
                // the way XCopyArea through a clip mask goes.  (MaskBlt with a pattern brush lost the brush origin
                // under Wine.)  [patched] 0.37.22, requested by Forrest Cowcat: until now the GC function was done
                // with the pattern brush on a copy of the destination; on real Windows (2026-12-18, AMD, Windows'
                // own GDI) every operation that mixes the pattern with the destination (and, or, nor, equiv ...)
                // took the pattern one pixel to the right there -- PATCOPY and PATINVERT did not -- xfilltest 36
                // cases.  Only PATCOPY touches a pattern brush now.
                const int pw = p.right - p.left, ph = p.bottom - p.top;
                Surface* t = create(pw, ph, d->depth, 0);
                if (t) {
                    HDC tdc = static_cast<HDC>(t->dc);
                    HGDIOBJ tOld = SelectObject(tdc, brush);
                    const Surface* pat = surf(st.fillStyle == xFillTiled ? st.tile : st.stipple);
                    SetBrushOrgEx(tdc, posMod(st.ox + st.tsx - p.left, pat->width), posMod(st.oy + st.tsy - p.top, pat->height), nullptr);
                    BitBlt(tdc, 0, 0, pw, ph, nullptr, 0, 0, PATCOPY);
                    SelectObject(tdc, tOld);
                    GdiFlush();
                    HBITMAP m = maskFor(st, p, false);
                    MaskBlt(dc, p.left, p.top, pw, ph, tdc, 0, 0, m, 0, 0, rop4(kSrcRop[st.function], kRopDest));
                    DeleteObject(m);
                    destroy(t);
                }
            } else if (masked) {
                HBITMAP m = maskFor(st, p, st.fillStyle == xFillStippled);
                MaskBlt(dc, p.left, p.top, p.right - p.left, p.bottom - p.top, dc, p.left, p.top, m, 0, 0, rop4(rop, kRopDest));
                DeleteObject(m);
            } else {
                BitBlt(dc, p.left, p.top, p.right - p.left, p.bottom - p.top, nullptr, 0, 0, rop);
            }
        });
    }
    SetBrushOrgEx(dc, oldOrg.x, oldOrg.y, nullptr);
    SelectObject(dc, old);
    DeleteObject(brush);
    GdiFlush();
    pm.restore();
    if (keepTopByte)
        for (int i = 0; i < n; ++i) {
            RECT a = { st.ox + r[i].x, st.oy + r[i].y, st.ox + r[i].x + r[i].w, st.oy + r[i].y + r[i].h };
            clipped(st, d, a, [&](const RECT& p) { topByte(d, p); });
        }
    return true;
}

bool copyArea(const PaintState& st, be::Surface srcp, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy)
{
    Surface* d = surf(st.surface);
    Surface* s = surf(srcp);
    if (!d || !s || st.function < 0 || st.function > 15)
        return false;
    if (st.clipAll || st.function == xGXnoop || w <= 0 || h <= 0)
        return true;
    copyFrom(st, d, s, srcOx + sx, srcOy + sy, w, h, dx, dy);
    return true;
}

// (0.37.14) any GC function, plane mask and clip mask: the pixels become a source surface, then a copy
bool putPixels(const PaintState& st, int dx, int dy, int w, int h, const uint32_t* in)
{
    Surface* d = surf(st.surface);
    if (!d || st.function < 0 || st.function > 15)
        return false;
    if (st.clipAll || st.function == xGXnoop || w <= 0 || h <= 0)
        return true;
    const uint32_t all = d->depth == 1 ? 1u : 0xffffffu;
    if (st.function == xGXcopy && (st.planeMask & all) == all && !st.clipMask) {
        // the plain case, straight into the pixels
        GdiFlush();
        const uint32_t top = keepTopByte ? 0xff000000u : 0u;
        RECT a = { st.ox + dx, st.oy + dy, st.ox + dx + w, st.oy + dy + h };
        clipped(st, d, a, [&](const RECT& p) {
            for (LONG y = p.top; y < p.bottom; ++y) {
                const uint32_t* from = in + (size_t)(y - a.top) * (size_t)w + (size_t)(p.left - a.left);
                uint32_t* to = d->bits + (size_t)y * (size_t)d->width + (size_t)p.left;
                for (LONG x = 0; x < p.right - p.left; ++x)
                    to[x] = (from[x] & 0xffffffu) | top;
            }
        });
        return true;
    }
    Surface* src = create(w, h, d->depth, 0);
    if (!src)
        return false;
    for (size_t i = 0; i < (size_t)w * (size_t)h; ++i)
        src->bits[i] = in[i] & 0xffffffu;
    copyFrom(st, d, src, 0, 0, w, h, dx, dy);
    destroy(src);
    return true;
}

// (0.37.14) XCopyPlane: where the source has the plane, the foreground colour, elsewhere the
// background; then copied by the GC's function
bool copyPlane(const PaintState& st, be::Surface srcp, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane)
{
    Surface* d = surf(st.surface);
    Surface* s = surf(srcp);
    if (!d || !s || st.function < 0 || st.function > 15)
        return false;
    if (st.clipAll || st.function == xGXnoop || w <= 0 || h <= 0)
        return true;
    Surface* part = create(w, h, d->depth, 0);
    if (!part)
        return false;
    GdiFlush();
    const int x0 = srcOx + sx, y0 = srcOy + sy;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const int X = x0 + i, Y = y0 + j;
            // outside the source: 0, as Qt's QImage::copy gives (the plane is not set there)
            const uint32_t v = (X >= 0 && Y >= 0 && X < s->width && Y < s->height) ? s->bits[(size_t)Y * (size_t)s->width + (size_t)X] : 0u;
            part->bits[(size_t)j * (size_t)w + (size_t)i] = ((v & plane) ? st.fg : st.bg) & 0xffffffu;
        }
    copyFrom(st, d, part, 0, 0, w, h, dx, dy);
    destroy(part);
    return true;
}

void getPixels(be::Surface sp, int x, int y, int w, int h, uint32_t* out)
{
    Surface* s = surf(sp);
    GdiFlush();
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const int px = x + i, py = y + j;
            out[(size_t)j * (size_t)w + (size_t)i] = (s && px >= 0 && py >= 0 && px < s->width && py < s->height)
                ? (s->bits[(size_t)py * (size_t)s->width + (size_t)px] & 0xffffffu) : 0u;
        }
}

}  // namespace gdi
}  // namespace be
}  // namespace cowx11
