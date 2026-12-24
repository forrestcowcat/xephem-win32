/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* drawlist_w.cpp: see drawlist_w.h.  49, requested by Forrest Cowcat.
 * Each case is drawlist_x.cpp's, with the X call replaced by the XCanvas call of the same name.
 */

#include <algorithm>
#include <math.h>
#include <stdint.h>
#include <vector>

#include "drawlist_w.h"

/* ps.cpp: RGB -> HSV, all [0..1) */
void
dlw_toHSV (double r, double g, double b, double *hp, double *sp, double *vp)
{
	double min, max, diff;
	double h, s, v;

	max = fmax (fmax (r, g), b);
	min = fmin (fmin (r, g), b);
	diff = max - min;
	v = max;
	s = max != 0 ? diff/max : 0;
	if (s == 0)
	    h = 0;
	else {
	    double rc = (max - r)/diff;
	    double gc = (max - g)/diff;
	    double bc = (max - b)/diff;
	    if (r == max)
		h = bc - gc;
	    else if (g == max)
		h = 2 + rc - bc;
	    else
		h = 4 + gc - rc;
	    if (h < 0)
		h += 6;
	    h /= 6;
	}

	*hp = h;
	*sp = s;
	*vp = v;
}

/* ps.cpp: HSV -> RGB, all [0..1) */
void
dlw_toRGB (double h, double s, double v, double *rp, double *gp, double *bp)
{
	double r, g, b;
	double f, p, q, t;
	int i;

	if (v == 0)
	    r = g = b = 0.0;
	else if (s == 0)
	    r = g = b = v;
	else {
	    h *= 6;
	    i = (int)floor(h);
	    f = h - i;
	    p = v * (1.0 - s);
	    q = v * (1.0 - s * f);
	    t = v * (1.0 - s * (1.0 - f));

	    switch (i) {
	    default: /* FALLTHRU */
	    case 0: r = v; g = t; b = p; break;
	    case 1: r = q; g = v; b = p; break;
	    case 2: r = p; g = v; b = t; break;
	    case 3: r = p; g = q; b = v; break;
	    case 4: r = t; g = p; b = v; break;
	    case 5: r = v; g = p; b = q; break;
	    }
	}

	*rp = r;
	*gp = g;
	*bp = b;
}

/* ps.cpp haloCache: the colour 40% as bright.  XQueryColor gives each 8-bit component c as c*257;
 * XAllocColor on a 24-bit TrueColor screen keeps the top 8 bits of each 16-bit value (checked
 * against Xvfb by tests/drawlist_w_test.cpp) */
uint32_t
dlw_halo (uint32_t rgb)
{
	double r = (double)(((rgb >> 16) & 0xff)*257)/65535.0;
	double g = (double)(((rgb >> 8) & 0xff)*257)/65535.0;
	double b = (double)((rgb & 0xff)*257)/65535.0;
	double h, s, v;

	dlw_toHSV (r, g, b, &h, &s, &v);
	v *= 0.40;
	dlw_toRGB (h, s, v, &r, &g, &b);
	unsigned R = (unsigned)(int)(r*65535), G = (unsigned)(int)(g*65535), B = (unsigned)(int)(b*65535);
	R >>= 8; G >>= 8; B >>= 8;
	return ((R << 16) | (G << 8) | B);
}

