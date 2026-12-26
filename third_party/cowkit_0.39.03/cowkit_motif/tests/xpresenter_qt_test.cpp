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
/* xpresenter_qt_test.cpp: XPresenter's Qt ways inside a window that is not Qt's, on Linux: a plain X
 * window takes the HWND's place, the screen is read back and compared pixel by pixel; then the
 * canvas grows and is shown again.  CowKit 0.37.35.04, requested by Forrest Cowcat.
 *
 * usage: xpresenter_qt_test   (needs an X display; xvfb-run will do)
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <time.h>

#include <cstdint>
#include <cstdio>
#include <string>

#include <cowkit_motif/Xlib/XCanvas.h>
#include <cowkit_motif/Xlib/XPresenter.h>

void pumpQt (void);		/* xpresenter_qt_pump.cpp: Qt headers and Xlib's do not mix */

using namespace cowkit::motif;

static void
scene (XCanvas &c, int seed)
{
	XPen p;
	int w = c.width(), h = c.height();

	p.fg = 0x151515;
	c.fillRectangle (p, 0, 0, w, h);
	for (int i = 0; i < 60; i++) {
	    p.fg = (uint32_t)(i*7919*seed + 0x30405) & 0xffffff;
	    c.fillArc (p, (i*37*seed)%w, (i*53)%h, 5 + i%30, 5 + i%23, 0, 360*64);
	    c.drawLine (p, (i*91)%w, 0, (i*17*seed)%w, h - 1);
	}
	p.fg = 0xffffff;
	c.drawString (p, 10, 20, "XPresenter", 10);
}

int
main ()
{
	Display *d = XOpenDisplay (NULL);
	int bad = 0;

	if (!d) {
	    std::printf ("no X display\nXPRESENTER_QT_TEST RESULT: SKIP\n");
	    return (0);
	}
	Window win = XCreateSimpleWindow (d, DefaultRootWindow (d), 20, 20, 500, 400, 0, 0, 0xff00ff);
	XMapRaised (d, win);
	XSync (d, False);
	std::string why;
	std::unique_ptr<XPresenter> p = XPresenter::create ((void *)(uintptr_t)win, why);
	if (!p) {
	    std::printf ("%s\nXPRESENTER_QT_TEST RESULT: FAIL\n", why.c_str());
	    return (1);
	}
	std::printf ("%s%s%s\n", p->info().c_str(), why.empty() ? "" : "; ", why.c_str());
	XCanvas c (320, 240);
	for (int step = 0; step < 3; step++) {
	    if (step == 2)
		c.resize (480, 380);
	    scene (c, step + 1);
	    bool ok = p->present (c);
	    long n = -1;
	    for (int i = 0; i < 40 && n != 0; i++) {
		struct timespec t = {0, 50000000};
		nanosleep (&t, NULL);
		pumpQt();
		XSync (d, False);
		Window child;
		int rx, ry;
		XTranslateCoordinates (d, win, DefaultRootWindow (d), 0, 0, &rx, &ry, &child);
		/* the screen, so the child window counts */
		XImage *im = XGetImage (d, DefaultRootWindow (d), rx, ry, (unsigned)c.width(),
							(unsigned)c.height(), AllPlanes, ZPixmap);
		n = 0;
		for (int y = 0; im && y < c.height(); y++)
		    for (int x = 0; x < c.width(); x++)
			n += (XGetPixel (im, x, y) & 0xffffff) != c.pixel (x, y);
		if (im)
		    XDestroyImage (im);
		else
		    n = -1;
	    }
	    std::printf ("step %d %dx%d: present %s, %ld pixels differ\n", step, c.width(), c.height(),
							ok ? "ok" : "failed", n);
	    bad += !ok || n != 0;
	}
	std::printf ("%s\n", p->info().c_str());
	p.reset();
	std::printf ("XPRESENTER_QT_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad != 0);
}
