/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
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
// Macros.cpp -- cowkit_x11 (requested by Forrest Cowcat): XDefaultColormap, XDefaultDepth, XDefaultScreen, XDefaultVisual, XDisplayOfScreen, XDisplayString, XHeightOfScreen, XLastKnownRequestProcessed, XNextRequest, XScreenCount, XScreenNumberOfScreen, XScreenOfDisplay, XWidthOfScreen, in place of libX11's Macros.c.
// The macros of Xlib.h as functions, as libX11's Macros.c has them.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
Colormap XDefaultColormap(Display* dpy, int scr) { return DefaultColormap(dpy, scr); }
int XDefaultDepth(Display* dpy, int scr) { return DefaultDepth(dpy, scr); }
int XDefaultScreen(Display* dpy) { return DefaultScreen(dpy); }
Visual* XDefaultVisual(Display* dpy, int scr) { return DefaultVisual(dpy, scr); }
Display* XDisplayOfScreen(Screen* s) { return DisplayOfScreen(s); }
char* XDisplayString(Display* dpy) { return DisplayString(dpy); }
int XHeightOfScreen(Screen* s) { return HeightOfScreen(s); }
unsigned long XLastKnownRequestProcessed(Display* dpy) { return LastKnownRequestProcessed(dpy); }
unsigned long XNextRequest(Display* dpy) { return NextRequest(dpy); }
int XScreenCount(Display* dpy) { return ScreenCount(dpy); }
int XScreenNumberOfScreen(Screen* scr)
{
    Display* dpy = scr->display;
    for (int i = 0; i < dpy->nscreens; ++i)
        if (&dpy->screens[i] == scr)
            return i;
    return -1;
}
Screen* XScreenOfDisplay(Display* dpy, int scr) { return ScreenOfDisplay(dpy, scr); }
int XWidthOfScreen(Screen* s) { return WidthOfScreen(s); }

}  // extern "C"
