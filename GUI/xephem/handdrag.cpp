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
/* handdrag.cpp: what the views need to be dragged with button 1 (data/viewgrab.h): the hand, and moving a
 * scrolled window.  59, requested by Forrest Cowcat.
 */
#include <stdio.h>

#include <algorithm>

#include <X11/cursorfont.h>
#include <Xm/Xm.h>
#include <Xm/ScrollBar.h>
#include <Xm/ScrolledW.h>

#include "xephem.h"

/* the pointer over w is a hand, or as it was */
void
hand_cursor (Widget w, int on)
{
	static Cursor hand;

	if (!hand)
	    hand = XCreateFontCursor (XtDisplay (w), XC_hand1);
	if (on)
	    XDefineCursor (XtDisplay (w), XtWindow (w), hand);
	else
	    XUndefineCursor (XtDisplay (w), XtWindow (w));
}

static int
bar (Widget sw, const char *which, int d)
{
	Widget sb = NULL;
	int value, slider, inc, page, min, max, n = 0;
	Arg args[4];

	get_something (sw, which, (XtArgVal)&sb);
	if (!sb || !XtIsManaged (sb))
	    return (0);
	XtSetArg (args[n], XmNminimum, &min); n++;
	XtSetArg (args[n], XmNmaximum, &max); n++;
	XtGetValues (sb, args, n);
	XmScrollBarGetValues (sb, &value, &slider, &inc, &page);
	int to = std::max (min, std::min (value + d, max - slider));
	if (to != value)
	    XmScrollBarSetValues (sb, to, slider, inc, page, True);
	return (max - min > slider);
}

/* move what is seen of scrolled window sw's work window by dx, dy pixels, as far as it goes; return
 * whether there is anything to scroll at all */
int
sw_scroll (Widget sw, int dx, int dy)
{
	int h = bar (sw, XmNhorizontalScrollBar, dx), v = bar (sw, XmNverticalScrollBar, dy);

	return (h || v);
}
