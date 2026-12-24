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
/* xcanvas_selftest.cpp: XCanvas without any X (49, requested by Forrest Cowcat), for Windows.
 * Draws a fixed set of scenes -- every XCanvas call, all 16 GC functions, widths, dashes, clips,
 * XEphem's fonts, x_fill_circle's dots and x_drawstar's halos through the DrawList player -- and
 * checks a checksum of the pixels against the one Linux gets, where CowKit's xcanvas_test.cpp and
 * tests/drawlist_w_test.cpp show the same calls give the X server's pixels.  So a PASS on Windows
 * means the Windows build draws exactly what X draws.
 * usage: xcanvas_selftest [-print]
 */

#include <algorithm>
#include <initializer_list>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "drawlist_w.h"

static unsigned long long rng = 0x9E3779B97F4A7C15ULL;
static unsigned rnd (void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return ((unsigned)(rng >> 11)); }
static int ri (int lo, int hi) { return (lo + (int)(rnd() % (unsigned)(hi - lo + 1))); }

static const char *fonts[] = {
    "fixed", "6x10", "7x13bold", "9x15",
    "-b&h-lucidatypewriter-medium-r-normal-sans-10-100-75-75-m-60-iso8859-1",
    "-b&h-lucidatypewriter-medium-r-normal-sans-12-120-75-75-m-70-iso8859-1",
    "-adobe-helvetica-medium-r-normal--10-100-75-75-p-56-iso8859-1",
    "-adobe-helvetica-bold-r-normal--10-100-75-75-p-60-iso8859-1",
    "-adobe-times-medium-r-normal--10-100-75-75-p-54-iso8859-1",
    "-adobe-times-medium-i-normal--14-100-100-100-p-73-iso8859-1",
    "-adobe-symbol-medium-r-normal--10-100-75-75-p-61-adobe-fontspecific",
};

/* the checksum Linux gets (update with -print after a deliberate change, checked against X first) */
static const uint64_t EXPECTED = 0x1e32131a7898448dULL;

static uint64_t
fnv (uint64_t h, uint32_t v)
{
	for (int i = 0; i < 4; i++) {
	    h ^= (v >> (8*i)) & 0xff;
	    h *= 0x100000001b3ULL;
	}
	return (h);
}

