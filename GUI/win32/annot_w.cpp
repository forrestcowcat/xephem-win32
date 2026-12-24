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
/* annot_w.cpp: see annot_w.h */
#include "drawlist_w.h"
#include "viewres_w.h"
#include "annot_w.h"

#define	ALW	1			/* line linewidth */

Annots &
annots ()
{
	static Annots a;

	return (a);
}

XPen
annot_pen ()
{
	XPen p;

	p.fg = vr_color ("AnnoColor");
	p.font = vr_font ("AnnoFont");
	p.lineWidth = ALW;
	return (p);
}

void
annot_draw (const char *win, XCanvas &cv, const Annots::Conv &conv, int arg)
{
	XPen p;

	if (annots().list.empty())
	    return;
	p = annot_pen();
	annots().draw (win, conv, arg,
	    [&] (int x, int y, const std::string &s) { xps::drawString (cv, p, x, y, s.c_str(), (int)s.size()); },
	    [&] (int x1, int y1, int x2, int y2) { xps::drawLine (cv, p, x1, y1, x2, y2); });
}

int
annot_pixels (double *ap, double *bp, int *xp, int *yp, int w2x, int)
{
	if (w2x) {
	    *xp = (int)*ap;
	    *yp = (int)*bp;
	} else {
	    *ap = (double)*xp;
	    *bp = (double)*yp;
	}
	return (1);
}
