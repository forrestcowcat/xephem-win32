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
/* rottext_w.cpp: see rottext_w.h.  54, requested by Forrest Cowcat.  The arithmetic, the floats and
 * the bitmaps (one bit per pixel, most significant first) are rotated.cpp's. */

#include <math.h>
#include <string.h>

#include <vector>

#include "drawlist_w.h"
#include "rottext_w.h"

#ifndef M_PI
#define	M_PI	3.14159265358979323846
#endif

namespace {

struct Bits {
    int w = 0, h = 0, bw = 0;		/* bw: bytes per row */
    std::vector<unsigned char> d;
    Bits (int nw, int nh) : w(nw), h(nh), bw((nw-1)/8+1), d((size_t)(((nw-1)/8+1)*nh)) {}
    int
    get (int x, int y) const		/* past the end of a row: the next one's, as the original */
    {
	size_t i = (size_t)(y*bw + x/8);
	return (i < d.size() && (d[i] & 128>>(x%8)) > 0);
    }
    void set (int x, int y) { d[(size_t)(y*bw + x/8)] |= (unsigned char)(128>>(x%8)); }
};

std::vector<std::string>
sections (const char *text, int align)
{
	std::vector<std::string> v (1);

	for (const char *p = text; *p; p++)
	    if (align != RT_NONE && *p == '\n') {
		if (p[1])
		    v.push_back (std::string());
	    } else
		v.back() += *p;
	return (v);
}

/* XRotMagnifyImage: bilinear interpolation */
Bits
magnified (const Bits &in, float magnify)
{
	int cols_in = in.w, rows_in = in.h;
	int cols_out = (int)((float)cols_in*magnify);
	int rows_out = (int)((float)rows_in*magnify);
	Bits out (cols_out, rows_out);
	float mag_inv = (float)(1./magnify);
	float x, y = 0;

	for (int j2 = 0; j2 < rows_out; j2++) {
	    int j = (int)y;
	    x = 0;
	    for (int i2 = 0; i2 < cols_out; i2++) {
		int i = (int)x;
		float u, t;
		int z1, z2, z3, z4;

		if (i == cols_in-1 && j != rows_in-1) {		/* right edge */
		    t = 0;
		    u = y-(float)j;
		    z1 = in.get (i, j);
		    z2 = z1;
		    z3 = in.get (i, j+1);
		    z4 = z3;
		} else if (i != cols_in-1 && j == rows_in-1) {	/* top edge */
		    t = x-(float)i;
		    u = 0;
		    z1 = in.get (i, j);
		    z2 = in.get (i+1, j);
		    z3 = z2;
		    z4 = z1;
		} else if (i == cols_in-1 && j == rows_in-1) {	/* top right corner */
		    u = 0;
		    t = 0;
		    z1 = in.get (i, j);
		    z2 = z3 = z4 = z1;
		} else {					/* somewhere `safe' */
		    t = x-(float)i;
		    u = y-(float)j;
		    z1 = in.get (i, j);
		    z2 = in.get (i+1, j);
		    z3 = in.get (i+1, j+1);
		    z4 = in.get (i, j+1);
		}

		/* if interpolated value is greater than 0.5, set bit */
		if (((1-t)*(1-u)*(float)z1 + t*(1-u)*(float)z2 + t*u*(float)z3 + (1-t)*u*(float)z4) > 0.5)
		    out.set (i2, j2);
		x += mag_inv;
	    }
	    y += mag_inv;
	}
	return (out);
}

bool
is_left (int a)
{
	return (a == RT_TLEFT || a == RT_MLEFT || a == RT_BLEFT || a == RT_NONE);
}

bool
is_centre (int a)
{
	return (a == RT_TCENTRE || a == RT_MCENTRE || a == RT_BCENTRE);
}

/* XRotDrawHorizontalString */
void
horizontal (XCanvas &cv, const XPen &gc, const std::string &font, int x, int y, const char *text, int align)
{
	std::vector<std::string> s = sections (text, align);
	XFontInfo fi = XCanvas::font (font);
	int height = fi.ascent + fi.descent, nl = (int)s.size();
	int xp, yp;
	XPen p = gc;

	p.font = font;
	if (align == RT_TLEFT || align == RT_TCENTRE || align == RT_TRIGHT)
	    yp = y + fi.ascent;
	else if (align == RT_MLEFT || align == RT_MCENTRE || align == RT_MRIGHT)
	    yp = y - nl*height/2 + fi.ascent;
	else if (align == RT_BLEFT || align == RT_BCENTRE || align == RT_BRIGHT)
	    yp = y - nl*height + fi.ascent;
	else
	    yp = y;
	for (const std::string &l : s) {
	    XTextExtent e = XCanvas::textExtents (font, l.c_str(), (int)l.size());
	    if (is_left (align))
		xp = x;
	    else if (is_centre (align))
		xp = x - e.rbearing/2;
	    else
		xp = x - e.rbearing;
	    cv.drawString (p, xp, yp, l.c_str(), (int)l.size());
	    yp += height;
	}
}

/* 54: the same place and size with the canvas's text engine (modern fonts), which turns outlines
 * instead of bitmaps; false: there is none, or the font stays X's */
bool
turned (XCanvas &cv, const XPen &gc, const std::string &font, double angled, double mag, int x, int y, const char *text,
    int align)
{
	if (!XCanvas::textEngine())
	    return (false);
	std::vector<std::string> s = sections (text, align);
	XFontInfo fi = XCanvas::font (font);
	const double a = angled*M_PI/180, c = cos(a), si = sin(a);
	const double height = (fi.ascent + fi.descent)*mag, asc = fi.ascent*mag, nl = (double)s.size();
	double yl = align == RT_TLEFT || align == RT_TCENTRE || align == RT_TRIGHT ? asc :
		    align == RT_MLEFT || align == RT_MCENTRE || align == RT_MRIGHT ? asc - nl*height/2 :
		    align == RT_NONE ? 0 : asc - nl*height;
	XPen p = gc;

	p.font = font;
	for (const std::string &l : s) {
	    double w = XCanvas::textExtents (font, l.c_str(), (int)l.size()).rbearing*mag;
	    double xl = is_left (align) ? 0 : is_centre (align) ? -w/2 : -w;
	    if (!cv.drawTextTurned (p, x + (int)floor(xl*c + yl*si + .5), y + (int)floor(-xl*si + yl*c + .5), l.c_str(),
									(int)l.size(), angled, mag))
		return (false);
	    yl += height;
	}
	return (true);
}

} // namespace