int
main (int argc, char *argv[])
{
	bool print = argc > 1 && strcmp (argv[1], "-print") == 0;
	const int W = 160, H = 120;
	uint64_t h = 0xcbf29ce484222325ULL;

	for (int scene = 0; scene < 400; scene++) {
	    XCanvas cv (W, H);
	    XPen bgp;
	    bgp.fg = rnd() & 0xffffff;
	    cv.fillRectangle (bgp, 0, 0, W, H);
	    for (int k = 0; k < 12; k++) {
		XPen p;
		p.fg = rnd() & 0xffffff;
		p.bg = rnd() & 0xffffff;
		p.function = rnd() % 3 ? 3 : ri (0, 15);
		p.planeMask = rnd() % 5 ? 0xffffffffu : rnd();
		p.lineWidth = rnd() % 2 ? 0 : ri (1, 9);
		p.lineStyle = ri (0, 2);
		p.capStyle = ri (0, 3);
		p.joinStyle = ri (0, 2);
		p.fillRule = ri (0, 1);
		p.arcMode = ri (0, 1);
		p.dashLength = ri (1, 8);
		p.dashOffset = ri (0, 7);
		p.font = fonts[ri (0, 10)];
		if (rnd() % 4 == 0) {
		    p.clipped = true;
		    p.cx = ri (-10, W/2); p.cy = ri (-10, H/2); p.cw = ri (0, W); p.ch = ri (0, H);
		}
		std::vector<int> v;
		int n = ri (2, 7);
		auto X = [&]() { return (ri (-20, W + 20)); };
		auto Y = [&]() { return (ri (-20, H + 20)); };
		int a[6];	/* 71: drawn in the order GCC works out arguments, last first: MSVC's is another */
		auto A = [&](std::initializer_list<int> l) { std::copy (l.begin(), l.end(), a); };
		switch (ri (0, 13)) {
		case 0: A ({ri (0, 60), ri (0, 80), Y(), X()}); cv.fillRectangle (p, a[3], a[2], a[1], a[0]); break;
		case 1: A ({ri (0, 60), ri (0, 80), Y(), X()}); cv.drawRectangle (p, a[3], a[2], a[1], a[0]); break;
		case 2: A ({Y(), X(), Y(), X()}); cv.drawLine (p, a[3], a[2], a[1], a[0]); break;
		case 3: for (int i = 0; i < n; i++) { v.push_back (X()); v.push_back (Y()); }
			cv.drawLines (p, v, 0); break;
		case 4: for (int i = 0; i < n; i++) { v.push_back (X()); v.push_back (Y()); v.push_back (X()); v.push_back (Y()); }
			cv.drawSegments (p, v); break;
		case 5: for (int i = 0; i < n; i++) { v.push_back (X()); v.push_back (Y()); }
			cv.drawPoints (p, v, 0); break;
		case 6: { int d = ri (0, 70); A ({ri (-23040, 23040), ri (-23040, 23040), rnd() % 2 ? d : ri (0, 60), Y(), X()});
			cv.drawArc (p, a[4], a[3], d, a[2], a[1], a[0]); break; }
		case 7: { int d = ri (0, 70); A ({ri (-23040, 23040), ri (-23040, 23040), rnd() % 2 ? d : ri (0, 60), Y(), X()});
			cv.fillArc (p, a[4], a[3], d, a[2], a[1], a[0]); break; }
		case 8: for (int i = 0; i < 3; i++) { v.push_back (X()); v.push_back (Y()); }
			cv.fillPolygon (p, v, 0, 0); break;
		case 9: case 10: { char s[32]; int l = ri (0, 30);
			for (int i = 0; i < l; i++) s[i] = (char)ri (1, 255);
			A ({Y(), X()});
			if (k & 1) cv.drawString (p, a[1], a[0], s, l); else cv.drawImageString (p, a[1], a[0], s, l);
			break; }
		case 11: A ({ri (0, 14), Y(), X()}); dlw_fill_circle (cv, p, a[2], a[1], a[0]); break;
		case 12: A ({ri (0, 14), Y(), X()}); dlw_drawstar (cv, p, a[2], a[1], a[0]); break;
		case 13: { int w = ri (1, 30), hh = ri (1, 20); std::vector<uint32_t> px ((size_t)w*hh);
			for (uint32_t &q : px) q = rnd() & 0xffffff;
			A ({Y(), X()}); cv.putImage (p, a[1], a[0], w, hh, px.data()); break; }
		}
	    }
	    for (int i = 0; i < W*H; i++)
		h = fnv (h, cv.pixels()[i]);
	}
	for (const char *f : fonts) {
	    XFontInfo fi = XCanvas::font (f);
	    XTextExtent e = XCanvas::textExtents (f, "XEphem 4.3.0 Jupiter", 20);
	    h = fnv (h, (uint32_t)(fi.ascent*1000 + fi.descent*10 + fi.ok));
	    h = fnv (h, (uint32_t)(e.width*1000 + e.lbearing*100 + e.rbearing));
	}

	if (print) {
	    printf ("0x%016llxULL\n", (unsigned long long)h);
	    return (0);
	}
	bool ok = h == EXPECTED;
	printf ("400 scenes, checksum 0x%016llx, expected 0x%016llx\n", (unsigned long long)h,
							    (unsigned long long)EXPECTED);
	printf ("XCANVAS_SELFTEST RESULT: %s\n", ok ? "PASS" : "FAIL");
	return (ok ? 0 : 1);
}
