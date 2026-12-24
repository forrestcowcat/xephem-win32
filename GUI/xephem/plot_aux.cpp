/* code to manage the actual drawing of plots.
 */

#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include <X11/Xlib.h>
#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/DrawingA.h>
#include <Xm/LabelG.h>
#include <Xm/PushBG.h>
#include <Xm/ToggleBG.h>
#include <Xm/Text.h>


#include "xephem.h"

#include "plotview.h"
#include "drawlist_x.h"

static void mk_gcs (Widget w);
static double binsplit (int i);

static GC plt_gc;		/* the GC to use for everything */
static Pixel plt_p[MAXPLTLINES];/* colors, one per category */
static XFontStruct *plt_fs;	/* handy font metrix for placing text */
static Pixel da_p;		/* the foreground color of the drawing area */
static Pixel dabg_p;		/* the background color of the drawing area */
static int top_border;		/* space for coords values */
static GC plt_gcs[PL_LINE+MAXPLTLINES];	/* [patched] 20: one per data/plotview.h colour */

/* label font extents for data/plotview.cpp */
static void
plt_extents (const char *s, int l, int *width, int *ascent, int *descent, void *)
{
	int dir;
	XCharStruct overall;

	XTextExtents (plt_fs, s, l, &dir, ascent, descent, &overall);
	*width = overall.width;
}

/* plot based on the given info in the drawing area in cartesian coords.
 * update di with graph boundaries.
 * TODO: add z tags somehow
 * return 0 if ok, else give a message about trouble and return -1.
 * [patched] 20: the plot is data/plotview.cpp's plot_describe(); this plays it back.
 */
int
plot_cartesian (DrawInfo *di, Widget widget, Dimension nx, Dimension ny)
{
	Display *dsp = XtDisplay(widget);
	Window win = XtWindow(widget);
	PlotIn in;
	PlotOut out;
	DrawList dl;
	char msg[256];
	int r;

	in.fp = di->fp;
	in.flipx = di->flipx;
	in.flipy = di->flipy;
	in.grid = di->grid;
	in.xjd_asdate = di->xjd_asdate;
	in.xyr_asdate = di->xyr_asdate;
	in.nx = nx;
	in.ny = ny;
	in.extents = plt_extents;
	in.arg = NULL;

	/* what the original left alone when it stopped early stays */
	out.data_minx = di->data_minx;
	out.data_maxx = di->data_maxx;
	out.data_miny = di->data_miny;
	out.data_maxy = di->data_maxy;
	out.win_minx = di->win_minx;
	out.win_maxx = di->win_maxx;
	out.win_miny = di->win_miny;
	out.win_maxy = di->win_maxy;
	out.top_border = top_border;

	/* the font is needed for the layout: build the gcs, fonts etc if this is the first time. */
	if (!plt_gc)
	    mk_gcs (widget);

	r = plot_describe (in, out, dl, msg);

	di->data_minx = out.data_minx;
	di->data_maxx = out.data_maxx;
	di->data_miny = out.data_miny;
	di->data_maxy = out.data_maxy;
	di->win_minx = out.win_minx;
	di->win_maxx = out.win_maxx;
	di->win_miny = out.win_miny;
	di->win_maxy = out.win_maxy;
	top_border = out.top_border;

	if (r < 0) {
	    xe_msg (1, "%s", msg);
	    return (-1);
	}

	DLXTarget t = {dsp, win, plt_gcs, NULL, NULL, NULL, 0, NULL, NULL};
	dl_render (dl, t);
	return (0);
}

/* given a cursor location in the plot described by di, draw the 
 * corresponding data values
 */
void
plot_coords (Widget da_w, DrawInfo *di, int window_x, int window_y)
{
        Display *dsp = XtDisplay(da_w);
	Window win = XtWindow(da_w);
	int graphx, graphy;
	int wid, hei;
	double datax, datay;
	char buf[1024];
	int bufl;

	/* interpolate data */
	if (window_x < di->win_minx || window_x > di->win_maxx || window_y < di->win_miny
		|| window_y > di->win_maxy)
	    return;
	wid = di->win_maxx - di->win_minx;
	hei = di->win_maxy - di->win_miny;
	graphx = window_x - di->win_minx;
	if (di->flipx)
	    graphx = wid - graphx;
	graphy = window_y - di->win_miny;
	if (di->flipy)
	    graphy = hei - graphy;
	datax = di->data_minx + graphx*(di->data_maxx - di->data_minx)/wid;
	datay = di->data_maxy - graphy*(di->data_maxy - di->data_miny)/hei; /* window 0 is on top */

	/* erase */
	XSetForeground (dsp, plt_gc, dabg_p);
	XFillRectangle (dsp, win, plt_gc, 30, top_border/2, 200, top_border/2);

	/* draw */
	XSetForeground (dsp, plt_gc, da_p);
	bufl = sprintf (buf, "%.6g", datax);
	XDrawString (dsp, win, plt_gc, 30, top_border-2, buf, bufl);
	bufl = sprintf (buf, "%.6g", datay);
	XDrawString (dsp, win, plt_gc, 120, top_border-2, buf, bufl);
}

static void
mk_gcs (Widget w)
{
	Display *dsp = XtDisplay(w);
	Window win = XtWindow(w);
	int i;

	/* create the annotation and default plot color gc,
	 * using the foreground color of the PlotDA.
	 */
	get_something (w, XmNforeground, (XtArgVal)&da_p);
	get_something (w, XmNbackground, (XtArgVal)&dabg_p);
	plt_gc = XCreateGC (dsp, win, 0L, NULL);
	XSetForeground (dsp, plt_gc, da_p);
	get_views_font (dsp, &plt_fs);

	/* fill in plt_p array with pixels to use for function plotting.
	 */
	for (i = 0; i < MAXPLTLINES; i++) {
	    double h, s, v, r, g, b;
	    XColor xc;

	    /* bounce around color wheel */
	    h = binsplit (i);
	    s = i < MAXPLTLINES/2 ? 1.0 : 0.5;
	    v = 1.0;

	    toRGB (h, s, v, &r, &g, &b);
	    xc.red = (int)(65535 * r);
	    xc.green = (int)(65535 * g);
	    xc.blue = (int)(65535 * b);

	    if (!XAllocColor (dsp, xe_cm, &xc))
		xc.pixel = WhitePixel(dsp,DefaultScreen(dsp));
	    plt_p[i] = xc.pixel;
	}

	/* plot_coords() draws with plt_gc in the plot font, as plot_cartesian() used to leave it */
	XSetFont (dsp, plt_gc, plt_fs->fid);

	/* [patched] 20: the same pens, one GC each (the original switched plt_gc's foreground) */
	for (i = 0; i < PL_LINE+MAXPLTLINES; i++) {
	    plt_gcs[i] = XCreateGC (dsp, win, 0L, NULL);
	    XSetForeground (dsp, plt_gcs[i], i == PL_FG ? da_p : plt_p[i-PL_LINE]);
	    XSetFont (dsp, plt_gcs[i], plt_fs->fid);
	}
}

/* return a unique number between 0 and 1 for every non-neg value of i.
 * arrange for them to move along ever finer binary steps.
 */
static double
binsplit (int i)
{
	/* 1-based */
	double oneb = i + 1;

	/* divide into base power of two parts */
	double ndiv = pow (2.0, floor(log(oneb)/log(2.0)));

	/* add remainder, divide last evenly on both ends */
	return ((0.5 + oneb - ndiv)/ndiv);
}
