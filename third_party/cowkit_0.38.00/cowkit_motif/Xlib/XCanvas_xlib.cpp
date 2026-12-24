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
/* XCanvas_xlib.cpp: the class of XCanvas.h drawn by X itself: each call is the Xlib call of the same
 * name on a pixmap, the pixels are fetched with XGetImage.  CowKit 0.37.35.04, requested by Forrest Cowcat
 * ("win32 的还要能混接 x11").  Linked instead of XCanvas.cpp (COWKIT_MOTIF_XCANVAS=XLIB) with cowkit_x11
 * on Windows, so a native program can draw through the same libX11 as a Motif one; or with the
 * system's libX11 and a real X server.  Needs a 24-bit TrueColor screen, which cowkit_x11's is.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

#include <cowkit_motif/Xlib/XCanvas.h>

namespace cowkit::motif {

namespace {

Display *
display (void)
{
	static Display *d;

	if (!d) {
	    d = XOpenDisplay (NULL);
	    if (!d) {
		std::fprintf (stderr, "XCanvas: can not open the X display\n");
		std::exit (1);
	    }
	}
	return (d);
}

XFontStruct *
openf (const std::string &name)
{
	static std::map<std::string, XFontStruct *> open;
	std::string n = name.empty() ? "fixed" : name;

	auto it = open.find (n);
	if (it != open.end())
	    return (it->second);
	XFontStruct *f = XLoadQueryFont (display(), n.c_str());
	if (!f && n != "fixed")
	    f = openf ("fixed");
	return (open[n] = f);
}

/* the picture, and one GC that takes each pen's state */
struct Surf {
    Pixmap pm = 0;
    int w = 0, h = 0;
    GC gc = NULL;
    std::vector<uint32_t> px;		/* what pixels() handed out */
    bool stale = true;
};

Surf *S (void *p) { return (static_cast<Surf *>(p)); }

void
drawable (Surf *s, int w, int h, uint32_t fill)
{
	Display *d = display();
	Pixmap pm = XCreatePixmap (d, DefaultRootWindow (d), (unsigned)(w > 0 ? w : 1), (unsigned)(h > 0 ? h : 1), 24);
	XGCValues v;

	v.graphics_exposures = False;
	v.foreground = fill;
	if (!s->gc)
	    s->gc = XCreateGC (d, pm, GCGraphicsExposures, &v);
	v.function = GXcopy;
	v.plane_mask = AllPlanes;
	v.fill_style = FillSolid;
	v.clip_mask = None;
	XChangeGC (d, s->gc, GCForeground | GCFunction | GCPlaneMask | GCFillStyle | GCClipMask, &v);
	XFillRectangle (d, pm, s->gc, 0, 0, (unsigned)(w > 0 ? w : 1), (unsigned)(h > 0 ? h : 1));
	if (s->pm) {
	    XCopyArea (d, s->pm, pm, s->gc, 0, 0, (unsigned)(s->w > 0 ? s->w : 1), (unsigned)(s->h > 0 ? s->h : 1), 0, 0);
	    XFreePixmap (d, s->pm);
	}
	s->pm = pm;
	s->w = w;
	s->h = h;
	s->stale = true;
}

/* the GC for a pen */
GC
gc (Surf *s, const XPen &p)
{
	Display *d = display();
	XGCValues v;
	unsigned long m = GCForeground | GCBackground | GCFunction | GCPlaneMask | GCLineWidth | GCLineStyle |
	    GCCapStyle | GCJoinStyle | GCFillStyle | GCFillRule | GCArcMode | GCDashList | GCDashOffset | GCClipMask |
	    GCClipXOrigin | GCClipYOrigin;
	XFontStruct *f = openf (p.font);

	v.foreground = p.fg & 0xffffff;
	v.background = p.bg & 0xffffff;
	v.function = p.function;
	v.plane_mask = p.planeMask == 0xffffffff ? AllPlanes : p.planeMask;
	v.line_width = p.lineWidth;
	v.line_style = p.lineStyle;
	v.cap_style = p.capStyle;
	v.join_style = p.joinStyle;
	v.fill_style = p.fillStyle;
	v.fill_rule = p.fillRule;
	v.arc_mode = p.arcMode;
	v.dashes = (char)p.dashLength;
	v.dash_offset = p.dashOffset;
	v.clip_mask = None;
	v.clip_x_origin = v.clip_y_origin = 0;
	if (f) {
	    v.font = f->fid;
	    m |= GCFont;
	}
	XChangeGC (d, s->gc, m, &v);
	if (p.clipped) {
	    XRectangle r = {(short)p.cx, (short)p.cy, (unsigned short)(p.cw > 0 ? p.cw : 0),
						(unsigned short)(p.ch > 0 ? p.ch : 0)};
	    XSetClipRectangles (d, s->gc, 0, 0, &r, p.cw > 0 && p.ch > 0 ? 1 : 0, Unsorted);
	}
	s->stale = true;
	return (s->gc);
}

