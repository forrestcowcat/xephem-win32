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
/* XCanvas_text.cpp: XCanvas's text by an XTextEngine instead of the X bitmap fonts: its coverage
 * mixed into the pixels.  The same for both XCanvas (memory, Xlib).  CowKit 0.37.35.06, requested
 * by Forrest Cowcat.
 */

#include <cowkit_motif/Xlib/XCanvas.h>

namespace cowkit::motif {

static XTextEngine *engine;

void XCanvas::setTextEngine (XTextEngine *e) { engine = e; }
XTextEngine *XCanvas::textEngine (void) { return (engine); }

bool
XCanvas::drawTextTurned (const XPen &p, int x, int y, const char *s, int n, double angle, double mag)
{
	XTextMask m;

	if (!engine || p.function != 3 || !engine->mask (p.font, s, n, angle, mag, m))
	    return (false);
	x += m.left;
	y += m.top;
	/* what of it is on the canvas */
	int x0 = x < 0 ? -x : 0, y0 = y < 0 ? -y : 0;
	int x1 = x + m.w > width() ? width() - x : m.w, y1 = y + m.h > height() ? height() - y : m.h;
	if (x1 <= x0 || y1 <= y0)
	    return (true);
	int w = x1 - x0, h = y1 - y0;
	std::vector<uint32_t> px;
	readback (x + x0, y + y0, w, h, px);
	for (int j = 0; j < h; j++)
	    for (int i = 0; i < w; i++) {
		unsigned a = m.a[(size_t)(j + y0)*(size_t)m.w + (size_t)(i + x0)];
		uint32_t &d = px[(size_t)j*(size_t)w + (size_t)i], r = 0;
		if (a == 0)
		    continue;
		for (int sh = 0; sh < 24; sh += 8) {
		    unsigned f = (p.fg >> sh) & 255, b = (d >> sh) & 255;
		    r |= ((f*a + b*(255 - a) + 127)/255) << sh;
		}
		d = r;
	    }
	void *c = beginCoverage (p, x, y, m.w, m.h, m.a.data());
	putImage (p, x + x0, y + y0, w, h, px.data());
	endCoverage (c);
	return (true);
}

bool
XCanvas::engineText (const XPen &p, int x, int y, const char *s, int n, bool image)
{
	if (!engine || p.function != 3)
	    return (false);
	if (image) {			/* its background first */
	    XTextExtent e;
	    if (!engine->extents (p.font, s, n, e))
		return (false);
	    XPen b = p;
	    b.fg = p.bg;
	    b.fillStyle = 0;
	    fillRectangle (b, x, y - e.ascent, e.width, e.ascent + e.descent);
	}
	return (drawTextTurned (p, x, y, s, n, 0, 1));
}

} // namespace cowkit::motif