/* ps.cpp x_fill_circle: small dots from bitmaps, else XFillArc */
void
dlw_fill_circle (XCanvas &cv, const XPen &p, int x, int y, int diam)
{
	static const unsigned char star2_bits[] = {
	   0x03, 0x03};
	static const unsigned char star3_bits[] = {
	   0x07, 0x07, 0x07};
	static const unsigned char star4_bits[] = {
	   0x06, 0x0f, 0x0f, 0x06};
	static const unsigned char star5_bits[] = {
	   0x0e, 0x1f, 0x1f, 0x1f, 0x0e};
	static const unsigned char star6_bits[] = {
	   0x1e, 0x3f, 0x3f, 0x3f, 0x3f, 0x1e};
	static const unsigned char star7_bits[] = {
	   0x1c, 0x3e, 0x7f, 0x7f, 0x7f, 0x3e, 0x1c};
	static const unsigned char star8_bits[] = {
	   0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c};
	static const unsigned char star9_bits[] = {
	   0x38, 0x00, 0xfe, 0x00, 0xfe, 0x00, 0xff, 0x01, 0xff, 0x01, 0xff,
	   0x01, 0xfe, 0x00, 0xfe, 0x00, 0x38, 0x00};
	static const unsigned char star10_bits[] = {
	   0x78, 0x00, 0xfe, 0x01, 0xfe, 0x01, 0xff, 0x03, 0xff, 0x03, 0xff,
	   0x03, 0xff, 0x03, 0xfe, 0x01, 0xfe, 0x01, 0x78, 0x00};
	static const unsigned char star11_bits[] = {
	   0xf8, 0x00, 0xfe, 0x03, 0xfe, 0x03, 0xff, 0x07, 0xff, 0x07, 0xff,
	   0x07, 0xff, 0x07, 0xff, 0x07, 0xfe, 0x03, 0xfe, 0x03, 0xf8, 0x00};
	static const unsigned char star12_bits[] = {
	   0xf0, 0x00, 0xfe, 0x07, 0xfe, 0x07, 0xfe, 0x07, 0xff, 0x0f, 0xff,
	   0x0f, 0xff, 0x0f, 0xff, 0x0f, 0xfe, 0x07, 0xfe, 0x07, 0xfe, 0x07,
	   0xf0, 0x00};
	static const unsigned char *star_bits[] = {
	    NULL, NULL, star2_bits, star3_bits, star4_bits, star5_bits, star6_bits, star7_bits,
	    star8_bits, star9_bits, star10_bits, star11_bits, star12_bits,
	};
	const int npms = (int)(sizeof(star_bits)/sizeof(star_bits[0]));

	if (diam < 1)
	    return;
	if (diam < 2) {
	    cv.drawPoint (p, x, y);
	    return;
	}
	if (diam >= npms) {
	    cv.fillArc (p, x, y, diam, diam, 0, 360*64);
	    return;
	}
	cv.fillRectangleMasked (p, x, y, diam, diam, star_bits[diam], diam, diam, x, y);
}

/* ps.cpp x_drawstar: a star with a dimmed halo; gc1 is a fresh GC (XCreateGC with no values) */
void
dlw_drawstar (XCanvas &cv, const XPen &p, int x, int y, int diam)
{
	if (diam <= 0)
	    return;
	if (diam == 1) {
	    cv.drawPoint (p, x, y);
	    return;
	}
	if (diam == 2) {
	    cv.drawPoint (p, x+1, y+1);
	    return;
	}

	XPen gc1;
	gc1.fg = dlw_halo (p.fg);
	gc1.bg = 1;			/* a new GC's: foreground 0, background 1 */

	switch (diam) {
	case 3:
	    cv.fillRectangle (gc1, x, y, 3, 2);
	    cv.drawLine (p, x+1, y, x+1, y+1);
	    break;
	case 4:
	    x += 1;
	    y += 1;
	    diam -= 1;
	    cv.fillArc (p, x, y, diam, diam, 0, 360*64);
	    cv.drawArc (gc1, x, y, diam, diam, 0, 360*64);
	    break;
	default:
	    cv.fillArc (p, x, y, diam, diam, 0, 360*64);
	    cv.drawArc (gc1, x, y, diam, diam, 0, 360*64);
	}
}

/* drawlist_x.cpp put_image */
static void
put_image (const DLOp &op, const DLWTarget &t)
{
	std::vector<uint32_t> px ((size_t)(op.w > 0 ? op.w : 0) * (op.h > 0 ? op.h : 0));
	int sz = op.w;

	for (int y = 0; y < op.h; y++)
	    for (int x = 0; x < op.w; x++) {
		int i = op.img[(size_t)y*sz + x];
		uint32_t p = i < 0 ? t.imgbg : t.imgpix[i];
		if (i >= 0 && op.bgidx >= 0 && p == t.imgpix[op.bgidx])
		    p = t.imgbg;
		px[(size_t)y*sz + x] = p & 0xffffff;
	    }
	t.cv->putImage (t.pens[op.color], op.x, op.y, op.w, op.h, px.data());
}

