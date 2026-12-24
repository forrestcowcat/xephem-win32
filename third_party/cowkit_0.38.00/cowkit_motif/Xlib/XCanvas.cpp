/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
/* XCanvas.cpp: see XCanvas.h.  Each call is the matching cowkit_x11 Xlib file's call minus the
 * windows: the same choice of rasterizer (zero-width lines by xraster.cpp, wide ones by the X
 * server's mi code, rectangle outlines by mipolyrect's rules ...) on a surface of our own.
 * XEphem 49, in CowKit from 0.37.35.03, requested by Forrest Cowcat.
 */

#include <algorithm>
#include <stdint.h>
#include <string.h>
#include <map>

#include "cowx11.h"
#include "backend_draw.h"
#include "scenetap.h"
#include <cowkit_motif/Xlib/XCanvas.h>

using namespace cowx11;

namespace cowkit::motif {

namespace {

be::Surface S (void *p) { return (static_cast<be::Surface>(p)); }

/* fonts stay open: views ask for the same few again and again */
FontRec *
openf (const std::string &name)
{
	static std::map<std::string, FontRec *> open;
	std::string n = name.empty() ? "fixed" : name;

	auto it = open.find (n);
	if (it != open.end())
	    return (it->second);
	FontRec *f = openFont (n.c_str());
	if (!f && n != "fixed")
	    f = openf ("fixed");	/* as getXResFont: "using fixed" */
	return (open[n] = f);
}

be::PaintState
state (void *surf, const XPen &p)
{
	be::PaintState st;

	st.surface = S (surf);
	st.ox = st.oy = 0;
	st.noClip = !p.clipped;
	if (p.clipped) {
	    if (p.cw > 0 && p.ch > 0)
		st.clip.push_back (be::Rect {p.cx, p.cy, p.cw, p.ch});
	    else
		st.clipAll = true;
	}
	st.fg = p.fg & 0xffffff;
	st.bg = p.bg & 0xffffff;
	st.function = p.function;
	st.planeMask = p.planeMask;
	st.lineWidth = p.lineWidth;
	st.lineStyle = p.lineStyle;
	st.capStyle = p.capStyle;
	st.joinStyle = p.joinStyle;
	st.fillStyle = p.fillStyle;
	st.fillRule = p.fillRule;
	st.arcMode = p.arcMode;
	st.dashLength = p.dashLength;
	st.dashOffset = p.dashOffset;
	FontRec *f = openf (p.font);
	st.font = f ? f->font : defaultFont();
	return (st);
}

std::vector<be::Point>
points (const std::vector<int> &xy, int mode)
{
	std::vector<be::Point> p;
	int x = 0, y = 0;

	for (size_t i = 0; i + 1 < xy.size(); i += 2) {
	    if (mode == 1 && i > 0) {	/* CoordModePrevious */
		x += xy[i];
		y += xy[i+1];
	    } else {
		x = xy[i];
		y = xy[i+1];
	    }
	    p.push_back (be::Point {x, y});
	}
	return (p);
}

/* XPoint, XRectangle, XArc keep shorts: as the Motif player hands them over */
inline int s16 (int v) { return ((short)v); }
inline int u16 (int v) { return ((unsigned short)v); }

} // namespace

XCanvas::XCanvas (int w, int h)
{
	surf = be::newSurface (w, h, 24);
}

XCanvas::~XCanvas ()
{
	be::freeSurface (S (surf));
}

void XCanvas::resize (int w, int h, uint32_t fill) { be::resizeSurface (S (surf), w, h, fill); }
int XCanvas::width (void) const { return (be::surfaceWidth (S (surf))); }
int XCanvas::height (void) const { return (be::surfaceHeight (S (surf))); }
const uint32_t *XCanvas::pixels (void) const { return (be::surfaceBits (S (surf)).pixels); }

const cowkit::graphics::Scene *XCanvas::scene (void) const { return (scene::of (S (surf))); }

namespace {
struct Coverage {
    be::PaintState st;
    scene::Tap tap;
    explicit Coverage (const be::PaintState &s) : st(s), tap(st) {}
};
}

void *
XCanvas::beginCoverage (const XPen &p, int x, int y, int w, int h, const uint8_t *a)
{
	if (!scene::on())
	    return (NULL);
	Coverage *c = new Coverage (state (surf, p));
	c->tap.coverage (x, y, w, h, a);
	return (c);
}

void XCanvas::endCoverage (void *c) { delete (static_cast<Coverage *>(c)); }

void
XCanvas::readback (int x, int y, int w, int h, std::vector<uint32_t> &px) const
{
	const uint32_t *p = pixels() + (size_t)y*(size_t)width() + x;

	px.resize ((size_t)w*(size_t)h);
	for (int j = 0; j < h; j++, p += width())
	    memcpy (&px[(size_t)j*(size_t)w], p, (size_t)w*4);
}

uint32_t
XCanvas::pixel (int x, int y) const
{
	if (x < 0 || y < 0 || x >= width() || y >= height())
	    return (0);
	return (pixels()[(size_t)y*width() + x]);
}

void
XCanvas::fillRectangle (const XPen &p, int x, int y, int w, int h)
{
	be::Rect r = {s16 (x), s16 (y), u16 (w), u16 (h)};	/* the protocol's INT16 / CARD16, as libX11 sends them */

	be::fillRects (state (surf, p), &r, 1);
}

void
XCanvas::fillRectangles (const XPen &p, const std::vector<int> &v)
{
	std::vector<be::Rect> r;

	for (size_t i = 0; i + 3 < v.size(); i += 4)
	    r.push_back (be::Rect {s16 (v[i]), s16 (v[i+1]), u16 (v[i+2]), u16 (v[i+3])});
	be::fillRects (state (surf, p), r.data(), (int)r.size());
}

void
XCanvas::drawRectangle (const XPen &p, int x, int y, int w, int h)
{
	be::PaintState st = state (surf, p);
	be::Rect r = {s16 (x), s16 (y), u16 (w), u16 (h)};

	if (!drawRectangleOutlines (st, &r, 1))
	    miRectangles (st, &r, 1);
}

void
XCanvas::drawRectangles (const XPen &p, const std::vector<int> &v)
{
	be::PaintState st = state (surf, p);
	std::vector<be::Rect> r;

	for (size_t i = 0; i + 3 < v.size(); i += 4)
	    r.push_back (be::Rect {s16 (v[i]), s16 (v[i+1]), u16 (v[i+2]), u16 (v[i+3])});
	if (r.empty())
	    return;
	if (!drawRectangleOutlines (st, r.data(), (int)r.size()))
	    miRectangles (st, r.data(), (int)r.size());
}

void
XCanvas::drawLine (const XPen &p, int x1, int y1, int x2, int y2)
{
	be::PaintState st = state (surf, p);
	be::Seg s = {s16 (x1), s16 (y1), s16 (x2), s16 (y2)};

	if (st.lineWidth == 0)
	    drawZeroWidthSegments (st, &s, 1);
	else
	    miSegments (st, &s, 1);
}

void
XCanvas::drawLines (const XPen &p, const std::vector<int> &xy, int mode)
{
	if (xy.size() < 4)
	    return;			/* 0.37.35.15: an X server draws no line of one point (ProcPolyLine) */
	be::PaintState st = state (surf, p);
	std::vector<be::Point> pt = points (xy, mode);

	for (be::Point &q : pt) {
	    q.x = s16 (q.x);
	    q.y = s16 (q.y);
	}
	if (st.lineWidth == 0)
	    drawZeroWidthLines (st, pt.data(), (int)pt.size());
	else
	    miLines (st, pt.data(), (int)pt.size());
}

void
XCanvas::drawSegments (const XPen &p, const std::vector<int> &v)
{
	be::PaintState st = state (surf, p);
	std::vector<be::Seg> s;

	for (size_t i = 0; i + 3 < v.size(); i += 4)
	    s.push_back (be::Seg {s16 (v[i]), s16 (v[i+1]), s16 (v[i+2]), s16 (v[i+3])});
	if (st.lineWidth == 0)
	    drawZeroWidthSegments (st, s.data(), (int)s.size());
	else
	    miSegments (st, s.data(), (int)s.size());
}

void
XCanvas::drawPoint (const XPen &p, int x, int y)
{
	be::PaintState st = state (surf, p);
	be::Rect r = {s16 (x), s16 (y), 1, 1};

	st.fillStyle = 0;	/* PolyPoint does not use the fill style */
	be::fillRects (st, &r, 1);
}

void
XCanvas::drawPoints (const XPen &p, const std::vector<int> &xy, int mode)
{
	be::PaintState st = state (surf, p);
	std::vector<be::Rect> r;

	for (const be::Point &q : points (xy, mode))
	    r.push_back (be::Rect {s16 (q.x), s16 (q.y), 1, 1});
	st.fillStyle = 0;
	be::fillRects (st, r.data(), (int)r.size());
}

void
XCanvas::drawArc (const XPen &p, int x, int y, int w, int h, int a1, int a2)
{
	be::Arc a = {s16 (x), s16 (y), u16 (w), u16 (h), s16 (a1), s16 (a2)};

	miArcs (state (surf, p), &a, 1);
}

void
XCanvas::drawArcs (const XPen &p, const std::vector<int> &v)
{
	std::vector<be::Arc> a;

	for (size_t i = 0; i + 5 < v.size(); i += 6)
	    a.push_back (be::Arc {s16 (v[i]), s16 (v[i+1]), u16 (v[i+2]), u16 (v[i+3]), s16 (v[i+4]), s16 (v[i+5])});
	miArcs (state (surf, p), a.data(), (int)a.size());
}

void
XCanvas::fillArc (const XPen &p, int x, int y, int w, int h, int a1, int a2)
{
	be::Arc a = {s16 (x), s16 (y), u16 (w), u16 (h), s16 (a1), s16 (a2)};

	miFillArcs (state (surf, p), &a, 1);
}

void
XCanvas::fillArcs (const XPen &p, const std::vector<int> &v)
{
	std::vector<be::Arc> a;

	for (size_t i = 0; i + 5 < v.size(); i += 6)
	    a.push_back (be::Arc {s16 (v[i]), s16 (v[i+1]), u16 (v[i+2]), u16 (v[i+3]), s16 (v[i+4]), s16 (v[i+5])});
	miFillArcs (state (surf, p), a.data(), (int)a.size());
}

void
XCanvas::fillPolygon (const XPen &p, const std::vector<int> &xy, int shape, int mode)
{
	std::vector<be::Point> pt = points (xy, mode);

	(void)shape;	/* as cowkit_x11's XFillPolygon: the shape is only a hint */
	for (be::Point &q : pt) {
	    q.x = s16 (q.x);
	    q.y = s16 (q.y);
	}
	fillPolygonSpans (state (surf, p), pt.data(), (int)pt.size());
}

void
XCanvas::drawString (const XPen &p, int x, int y, const char *s, int n)
{
	if (engineText (p, x, y, s, n, false))
	    return;
	std::vector<uint16_t> c;

	for (int i = 0; i < n; i++)
	    c.push_back ((unsigned char)s[i]);
	drawText (state (surf, p), s16 (x), s16 (y), c.data(), (int)c.size(), false);
}

void
XCanvas::drawImageString (const XPen &p, int x, int y, const char *s, int n)
{
	if (engineText (p, x, y, s, n, true))
	    return;
	std::vector<uint16_t> c;

	for (int i = 0; i < n; i++)
	    c.push_back ((unsigned char)s[i]);
	drawText (state (surf, p), s16 (x), s16 (y), c.data(), (int)c.size(), true);
}

void
XCanvas::putImage (const XPen &p, int x, int y, int w, int h, const uint32_t *px)
{
	be::putPixels (state (surf, p), x, y, w, h, px);
}

void
XCanvas::copyArea (const XPen &p, const XCanvas &from, int sx, int sy, int w, int h, int dx, int dy)
{
	be::copyArea (state (surf, p), S (from.surf), 0, 0, sx, sy, w, h, dx, dy);
}

void
XCanvas::fillRectangleMasked (const XPen &p, int x, int y, int w, int h, const unsigned char *xbm,
								int mw, int mh, int mx, int my)
{
	be::Surface m = be::newSurface (mw, mh, 1);
	std::vector<uint32_t> bits ((size_t)mw*mh, 0u);
	int stride = (mw + 7)/8;

	for (int r = 0; r < mh; r++)
	    for (int c = 0; c < mw; c++)
		bits[(size_t)r*mw + c] = (xbm[r*stride + c/8] >> (c & 7)) & 1;
	be::PaintState ms;
	ms.surface = m;
	ms.noClip = true;
	ms.planeMask = 1;
	be::putPixels (ms, 0, 0, mw, mh, bits.data());

	be::PaintState st = state (surf, p);
	st.noClip = true;		/* a clip mask takes the place of clip rectangles */
	st.clipAll = false;
	st.clip.clear();
	st.clipMask = m;
	st.clipMaskX = mx;
	st.clipMaskY = my;
	be::Rect r = {x, y, w, h};
	be::fillRects (st, &r, 1);
	be::freeSurface (m);
}

XFontInfo
XCanvas::font (const std::string &name)
{
	XFontInfo fi;
	FontRec *f = openf (name);

	if (!f)
	    return (fi);
	const FontMetrics &m = f->metrics;
	fi.ok = true;
	fi.name = f->name;
	fi.ascent = m.ascent;
	fi.descent = m.descent;
	fi.maxWidth = m.maxWidth;
	for (size_t i = 0; i < m.ascents.size(); i++) {
	    if (m.ascents[i] > fi.maxAscent) fi.maxAscent = m.ascents[i];
	    if (m.descents[i] > fi.maxDescent) fi.maxDescent = m.descents[i];
	}
	if (XTextEngine *te = textEngine(); te && fi.ok)
	    (void) te->font (name, fi);
	return (fi);
}

/* XTextExtents (libX11's TextExt.c): characters the font lacks take the default character's
 * metrics, else count for nothing */
XTextExtent
XCanvas::textExtents (const std::string &name, const char *s, int n)
{
	XTextExtent e;
	if (XTextEngine *te = textEngine(); te && te->extents (name, s, n, e))
	    return (e);
	FontRec *f = openf (name);

	if (!f)
	    return (e);
	const FontMetrics &m = f->metrics;
	e.ascent = m.ascent;
	e.descent = m.descent;
	auto ci = [&](int c, int &w, int &lb, int &rb, int &as, int &de) {
	    if (c < m.firstChar || c > m.lastChar)
		return (false);
	    size_t i = (size_t)(c - m.firstChar);
	    w = m.widths[i]; lb = m.lbearings[i]; rb = m.rbearings[i]; as = m.ascents[i]; de = m.descents[i];
	    return (!(w == 0 && lb == 0 && rb == 0 && as == 0 && de == 0));
	};
	int nfound = 0;
	for (int i = 0; i < n; i++) {
	    int w, lb, rb, as, de;
	    if (!ci ((unsigned char)s[i], w, lb, rb, as, de) &&
			    (m.defaultChar < 0 || !ci (m.defaultChar, w, lb, rb, as, de)))
		continue;
	    if (nfound++ == 0) {
		e.lbearing = lb; e.rbearing = rb; e.width = w; e.cascent = as; e.cdescent = de;
	    } else {
		if (as > e.cascent) e.cascent = as;
		if (de > e.cdescent) e.cdescent = de;
		if (e.width + lb < e.lbearing) e.lbearing = e.width + lb;
		if (e.width + rb > e.rbearing) e.rbearing = e.width + rb;
		e.width += w;
	    }
	}
	return (e);
}

std::vector<std::string>
XCanvas::fontNames (const std::string &pattern)
{
	std::vector<std::string> v = listFonts (pattern.c_str(), -1);

	std::sort (v.begin(), v.end());
	return (v);
}

bool
XCanvas::parseColor (const char *spec, uint32_t &rgb)
{
	XColor c;

	if (!spec || !cowx11::parseColor (spec, &c))
	    return (false);
	rgb = ((uint32_t)(c.red >> 8) << 16) | ((uint32_t)(c.green >> 8) << 8) | (uint32_t)(c.blue >> 8);
	return (true);
}

} // namespace cowkit::motif