std::vector<XPoint>
points (const std::vector<int> &xy)
{
	std::vector<XPoint> p;

	for (size_t i = 0; i + 1 < xy.size(); i += 2)
	    p.push_back (XPoint {(short)xy[i], (short)xy[i+1]});
	return (p);
}

std::vector<XRectangle>
rects (const std::vector<int> &v)
{
	std::vector<XRectangle> r;

	for (size_t i = 0; i + 3 < v.size(); i += 4)
	    r.push_back (XRectangle {(short)v[i], (short)v[i+1], (unsigned short)v[i+2], (unsigned short)v[i+3]});
	return (r);
}

std::vector<XArc>
arcs (const std::vector<int> &v)
{
	std::vector<XArc> r;

	for (size_t i = 0; i + 5 < v.size(); i += 6)
	    r.push_back (XArc {(short)v[i], (short)v[i+1], (unsigned short)v[i+2], (unsigned short)v[i+3],
							(short)v[i+4], (short)v[i+5]});
	return (r);
}

} // namespace

#define	D	display()
#define	PM	S(surf)->pm
#define	U(v)	((unsigned)(v))

XCanvas::XCanvas (int w, int h)
{
	surf = new Surf;
	if (w > 0 && h > 0)		/* else at the first resize: no X before it is needed */
	    drawable (S (surf), w, h, 0);
}

XCanvas::~XCanvas ()
{
	Surf *s = S (surf);

	if (s->pm)
	    XFreePixmap (D, s->pm);
	if (s->gc)
	    XFreeGC (D, s->gc);
	delete s;
}

void XCanvas::resize (int w, int h, uint32_t fill) { drawable (S (surf), w, h, fill); }
int XCanvas::width (void) const { return (S (surf)->w); }
int XCanvas::height (void) const { return (S (surf)->h); }

const uint32_t *
XCanvas::pixels (void) const
{
	Surf *s = S (surf);

	if (s->stale && s->w > 0 && s->h > 0) {
	    s->px.resize ((size_t)s->w*(size_t)s->h);
	    XImage *im = XGetImage (D, s->pm, 0, 0, U(s->w), U(s->h), AllPlanes, ZPixmap);
	    if (im) {
		for (int y = 0; y < s->h; y++)
		    for (int x = 0; x < s->w; x++)
			s->px[(size_t)y*(size_t)s->w + (size_t)x] = im->bits_per_pixel == 32 ?
			    ((const uint32_t *)(const void *)(im->data + y*im->bytes_per_line))[x] & 0xffffff :
			    (uint32_t)(XGetPixel (im, x, y) & 0xffffff);
		XDestroyImage (im);
	    }
	    s->stale = false;
	}
	return (s->px.data());
}

const cowkit::graphics::Scene *XCanvas::scene (void) const { return (NULL); }
void *XCanvas::beginCoverage (const XPen &, int, int, int, int, const uint8_t *) { return (NULL); }
void XCanvas::endCoverage (void *) {}

void
XCanvas::readback (int x, int y, int w, int h, std::vector<uint32_t> &px) const
{
	px.assign ((size_t)w*(size_t)h, 0);
	XImage *im = XGetImage (D, S (surf)->pm, x, y, U(w), U(h), AllPlanes, ZPixmap);
	if (!im)
	    return;
	for (int j = 0; j < h; j++)
	    for (int i = 0; i < w; i++)
		px[(size_t)j*(size_t)w + (size_t)i] = (uint32_t)(XGetPixel (im, i, j) & 0xffffff);
	XDestroyImage (im);
}