/* XArc / XRectangle / XPoint keep shorts, as drawlist_x.cpp hands them over */
static std::vector<int>
arcs (const std::vector<int> &pts)
{
	std::vector<int> v (pts.size()/6*6);
	for (size_t i = 0; i < v.size(); i += 6) {
	    v[i] = (short)pts[i];
	    v[i+1] = (short)pts[i+1];
	    v[i+2] = (unsigned short)pts[i+2];
	    v[i+3] = (unsigned short)pts[i+3];
	    v[i+4] = (short)pts[i+4];
	    v[i+5] = (short)pts[i+5];
	}
	return (v);
}

static std::vector<int>
shorts (const std::vector<int> &pts, size_t group)
{
	std::vector<int> v (pts.size()/group*group);
	for (size_t i = 0; i < v.size(); i++)
	    v[i] = (short)pts[i];
	return (v);
}

static std::vector<int>
rects (const std::vector<int> &pts)
{
	std::vector<int> v (pts.size()/4*4);
	for (size_t i = 0; i < v.size(); i += 4) {
	    v[i] = (short)pts[i];
	    v[i+1] = (short)pts[i+1];
	    v[i+2] = (unsigned short)pts[i+2];
	    v[i+3] = (unsigned short)pts[i+3];
	}
	return (v);
}

DLWPrint dlw_ps;

static bool
printing (const XCanvas &cv)
{
	return (dlw_ps.out && dlw_ps.cv == &cv);
}

/* X widens a pixel's 8 bits like this */
static PSColor
pscolor (uint32_t c)
{
	auto w = [] (uint32_t v) { return ((unsigned short)((v & 255)*257)); };

	return (PSColor{w (c >> 16), w (c >> 8), w (c)});
}

static PSPen
pspen (const XPen &p)
{
	PSPen q;

	q.c = pscolor (p.fg);
	q.paper = dlw_ps.paperset && (p.fg & 0xffffff) == (dlw_ps.papercolor & 0xffffff);
	q.dashed = p.lineStyle != 0;
	q.width = p.lineWidth;
	return (q);
}

/* find_psfont: the PostScript font of an X font, by its XLFD */
static bool
psfont (const std::string &font, std::string &ps, int &pixsz)
{
	XFontInfo f = XCanvas::font (font);
	std::string x = f.ok && !f.name.empty() ? f.name : font;
	int field = 0;

	for (char &c : x)
	    c = (char)tolower ((unsigned char)c);
	pixsz = 0;
	for (size_t i = 0; i < x.size(); i++)
	    if (x[i] == '-' && ++field == 7) {
		pixsz = atoi (x.c_str() + i + 1);
		break;
	    }
	if (pixsz <= 0)
	    pixsz = 12;		/* PSDEFSIZ */
	ps = PSOut::fontName (x.c_str(), x.find ("bold") != std::string::npos || x.find ("demi") != std::string::npos,
			x.find ("-o-") != std::string::npos || x.find ("-i-") != std::string::npos);
	return (true);
}

static void
psstring (const XPen &p, int x, int y, const char *s, int n)
{
	std::string f;
	int px;

	if (psfont (p.font, f, px))
	    dlw_ps.out->string (pspen (p), f.c_str(), px, x, y, s, n);
}

void
dlw_pspixmap (const XCanvas &cv, int w, int h, int64_t bg, bool black)
{
	if (!dlw_ps.out)
	    return;
	w = std::min (w, cv.width());		/* what there is of it (67: the weather map's size is fixed) */
	h = std::min (h, cv.height());
	dlw_ps.out->image (w, h, black, [&] (int x, int y) {
	    uint32_t c = cv.pixel (x, y) & 0xffffff;
	    return (pscolor (bg >= 0 && c == ((uint32_t)bg & 0xffffff) ? 0xffffff : c));
	});
}

