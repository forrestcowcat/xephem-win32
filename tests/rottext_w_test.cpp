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
/* rottext_w_test.cpp: GUI/win32/rottext_w against the original (54, requested by Forrest Cowcat):
 * GUI/xephem/rotated.cpp draws a text on an X server at an angle, size and alignment, rt_draw the
 * same on an XCanvas; every pixel must agree.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "rotated.h"
#include "rottext_w.h"

static Display *dsp;

int
main (int argc, char *argv[])
{
	static const char *const fonts[] = {"*-helvetica-medium-r-*-10-*-iso8859-1", "fixed",
	    "*-lucidatypewriter*medium*-10-*-iso8859-1"};
	static const char *const texts[] = {"12:34", "[ 2026/12/22]", "1", "j Wg", "0:05:07"};
	static const double mags[] = {1.0, 1.4, 2.0, 2.8};
	int n = argc > 1 ? atoi (argv[1]) : 1500, bad = 0, dark = 0;

	dsp = XOpenDisplay (NULL);
	if (!dsp || DefaultDepth (dsp, DefaultScreen (dsp)) != 24) {
	    printf ("ROTTEXT_W_TEST RESULT: SKIP (no 24-bit X display)\n");
	    return (0);
	}
	const int W = 260, H = 260;
	Pixmap pm = XCreatePixmap (dsp, DefaultRootWindow (dsp), W, H, 24);
	GC gc = XCreateGC (dsp, pm, 0, NULL);
	srand (54);
	for (int i = 0; i < n; i++) {
	    const char *fn = fonts[rand()%3], *s = texts[rand()%5];
	    double mag = mags[rand()%4];
	    double ang = rand()%3 == 0 ? 45*(rand()%9 - 4) : (rand()%72000 - 36000)/100.;
	    int align = rand()%10, x = 100 + rand()%60, y = 100 + rand()%60;
	    XFontStruct *fs = XLoadQueryFont (dsp, fn);
	    if (!fs) {
		printf ("ROTTEXT_W_TEST RESULT: SKIP (the X server lacks %s)\n", fn);
		return (0);
	    }
	    XSetForeground (dsp, gc, 0x102030);
	    XFillRectangle (dsp, pm, gc, 0, 0, W, H);
	    XSetForeground (dsp, gc, 0xffcc40);
	    XRotSetMagnification ((float)mag);
	    std::string copy = s;
	    XRotDrawAlignedString (dsp, fs, (float)ang, pm, gc, x, y, &copy[0], align);
	    XImage *im = XGetImage (dsp, pm, 0, 0, W, H, AllPlanes, ZPixmap);

	    XCanvas cv (W, H);
	    XPen p;
	    p.fg = 0x102030;
	    cv.fillRectangle (p, 0, 0, W, H);
	    p.fg = 0xffcc40;
	    rt_draw (cv, p, fn, ang, mag, x, y, s, align);

	    int diff = 0;
	    for (int v = 0; v < H; v++)
		for (int u = 0; u < W; u++) {
		    uint32_t a = (uint32_t)XGetPixel (im, u, v) & 0xffffff, b = cv.pixel (u, v) & 0xffffff;
		    diff += a != b;
		    dark += a == 0xffcc40;
		}
	    if (diff && bad++ < 10)
		printf ("'%s' %s angle %g size %g align %d: %d pixels differ\n", s, fn, ang, mag, align, diff);
	    XDestroyImage (im);
	    XFreeFont (dsp, fs);
	}
	printf ("%d texts, %d text pixels\n", n, dark);
	printf ("ROTTEXT_W_TEST RESULT: %s\n", bad || !dark ? "FAIL" : "PASS");
	return (bad != 0);
}