uint32_t
XCanvas::pixel (int x, int y) const
{
	if (x < 0 || y < 0 || x >= width() || y >= height())
	    return (0);
	return (pixels()[(size_t)y*(size_t)width() + (size_t)x]);
}

void
XCanvas::fillRectangle (const XPen &p, int x, int y, int w, int h)
{
	XFillRectangle (D, PM, gc (S (surf), p), x, y, U(w), U(h));
}

void
XCanvas::fillRectangles (const XPen &p, const std::vector<int> &v)
{
	std::vector<XRectangle> r = rects (v);

	XFillRectangles (D, PM, gc (S (surf), p), r.data(), (int)r.size());
}

void
XCanvas::drawRectangle (const XPen &p, int x, int y, int w, int h)
{
	XDrawRectangle (D, PM, gc (S (surf), p), x, y, U(w), U(h));
}

void
XCanvas::drawRectangles (const XPen &p, const std::vector<int> &v)
{
	std::vector<XRectangle> r = rects (v);

	XDrawRectangles (D, PM, gc (S (surf), p), r.data(), (int)r.size());
}

void
XCanvas::drawLine (const XPen &p, int x1, int y1, int x2, int y2)
{
	XDrawLine (D, PM, gc (S (surf), p), x1, y1, x2, y2);
}

void
XCanvas::drawLines (const XPen &p, const std::vector<int> &xy, int mode)
{
	std::vector<XPoint> q = points (xy);

	XDrawLines (D, PM, gc (S (surf), p), q.data(), (int)q.size(), mode);
}

void
XCanvas::drawSegments (const XPen &p, const std::vector<int> &v)
{
	std::vector<XSegment> s;

	for (size_t i = 0; i + 3 < v.size(); i += 4)
	    s.push_back (XSegment {(short)v[i], (short)v[i+1], (short)v[i+2], (short)v[i+3]});
	XDrawSegments (D, PM, gc (S (surf), p), s.data(), (int)s.size());
}

void
XCanvas::drawPoint (const XPen &p, int x, int y)
{
	XDrawPoint (D, PM, gc (S (surf), p), x, y);
}

void
XCanvas::drawPoints (const XPen &p, const std::vector<int> &xy, int mode)
{
	std::vector<XPoint> q = points (xy);

	XDrawPoints (D, PM, gc (S (surf), p), q.data(), (int)q.size(), mode);
}

void
XCanvas::drawArc (const XPen &p, int x, int y, int w, int h, int a1, int a2)
{
	XDrawArc (D, PM, gc (S (surf), p), x, y, U(w), U(h), a1, a2);
}

void
XCanvas::drawArcs (const XPen &p, const std::vector<int> &v)
{
	std::vector<XArc> a = arcs (v);

	XDrawArcs (D, PM, gc (S (surf), p), a.data(), (int)a.size());
}

void
XCanvas::fillArc (const XPen &p, int x, int y, int w, int h, int a1, int a2)
{
	XFillArc (D, PM, gc (S (surf), p), x, y, U(w), U(h), a1, a2);
}

void
XCanvas::fillArcs (const XPen &p, const std::vector<int> &v)
{
	std::vector<XArc> a = arcs (v);

	XFillArcs (D, PM, gc (S (surf), p), a.data(), (int)a.size());
}

void
XCanvas::fillPolygon (const XPen &p, const std::vector<int> &xy, int shape, int mode)
{
	std::vector<XPoint> q = points (xy);

	XFillPolygon (D, PM, gc (S (surf), p), q.data(), (int)q.size(), shape, mode);
}

void
XCanvas::drawString (const XPen &p, int x, int y, const char *s, int n)
{
	if (engineText (p, x, y, s, n, false))
	    return;
	XDrawString (D, PM, gc (S (surf), p), x, y, s, n);
}