namespace xps {

void
fillRectangle (XCanvas &cv, const XPen &p, int x, int y, int w, int h)
{
	int r[] = {x, y, w, h};

	cv.fillRectangle (p, x, y, w, h);
	if (printing (cv))
	    dlw_ps.out->rects (pspen (p), r, 1, true);
}

void
drawRectangle (XCanvas &cv, const XPen &p, int x, int y, int w, int h)
{
	int r[] = {x, y, w, h};

	cv.drawRectangle (p, x, y, w, h);
	if (printing (cv))
	    dlw_ps.out->rects (pspen (p), r, 1, false);
}

void
drawLine (XCanvas &cv, const XPen &p, int x1, int y1, int x2, int y2)
{
	cv.drawLine (p, x1, y1, x2, y2);
	if (printing (cv))
	    dlw_ps.out->line (pspen (p), x1, y1, x2, y2);
}

void
drawLines (XCanvas &cv, const XPen &p, const std::vector<int> &xy, int mode)
{
	cv.drawLines (p, xy, mode);
	if (printing (cv))
	    dlw_ps.out->lines (pspen (p), xy.data(), (int)xy.size()/2, mode);
}

void
drawArc (XCanvas &cv, const XPen &p, int x, int y, int w, int h, int a1, int a2)
{
	int a[] = {x, y, w, h, a1, a2};

	cv.drawArc (p, x, y, w, h, a1, a2);
	if (printing (cv))
	    dlw_ps.out->arcs (pspen (p), a, 1, false);
}

void
fillArc (XCanvas &cv, const XPen &p, int x, int y, int w, int h, int a1, int a2)
{
	int a[] = {x, y, w, h, a1, a2};

	if (w == h && a2 == 360*64)
	    dlw_fill_circle (cv, p, x, y, w);
	else
	    cv.fillArc (p, x, y, w, h, a1, a2);
	if (printing (cv))
	    dlw_ps.out->arcs (pspen (p), a, 1, true);
}

void
fillArcs (XCanvas &cv, const XPen &p, const std::vector<int> &a)
{
	for (size_t i = 0; i + 5 < a.size(); i += 6)
	    if (a[i+2] == a[i+3] && a[i+5] == 360*64)
		dlw_fill_circle (cv, p, a[i], a[i+1], a[i+2]);
	    else
		cv.fillArc (p, a[i], a[i+1], a[i+2], a[i+3], a[i+4], a[i+5]);
	if (printing (cv))
	    dlw_ps.out->arcs (pspen (p), a.data(), (int)a.size()/6, true);
}

void
drawString (XCanvas &cv, const XPen &p, int x, int y, const char *s, int n)
{
	cv.drawString (p, x, y, s, n);
	if (printing (cv))
	    psstring (p, x, y, s, n);
}

void
ellipse (const XCanvas &cv, const XPen &p, const int e[7], bool fill)
{
	if (printing (cv))
	    dlw_ps.out->ellipse (pspen (p), e[0], e[1], e[2], (unsigned)e[3], (unsigned)e[4], e[5], e[6], fill);
}

void
turned (const XCanvas &cv, const XPen &p, double angle, double mag, int x, int y, const char *s, int align)
{
	std::string f;
	int px;

	if (printing (cv) && psfont (p.font, f, px))
	    dlw_ps.out->turned (pspen (p), f.c_str(), px, angle, mag, x, y, s, align);
}

} // namespace xps

/* a DrawList step's half of the file (drawlist_x.cpp's XPS* calls) */
static void
psop (const DLOp &op, const XPen &gc, int mode)
{
	PSOut &o = *dlw_ps.out;
	std::vector<int> v;

	switch (op.kind) {
	case DL_FILLRECT:
	    o.rects (pspen (gc), &(v = {op.x, op.y, op.w, op.h})[0], 1, true);
	    break;
	case DL_LINE:
	    o.line (pspen (gc), op.x, op.y, op.w, op.h);
	    break;
	case DL_LINES:
	    v = shorts (op.pts, 2);
	    o.lines (pspen (gc), v.data(), (int)v.size()/2, mode);
	    break;
	case DL_POINT:
	    o.points (pspen (gc), &(v = {op.x, op.y})[0], 1);
	    break;
	case DL_STAR:
	    o.star (pspen (gc), op.x, op.y, op.w);
	    break;
	case DL_STRING:
	    psstring (gc, op.x, op.y, op.text.data(), (int)op.text.size());
	    break;
	case DL_FILLARC:
	case DL_ARC:
	    o.arcs (pspen (gc), &(v = {op.x, op.y, op.w, op.h, op.a1, op.a2})[0], 1, op.kind == DL_FILLARC);
	    break;
	case DL_POINTS:
	    v = shorts (op.pts, 2);
	    o.points (pspen (gc), v.data(), (int)v.size()/2);
	    break;
	case DL_SEGMENTS:
	    v = shorts (op.pts, 4);
	    o.segments (pspen (gc), v.data(), (int)v.size()/4);
	    break;
	case DL_ARCS:
	case DL_FILLARCS:
	    v = arcs (op.pts);
	    o.arcs (pspen (gc), v.data(), (int)v.size()/6, op.kind == DL_FILLARCS);
	    break;
	case DL_RECTS:
	case DL_FILLRECTS:
	    v = rects (op.pts);
	    o.rects (pspen (gc), v.data(), (int)v.size()/4, op.kind == DL_FILLRECTS);
	    break;
	case DL_FILLPOLY:
	    v = shorts (op.pts, 2);
	    o.fillPoly (pspen (gc), v.data(), (int)v.size()/2, mode);
	    break;
	default:
	    break;
	}
}