static void
rt_screen (XCanvas &cv, const XPen &gc, const std::string &font, double angled, double mag, int x, int y,
    const char *text, int align)
{
	float magnify = (float)mag, angle = (float)angled;

	if (!text || !*text)
	    return;

	/* manipulate angle to 0<=angle<360 degrees */
	angle = (float)(floor(angle*100+.5)/100.);
	while (angle < 0)
	    angle += 360;
	while (angle >= 360)
	    angle -= 360;
	angle = (float)(angle * (M_PI/180));

	/* horizontal text made easy */
	if (angle == 0. && magnify == 1.) {
	    horizontal (cv, gc, font, x, y, text, align);
	    return;
	}

	if (turned (cv, gc, font, angled, mag, x, y, text, align))
	    return;

	/* XRotCreateTextItem: the text drawn horizontally, magnified, then turned about its centre */
	std::vector<std::string> s = sections (text, align);
	XFontInfo fi = XCanvas::font (font);
	int height = fi.ascent + fi.descent, max_width = 0;
	for (size_t i = 0; i < s.size(); i++) {
	    XTextExtent e = XCanvas::textExtents (font, s[i].c_str(), (int)s[i].size());
	    if (i == 0 || e.rbearing > max_width)
		max_width = e.rbearing;
	}
	int cols_in = max_width, rows_in = (int)s.size()*height;
	if (cols_in <= 0 || rows_in <= 0)
	    return;				/* nothing to see */

	XCanvas canvas (cols_in, rows_in);
	XPen one;
	one.fg = 1;
	one.bg = 0;
	one.font = font;
	int yl = fi.ascent;
	for (const std::string &l : s) {
	    XTextExtent e = XCanvas::textExtents (font, l.c_str(), (int)l.size());
	    int xl = is_left (align) ? 0 : is_centre (align) ? (max_width - e.rbearing)/2 : max_width - e.rbearing;
	    canvas.drawString (one, xl, yl, l.c_str(), (int)l.size());
	    yl += height;
	}
	Bits in (cols_in, rows_in);
	for (int j = 0; j < rows_in; j++)
	    for (int i = 0; i < cols_in; i++)
		if (canvas.pixel (i, j) & 1)
		    in.set (i, j);

	float sin_angle = (float)sin((double)angle);
	float cos_angle = (float)cos((double)angle);
	int old_rows_in = rows_in;
	if (magnify != 1.) {
	    in = magnified (in, magnify);
	    cols_in = (int)((float)cols_in*magnify);
	    rows_in = (int)((float)rows_in*magnify);
	}

	/* how big will rotated text be ? */
	int cols_out = (int)(fabs((double)((float)rows_in*sin_angle)) + fabs((double)((float)cols_in*cos_angle)) + 0.99999) + 2;
	int rows_out = (int)(fabs((double)((float)rows_in*cos_angle)) + fabs((double)((float)cols_in*sin_angle)) + 0.99999) + 2;
	if (cols_out%2 == 0)
	    cols_out++;
	if (rows_out%2 == 0)
	    rows_out++;
	Bits out (cols_out, rows_out);

	/* vertical distance from centre */
	float dj = (float)(0.5-(float)rows_out/2);
	float xl, xr, xinc;

	/* where abouts does text actually lie in rotated image? */
	if (angle == 0 || angle == M_PI/2 || angle == M_PI || angle == 3*M_PI/2) {
	    xl = 0;
	    xr = (float)cols_out;
	    xinc = 0;
	} else if (angle < M_PI) {
	    xl = (float)(cols_out/2.+ (dj-(float)rows_in/(2*cos_angle))/tan((double)angle)-2);
	    xr = (float)(cols_out/2.+ (dj+(float)rows_in/(2*cos_angle))/tan((double)angle)+2);
	    xinc = (float)(1./tan((double)angle));
	} else {
	    xl = (float)(cols_out/2.+ (dj+(float)rows_in/(2*cos_angle))/tan((double)angle)-2);
	    xr = (float)(cols_out/2+ (dj-(float)rows_in/(2*cos_angle))/tan((double)angle)+2);	/* whole, as there */
	    xinc = (float)(1./tan((double)angle));
	}

	/* loop through all relevent bits in rotated image */
	for (int j = 0; j < rows_out; j++) {
	    float di = (float)(((xl<0)?0:(int)xl)+0.5-(float)cols_out/2);
	    for (int i = ((xl<0)?0:(int)xl); i < ((xr>=(float)cols_out)?cols_out:(int)xr); i++) {
		/* rotate coordinates */
		int it = (int)(cols_in/2. + ( di*cos_angle + dj*sin_angle));
		int jt = (int)(rows_in/2. - (-di*sin_angle + dj*cos_angle));
		/* set pixel if required */
		if (it >= 0 && it < cols_in && jt >= 0 && jt < rows_in && in.get (it, jt))
		    out.set (i, rows_out-j-1);
		di += 1;
	    }
	    dj += 1;
	    xl += xinc;
	    xr += xinc;
	}

	/* XRotPaintAlignedString: which point (hot_x, hot_y) relative to bitmap centre coincides
	 * with user's specified point? */
	float hot_x, hot_y;
	if (align == RT_TLEFT || align == RT_TCENTRE || align == RT_TRIGHT)
	    hot_y = (float)old_rows_in/2*magnify;
	else if (align == RT_MLEFT || align == RT_MCENTRE || align == RT_MRIGHT)
	    hot_y = 0;
	else if (align == RT_BLEFT || align == RT_BCENTRE || align == RT_BRIGHT)
	    hot_y = -(float)old_rows_in/2*magnify;
	else
	    hot_y = -((float)old_rows_in/2-(float)fi.descent)*magnify;
	if (is_left (align))
	    hot_x = -(float)max_width/2*magnify;
	else if (is_centre (align))
	    hot_x = 0;
	else
	    hot_x = (float)max_width/2*magnify;
	float hot_xp = hot_x*cos_angle - hot_y*sin_angle;
	float hot_yp = hot_x*sin_angle + hot_y*cos_angle;

	/* where should top left corner of bitmap go ? */
	int xp = x-(int)((float)cols_out/2 +hot_xp);
	int yp = y-(int)((float)rows_out/2 -hot_yp);

	/* paint text using stipple technique: here a clip mask, least significant bit first */
	std::vector<unsigned char> xbm (out.d.size());
	for (size_t i = 0; i < xbm.size(); i++)
	    for (int b = 0; b < 8; b++)
		if (out.d[i] & (128 >> b))
		    xbm[i] |= (unsigned char)(1 << b);
	XPen p;
	p.fg = gc.fg;
	p.bg = gc.bg;
	p.function = gc.function;
	p.planeMask = gc.planeMask;
	cv.fillRectangleMasked (p, xp, yp, cols_out, rows_out, xbm.data(), cols_out, rows_out, xp, yp);
}

void
rt_draw (XCanvas &cv, const XPen &gc, const std::string &font, double angle, double mag, int x, int y,
    const char *text, int align)
{
	XPen p = gc;

	rt_screen (cv, gc, font, angle, mag, x, y, text, align);

	/* XPSRotDrawAlignedString's other half: into the file, if this is being printed */
	p.font = font;
	xps::turned (cv, p, angle, mag, x, y, text, align == RT_MLEFT ? PSOut::AT_MLEFT : align == RT_MRIGHT ? PSOut::AT_MRIGHT :
	    align == RT_BLEFT ? PSOut::AT_BLEFT : align == RT_BCENTRE ? PSOut::AT_BCENTRE :
	    align == RT_TLEFT ? PSOut::AT_TLEFT : PSOut::AT_TCENTRE);
}