void
XCanvas::drawImageString (const XPen &p, int x, int y, const char *s, int n)
{
	if (engineText (p, x, y, s, n, true))
	    return;
	XDrawImageString (D, PM, gc (S (surf), p), x, y, s, n);
}

void
XCanvas::putImage (const XPen &p, int x, int y, int w, int h, const uint32_t *px)
{
	Display *d = D;
	int scr = DefaultScreen (d);

	if (w <= 0 || h <= 0)
	    return;
	XImage *im = XCreateImage (d, DefaultVisual (d, scr), 24, ZPixmap, 0,
			(char *)const_cast<uint32_t *>(px), U(w), U(h), 32, w*4);
	if (!im)
	    return;
	const uint32_t one = 1;
	im->byte_order = *(const char *)&one ? LSBFirst : MSBFirst;
	XInitImage (im);
	XPutImage (d, PM, gc (S (surf), p), im, 0, 0, x, y, U(w), U(h));
	im->data = NULL;		/* the caller's */
	XDestroyImage (im);
}

void
XCanvas::copyArea (const XPen &p, const XCanvas &from, int sx, int sy, int w, int h, int dx, int dy)
{
	if (w > 0 && h > 0 && S (from.surf)->pm)
	    XCopyArea (D, S (from.surf)->pm, PM, gc (S (surf), p), sx, sy, U(w), U(h), dx, dy);
}

void
XCanvas::fillRectangleMasked (const XPen &p, int x, int y, int w, int h, const unsigned char *xbm,
								int mw, int mh, int mx, int my)
{
	Display *d = D;
	Pixmap m = XCreateBitmapFromData (d, PM, (const char *)xbm, U(mw), U(mh));
	GC g = gc (S (surf), p);

	XSetClipMask (d, g, m);
	XSetClipOrigin (d, g, mx, my);
	XFillRectangle (d, PM, g, x, y, U(w), U(h));
	XFreePixmap (d, m);
}

XFontInfo
XCanvas::font (const std::string &name)
{
	XFontInfo i;
	/* a name of its own first: openf falls back to fixed */
	XFontStruct *f = XLoadQueryFont (D, name.empty() ? "fixed" : name.c_str());

	i.name = name;
	i.ok = f != NULL;
	if (f)
	    XFreeFont (D, f);
	f = openf (name);
	if (f) {
	    i.ascent = f->ascent;
	    i.descent = f->descent;
	    i.maxAscent = f->max_bounds.ascent;
	    i.maxDescent = f->max_bounds.descent;
	    i.maxWidth = f->max_bounds.width;
	}
	if (XTextEngine *te = textEngine(); te && i.ok)
	    (void) te->font (name, i);
	return (i);
}

XTextExtent
XCanvas::textExtents (const std::string &font, const char *s, int n)
{
	XTextExtent e;
	if (XTextEngine *te = textEngine(); te && te->extents (font, s, n, e))
	    return (e);
	XCharStruct c;
	XFontStruct *f = openf (font);

	if (!f)
	    return (e);
	XTextExtents (f, s, n, &e.direction, &e.ascent, &e.descent, &c);
	e.lbearing = c.lbearing;
	e.rbearing = c.rbearing;
	e.width = c.width;
	e.cascent = c.ascent;
	e.cdescent = c.descent;
	return (e);
}

std::vector<std::string>
XCanvas::fontNames (const std::string &pattern)
{
	int n = 0;
	char **l = XListFonts (D, pattern.c_str(), 99999, &n);
	std::vector<std::string> v;

	for (int i = 0; i < n; i++)
	    v.push_back (l[i]);
	if (l)
	    XFreeFontNames (l);
	std::sort (v.begin(), v.end());
	return (v);
}

bool
XCanvas::parseColor (const char *spec, uint32_t &rgb)
{
	Display *d = D;
	XColor c;

	if (!spec || !XParseColor (d, DefaultColormap (d, DefaultScreen (d)), spec, &c))
	    return (false);
	rgb = ((uint32_t)(c.red >> 8) << 16) | ((uint32_t)(c.green >> 8) << 8) | (uint32_t)(c.blue >> 8);
	return (true);
}

} // namespace cowkit::motif