void
dl_render_w (const DrawList &dl, const DLWTarget &t)
{
	XCanvas &cv = *t.cv;

	for (const DLOp &op : dl.ops) {
	    const XPen &gc = t.pens[op.color];
	    int mode = op.mode ? 1 : 0;

	    switch (op.kind) {
	    case DL_FILLRECT:
		cv.fillRectangle (gc, op.x, op.y, (unsigned)op.w, (unsigned)op.h);
		break;
	    case DL_LINE:
		cv.drawLine (gc, op.x, op.y, op.w, op.h);
		break;
	    case DL_LINES:
		cv.drawLines (gc, shorts (op.pts, 2), mode);
		break;
	    case DL_POINT:
		cv.drawPoint (gc, op.x, op.y);
		break;
	    case DL_STAR:
		dlw_drawstar (cv, gc, op.x, op.y, op.w);	/* XPSDrawStar */
		break;
	    case DL_STRING:
		cv.drawString (gc, op.x, op.y, op.text.data(), (int)op.text.size());
		break;
	    case DL_FILLARC:
		if (op.ps && (unsigned)op.w == (unsigned)op.h && op.a2 == 360*64)	/* XPSFillArc */
		    dlw_fill_circle (cv, gc, op.x, op.y, op.w);
		else
		    cv.fillArc (gc, op.x, op.y, (unsigned)op.w, (unsigned)op.h, op.a1, op.a2);
		break;
	    case DL_ARC:
		cv.drawArc (gc, op.x, op.y, (unsigned)op.w, (unsigned)op.h, op.a1, op.a2);
		break;
	    case DL_IMAGE:
		put_image (op, t);
		break;
	    case DL_PICK:
		t.lists[op.list].v.push_back (PickObj{op.obj, op.x, op.y});
		break;
	    case DL_PICKRESET:
		t.lists[op.list].reset();
		break;
	    case DL_HOOK:
		if (t.hook)
		    (*t.hook) (op, cv, t.hookarg);
		break;
	    case DL_POINTS:
		cv.drawPoints (gc, shorts (op.pts, 2), mode);
		break;
	    case DL_SEGMENTS:
		cv.drawSegments (gc, shorts (op.pts, 4));
		break;
	    case DL_ARCS:
		cv.drawArcs (gc, arcs (op.pts));
		break;
	    case DL_FILLARCS: {
		std::vector<int> a = arcs (op.pts);
		if (!op.ps) {
		    cv.fillArcs (gc, a);
		    break;
		}
		for (size_t i = 0; i < a.size(); i += 6)	/* XPSFillArcs: one by one */
		    if (a[i+2] == a[i+3] && a[i+5] == 360*64)
			dlw_fill_circle (cv, gc, a[i], a[i+1], a[i+2]);
		    else
			cv.fillArc (gc, a[i], a[i+1], a[i+2], a[i+3], a[i+4], a[i+5]);
		break;
		}
	    case DL_RECTS:
		cv.drawRectangles (gc, rects (op.pts));
		break;
	    case DL_FILLRECTS:
		cv.fillRectangles (gc, rects (op.pts));
		break;
	    case DL_FILLPOLY:
		cv.fillPolygon (gc, shorts (op.pts, 2), op.a1, mode);
		break;
	    }
	    if (op.ps && printing (cv))
		psop (op, gc, mode);
	}
}
