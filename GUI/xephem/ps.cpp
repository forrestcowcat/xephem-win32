/* code to support a set of functions which are called like X functions but
 * which may in fact be creating postscript.
 */

#include <stdio.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <locale.h>

#include <string>
#include <vector>

#if defined(__NUTC__)
#include <winnutc.h>
#endif

#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Separator.h>
#include <Xm/RowColumn.h>
#include <Xm/PushB.h>
#include <Xm/Label.h>
#include <Xm/TextF.h>
#include <Xm/ToggleB.h>

#include "xephem.h"
#include "psout.h"

typedef enum {
    CLOSED=0,	/* not in use */
    ASKING,	/* in process of asking user where to save */
    OPEN, 	/* FILE * is open and ready for writing */
    XDRAWING	/* xforms set up and ready for X coords */
} XPSState;

typedef struct {
    XPSState state;		/* what's happ'nin' */
    char *lcnum;		/* LC_NUMERIC locale stack, while we use "C" */
    void (*go)();		/* user's function to call when ok to proceed */

    char *prfile;		/* malloced name of lpr temp file */
    int wantpr;			/* set to print (as opposed to save) */
    int papercolor;		/* "paper" color when in black mode */
    int papercolorset;		/* papercolor is active */

    Window win;			/* window we are capturing */
} XPSContext;

typedef struct {
    Font fid;			/* Font ID */
    char *psname;		/* malloced name of PS font to use */
    int pixsz;			/* height of font, in points */
} PSFontInfo;

/* here is the implied state behind most of the XPS* functions */
static XPSContext xpsc;

/* [patched] 67 (requested by Forrest Cowcat): what goes into the file is written by data/psout.cpp,
 * which the Windows interface uses too */
static PSOut pso;

/* what the PostScript needs to know of a GC */
static PSPen
pen (Display *dsp, GC gc)
{
	XGCValues gcv;
	XColor xc;
	PSPen p;

	XGetGCValues (dsp, gc, GCForeground | GCLineStyle | GCLineWidth, &gcv);
	xc.pixel = gcv.foreground;
	pixCache (&xc);
	p.c = {xc.red, xc.green, xc.blue};
	p.paper = xpsc.papercolorset && (int)(xc.pixel) == xpsc.papercolor;
	p.dashed = gcv.line_style != LineSolid;
	p.width = gcv.line_width;
	return (p);
}

static std::vector<int>
ints (const XPoint *p, int n)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++)
	    v.insert (v.end(), {p[i].x, p[i].y});
	return (v);
}

static std::vector<int>
ints (const XArc *a, int n)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++)
	    v.insert (v.end(), {a[i].x, a[i].y, a[i].width, a[i].height, a[i].angle1, a[i].angle2});
	return (v);
}

static std::vector<int>
ints (const XRectangle *r, int n)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++)
	    v.insert (v.end(), {r[i].x, r[i].y, r[i].width, r[i].height});
	return (v);
}

static std::vector<int>
ints (const XSegment *g, int n)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++)
	    v.insert (v.end(), {g[i].x1, g[i].y1, g[i].x2, g[i].y2});
	return (v);
}

/* cache of info about associating a Font with its Postscript counterpart */
static PSFontInfo *psfi;	/* malloced array info about registered fonts */
static int npsfi;		/* number of entries malloced in fi */

static char printcategory[] = "Print";	/* Save category */

static Widget print_w;			/* overall print setup shell */
static Widget color_w;			/* TB set when want to print in color */
static Widget A4_w;			/* TB set A4 size */
static Widget thicklw_w;		/* TB set thick lines */
static Widget prtb_w;			/* TB set when want to print */
static Widget filename_w;		/* text field holding file name */
static Widget prcmd_w;			/* text field holding print command */
static Widget title_w;			/* text field holding title */


static int XPSOpen (char *fn);
static void doEllipse (int fill, Display *dsp, Drawable win, GC gc,
    int x, int y, int a0, unsigned w, unsigned h, int a1, int a2);
static PSFontInfo * find_psfont (Font fid);
static void checkState (const char *funcname, XPSState s);

static void create_print_w (void);
static void ok_cb (Widget w, XtPointer client, XtPointer call);
static void cancel_cb (Widget w, XtPointer client, XtPointer call);
static void help_cb (Widget w, XtPointer client, XtPointer call);
static void toggle_cb (Widget w, XtPointer client, XtPointer call);
static void saveas_confirm (void);
static void xpsc_close (void);
static void no_go (void);
static void call_go (void);
static void x_fill_circle (Display *dsp, Drawable win, GC gc, int x, int y,
    int diam);
static void x_drawstar (Display *dsp, Drawable win, GC gc, int x, int y, int d);
static Pixel haloCache (Display *dsp, Pixel p);


/* ask user to save or print. if ok, call his go() after we've called XPSOpen()
 */
void
XPSAsk (const char * apname, void (*go)())
{
	char buf[1024];

	if (xpsc.state != CLOSED) {
	    xe_msg (1, "Only one print/save request may be active at a time.");
	    return;
	}

	/* set up state */
	if (!go) {
	    printf ("XPSAsk: !go\n");
	    abort();
	}
	memset (&xpsc, 0, sizeof(xpsc));
	xpsc.go = go;
	xpsc.state = ASKING;
	xpsc.lcnum = setlocale (LC_NUMERIC, "C");

	/* bring up print dialog -- call go() if user says Ok */
	if (!print_w)
	    create_print_w();
	(void) sprintf (buf, "xephem %s Print", apname);
	set_something (print_w, XmNtitle, (XtArgVal)buf);

	XtPopup (print_w, XtGrabNone);
	set_something (print_w, XmNiconic, (XtArgVal)False);
}

/* the file itself, once the drawing is over: for data/pscap.cpp */
PSOut &
XPSOut()
{
	checkState ("Out", OPEN);
	return (pso);
}

/* return 1 if currently drawing in color, else 0 */
int
XPSInColor()
{
	return (xpsc.state == XDRAWING && pso.color);
}

/* return 1 if currently drawing, else 0 */
int
XPSDrawing()
{
	return (xpsc.state == XDRAWING);
}

/* set a color which "draws" as no ink.
 * not the same as not drawing, since this will white-out stuff.
 */
void
XPSPaperColor (unsigned long p)
{
    	xpsc.papercolorset = 1;
    	xpsc.papercolor = p;
}

/* given a string to draw in postscript, look it over for characters to be
 * escaped. Return a malloced copy with any and all such characters escaped.
 * N.B. caller should make a copy of the returned sttring before calling again.
 */
char *
XPSCleanStr (const char * s, int l)
{
	static std::string last;

	last = PSOut::clean (s, l);
	return (&last[0]);
}

/* called to put up or remove the watch cursor.  */
void
XPS_cursor (Cursor c)
{
	Window win;

	if (print_w && (win = XtWindow(print_w)) != 0) {
	    Display *dsp = XtDisplay(print_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* set up to convert subsequent X drawing calls to the given X window
 * into Postscript and send to xpsc.fp. [Xx0,Yy0] is the X coordinates of the
 * upper left corner of a window Xw pixels wide to be mapped to a rectangle Pw
 * points wide whose upper left corner is at [Px0,Py0], also specified in
 * points. This allows any X rectangle to me mapped into any Postscript
 * rectangle, scaled but with the same aspect ratio.
 * we also define some handy functions.
@param win;	 what window we are capturing 
@param Xx0, Xy0;	ul origin of X rectangle 
@param Xw;		width of X rectangle -- clipped if Xh > 0
@param Xh;		height of X rectangle -- > 0 means to clip 
@param Px0, Py0;	ul origin of Page rectangle 
@param Pw;		width of Page rectangle 
 */
void
XPSXBegin (Window win, int Xx0, int Xy0, int Xw, int Xh, int Px0, int Py0, int Pw)
{
	checkState ("Begin", OPEN);

	/* remember target */
	xpsc.win = win;
	pso.begin (Xx0, Xy0, Xw, Xh, Px0, Py0, Pw);

	/* enable state */
	xpsc.state = XDRAWING;

	/* init a little cache to reduce using XQueryColor every time */
	pixCache (NULL);
}

/* return the postscript coord system back to the original.
 * this prepares for additional direct entries or closing down.
 */
void
XPSXEnd()
{
	checkState ("End", XDRAWING);
	pso.end();
	xpsc.state = OPEN;
}

/* add a raw PS string to the file.
 */
void
XPSDirect (const char * s)
{
	checkState ("Direct", OPEN);
	pso.direct (s);
}

/* finish up with any boiler plate, close the file and reset xpsc */
void
XPSClose()
{
	char *title;

	checkState ("Close", OPEN);

	title = XmTextFieldGetString (title_w);
	(void) pso.close (title);
	XtFree (title);

	/* if we are really trying to print, start the print command and
	 * remove the temp file.
	 */
	if (xpsc.wantpr) {
	    char buf[1024];
	    char *cmd;

	    cmd = XmTextFieldGetString (prcmd_w);
	    (void) sprintf (buf, "%s '%s'", cmd, xpsc.prfile);
	    XtFree (cmd);

	    xe_msg (0, "Print command:\n%s", buf);
	    if (system (buf))
		xe_msg (1, "Error running print command:\n%s", buf);

#if defined(__STDC__) || defined(__cplusplus) || defined(VMS)	/* [patched] 11: MSVC defines __STDC__ only for C, not C++ (requested by Forrest Cowcat) */
	    (void) remove (xpsc.prfile);
#else
	    (void) unlink (xpsc.prfile);
#endif
	}

	xpsc_close();
}

/* draw a rotated ellipse.
 * easy for postscript, not so for X.
 * all angles are 64ths degree, 0 is 3oclock, positive ccw (all like in X).
@param x, y;	 bounding box upper left corner 
@param a0;		 axis rotation 
@param w, h;	 bounding box width, height 
@param a1, a2;	 initial angle, additional extent 
 */
void
XPSDrawEllipse (Display * dsp, Drawable win, GC gc, int x, int y, int a0, unsigned w, unsigned h, int a1, int a2)
{
	doEllipse (0, dsp, win, gc, x, y, a0, w, h, a1, a2);
}

/* fill a rotated ellipse.
 * easy for postscript, not so for X.
 * all angles are 64ths degree, 0 is 3oclock, positive ccw (all like in X).
@param x, y;	 bounding box upper left corner 
@param a0;		 axis rotation 
@param w, h;	 bounding box width, height 
@param a1, a2;	 initial angle, additional extent 
 */
void
XPSFillEllipse (Display * dsp, Drawable win, GC gc, int x, int y, int a0, unsigned w, unsigned h, int a1, int a2)
{
	doEllipse (1, dsp, win, gc, x, y, a0, w, h, a1, a2);
}

/* the following functions always perform their associated X Windows
 * function, then might also draw to the xpsc state if it matches the win.
 */
void
XPSDrawArc (Display * dsp, Drawable win, GC gc, int x, int y, unsigned w, unsigned h, int a1, int a2)
{
	XDrawArc (dsp, win, gc, x, y, w, h, a1, a2);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	int a[] = {x, y, (int)w, (int)h, a1, a2};
	pso.arcs (pen (dsp, gc), a, 1, false);
}

void
XPSDrawArcs (Display * dsp, Drawable win, GC gc, XArc xa[], int nxa)
{
	XDrawArcs (dsp, win, gc, xa, nxa);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.arcs (pen (dsp, gc), ints (xa, nxa).data(), nxa, false);
}

void
XPSDrawLine (Display * dsp, Drawable win, GC gc, int x1, int y1, int x2, int y2)
{
	XDrawLine (dsp, win, gc, x1, y1, x2, y2);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.line (pen (dsp, gc), x1, y1, x2, y2);
}

void
XPSDrawLines (Display * dsp, Drawable win, GC gc, XPoint xp[], int nxp, int mode)
{
	XDrawLines (dsp, win, gc, xp, nxp, mode);
	if (xpsc.state != XDRAWING || xpsc.win != win || nxp < 2)
	    return;

	pso.lines (pen (dsp, gc), ints (xp, nxp).data(), nxp, mode);
}

void
XPSDrawPoint (Display * dsp, Drawable win, GC gc, int x, int y)
{
	XDrawPoint (dsp, win, gc, x, y);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	int xy[] = {x, y};
	pso.points (pen (dsp, gc), xy, 1);
}

void
XPSDrawPoints (Display * dsp, Drawable win, GC gc, XPoint xp[], int nxp, int mode)
{
	XDrawPoints (dsp, win, gc, xp, nxp, mode);
	if (xpsc.state != XDRAWING || xpsc.win != win || nxp == 0)
	    return;

	pso.points (pen (dsp, gc), ints (xp, nxp).data(), nxp);
}

void
XPSDrawRectangle (Display * dsp, Drawable win, GC gc, int x, int y, unsigned w, unsigned h)
{
	XDrawRectangle (dsp, win, gc, x, y, w, h);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	int r[] = {x, y, (int)w, (int)h};
	pso.rects (pen (dsp, gc), r, 1, false);
}

void
XPSDrawRectangles (Display * dsp, Drawable win, GC gc, XRectangle xra[], int nxr)
{
	XDrawRectangles (dsp, win, gc, xra, nxr);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.rects (pen (dsp, gc), ints (xra, nxr).data(), nxr, false);
}

void
XPSDrawSegments (Display * dsp, Drawable win, GC gc, XSegment xs[], int nxs)
{
	XDrawSegments (dsp, win, gc, xs, nxs);
	if (xpsc.state != XDRAWING || xpsc.win != win || nxs == 0)
	    return;

	pso.segments (pen (dsp, gc), ints (xs, nxs).data(), nxs);
}

/* draw using the font from gc which matches a previously Registered PS font.
 */
void
XPSDrawString (Display * dsp, Drawable win, GC gc, int x, int y, const char * s, int l)
{
	unsigned long gcm;
	XGCValues gcv;
	PSFontInfo *fi;

	XDrawString (dsp, win, gc, x, y, s, l);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	/* find gc's postscript font in preregistered list */
	gcm = GCFont;
	XGetGCValues (dsp, gc, gcm, &gcv);
	fi = find_psfont (gcv.font);
	if (!fi)
	    return;

	pso.string (pen (dsp, gc), fi->psname, fi->pixsz, x, y, s, l);
}

/* draw a rotated string.
 * align tells where [x,y] is with respect to the string then angle tells
 *   degrees ccw to rotate about x,y.
 * mag is factor of how much larger than basic fs to draw.
 */
void
XPSRotDrawAlignedString (Display * dsp, XFontStruct *fs, double angle, double mag, Drawable win, GC gc, int x, int y, char * str, int align)
{
	PSFontInfo *fi;

	XRotSetMagnification ((float)mag);
	XRotDrawAlignedString (dsp, fs, (float)angle, win, gc, x, y, str, align);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	/* find fs's postscript font in preregistered list */
	fi = find_psfont (fs->fid);
	if (!fi)
	    return;

	int al = align == MLEFT ? PSOut::AT_MLEFT : align == MRIGHT ? PSOut::AT_MRIGHT : align == BLEFT ? PSOut::AT_BLEFT :
	    align == BCENTRE ? PSOut::AT_BCENTRE : align == TLEFT ? PSOut::AT_TLEFT : align == TCENTRE ? PSOut::AT_TCENTRE : -1;
	pso.turned (pen (dsp, gc), fi->psname, fi->pixsz, angle, mag, x, y, str, al);
}

/* like XPSFillArc if filling a complete circle but tries to antialias.
 */
void
XPSDrawStar (Display * dsp, Drawable win, GC gc, int x, int y, int d)
{
	x_drawstar (dsp, win, gc, x, y, d);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.star (pen (dsp, gc), x, y, d);
}

void
XPSFillArc (Display * dsp, Drawable win, GC gc, int x, int y, unsigned w, unsigned h, int a1, int a2)
{
	if (w == h && a2 == 360*64)
	    x_fill_circle (dsp, win, gc, x, y, w);
	else
	    XFillArc (dsp, win, gc, x, y, w, h, a1, a2);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	int a[] = {x, y, (int)w, (int)h, a1, a2};
	pso.arcs (pen (dsp, gc), a, 1, true);
}

void
XPSFillArcs (Display * dsp, Drawable win, GC gc, XArc *xap, int na)
{
	XArc *ap, *lastap;

	/* sorry to break this up.. */
	for (ap = xap, lastap = ap+na; ap < lastap; ap++) {
	    if (ap->width == ap->height && ap->angle2 == 360*64)
		x_fill_circle (dsp, win, gc, ap->x, ap->y, ap->width);
	    else
		XFillArc (dsp, win, gc, ap->x, ap->y, ap->width, ap->height,
							ap->angle1, ap->angle2);
	}

	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.arcs (pen (dsp, gc), ints (xap, na).data(), na, true);
}

void
XPSFillPolygon (Display * dsp, Drawable win, GC gc, XPoint xp[], int nxp, int shape, int mode)
{
	XFillPolygon (dsp, win, gc, xp, nxp, shape, mode);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.fillPoly (pen (dsp, gc), ints (xp, nxp).data(), nxp, mode);
}


void
XPSFillRectangle (Display * dsp, Drawable win, GC gc, int x, int y, unsigned w, unsigned h)
{
	XFillRectangle (dsp, win, gc, x, y, w, h);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	int r[] = {x, y, (int)w, (int)h};
	pso.rects (pen (dsp, gc), r, 1, true);
}

void
XPSFillRectangles (Display * dsp, Drawable win, GC gc, XRectangle xra[], int nxr)
{
	XFillRectangles (dsp, win, gc, xra, nxr);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.rects (pen (dsp, gc), ints (xra, nxr).data(), nxr, true);
}
/* print the given pixmap of size widxhei using colormap cm.
 * if bggc, print white for any pixel matching the bggc.
 * if black, force all overlay to be black when not in color.
@param pm;		pixmap to print 
@param int wid, hei;	pixmap size 
@param cm;		pixels in pm are with respect to this colormap 
@param bggc;		background pixel to not draw, or 0 
@param black;		all drawing to be in black if !wantcolor 
 */
void
XPSPixmap (Pixmap pm, unsigned int wid, unsigned int hei, Colormap cm, GC bggc, int black)
{
	Display *dsp = XtDisplay(toplevel_w);
	Pixel white = WhitePixel (dsp, DefaultScreen (dsp));
	XImage *xim;
	Window rootwin;
	unsigned int b, d;
	unsigned bgpix = 0;
	XColor xc;
	int x, y;


	if (xpsc.state != XDRAWING)
	    return;

	/* get the bg pixel to avoid, if any */
	if (bggc) {
	    XGCValues gcv;
	    XGetGCValues (dsp, bggc, (unsigned long)GCForeground, &gcv);
	    bgpix = gcv.foreground;
	}

	/* suck out the pixels as an image */
	XGetGeometry (dsp, pm, &rootwin, &x, &y, &wid, &hei, &b, &d);
	xim = XGetImage (dsp, pm, 0, 0, wid, hei, ~0, ZPixmap);
	if (!xim) {
	    xe_msg (1, "Can not create image for printing");
	    return;
	}

	pso.image ((int)wid, (int)hei, black, [&] (int ix, int iy) {
	    xc.pixel = XGetPixel (xim, ix, iy);
	    if (bggc && xc.pixel == bgpix)
		xc.pixel = white;
	    pixCache (&xc);
	    return (PSColor{xc.red, xc.green, xc.blue});
	});

	/* done */
	free ((void *)xim->data);
	xim->data = NULL;
	XDestroyImage (xim);
}

/* RGB -> HSV, all [0..1) */
void
toHSV (double r, double g, double b, double *hp, double *sp, double *vp)
{
	ps_toHSV (r, g, b, hp, sp, vp);
}

/* HSV -> RGB, all [0..1) */
void
toRGB (double h, double s, double v, double *rp, double *gp, double *bp)
{
	ps_toRGB (h, s, v, rp, gp, bp);
}

/* draw or fill a rotated ellipse.
 * easy for postscript, not so for X.
 * all angles are 64ths degree, 0 is 3oclock, positive ccw (all like in X).
@param x, y;	 bounding box upper left corner 
@param a0;		 axis rotation 
@param w, h;	 bounding box width, height 
@param a1, a2;	 initial angle, additional extent 
 */
static void
doEllipse (int fill, Display * dsp, Drawable win, GC gc, int x, int y, int a0, unsigned w, unsigned h, int a1, int a2)
{
#define	MAXEPTS	50	/* n points to draw a full ellipse */
#ifndef PI
#define	PI	3.14159
#endif
	double ca0 = cos(a0/64.0*PI/180.0);
	double sa0 = sin(a0/64.0*PI/180.0);
	double a = (double)w/2.0;	/* semi-major axis */
	double b = (double)h/2.0;	/* semi-minor axis */
	XPoint xpt[MAXEPTS];
	int nxpt, maxpt;
	int i;

	/* find number of points to draw an extent of a2 */
	if (a2 == 0)
	    return;
	if (a2 > 360*64)
	    a2 = 360*64;
	else if (a2 < -360*64)
	    a2 = -360*64;
	maxpt = a2*MAXEPTS/(360*64);
	if (maxpt < 0)
	    maxpt = -maxpt;

	/* compute each point, from a1 through a1+a2 */
	for (nxpt = i = 0; i < maxpt; i++) {
	    XPoint *xptp = &xpt[nxpt];
	    double theta = PI/180.0*(a1 + i*a2/(maxpt-1))/64.0;
	    double ex = a*cos(theta);
	    double ey = -b*sin(theta);
	    double xp =  ex*ca0 + ey*sa0;
	    double yp = -ex*sa0 + ey*ca0;
	    xptp->x = (short)floor(xp + x + a + 0.5);
	    xptp->y = (short)floor(yp + y + b + 0.5);
	    if (nxpt == 0 || (xptp[-1].x != xptp->x || xptp[-1].y != xptp->y))
		nxpt++;
	}
	if (fill)
	    XFillPolygon (dsp, win, gc, xpt, nxpt, Convex, CoordModeOrigin);
	else
	    XDrawLines (dsp, win, gc, xpt, nxpt, CoordModeOrigin);
	if (xpsc.state != XDRAWING || xpsc.win != win)
	    return;

	pso.ellipse (pen (dsp, gc), x, y, a0, w, h, a1, a2, fill);
}

/* ARGSUSED */
static int IgnoreXError(Display * disp, XErrorEvent * event)
{
	return (0);
}

/* find the postscipt info for fid, creating new one if necessary.
 * xe_msg() why and return NULL if trouble.
 */
static PSFontInfo *
find_psfont (Font fid)
{
#define	PSDEFSIZ	12		/* default pixel size */
#define	XAT(a)		XInternAtom(dsp,a,1)	/* handy */
	Display *dsp = XtDisplay(toplevel_w);
	int (*oldhandler)(Display * disp, XErrorEvent * event);
	int bold, ital;
	char *fam;
	PSFontInfo *fi;
	XFontStruct *fsp;
	unsigned long card32;
	int pixsz;
	int i;

	/* see if already have info */
	for (i = 0; i < npsfi; i++)
	    if (fid == psfi[i].fid)
		return (&psfi[i]);

	/* get font descriptor so we can get font properties */
	oldhandler = XSetErrorHandler (IgnoreXError);
	fsp = XQueryFont (dsp, fid);
	if (!fsp) {
	    xe_msg (1, "No font info!");
	    XSetErrorHandler (oldhandler);
	    return (NULL);
	}

	/* get string containing family and whether bold and italic */
	if (XGetFontProperty (fsp, XAT("FONT"), &card32)) {
	    /* get all from xlfd if available */
	    char *xlfd = XGetAtomName (dsp, card32);
	    strtolower (xlfd);
	    fam = XtNewString (xlfd);
	    bold = strstr (xlfd, "bold") || strstr (xlfd, "demi");
	    ital = strstr (xlfd, "-o-") || strstr (xlfd, "-i-");
	    XFree (xlfd);
	} else {
	    /* find family, or default */
	    if (XGetFontProperty (fsp, XAT("FAMILY_NAME"), &card32)) {
		char *fn = XGetAtomName (dsp, card32);
		fam = XtNewString (fn);
		strtolower (fam);
		XFree (fn);
	    } else {
		fam = XtNewString ("courier");
	    }

	    /* decide whether bold */
	    if (XGetFontProperty (fsp, XAT("WEIGHT_NAME"), &card32)) {
		char *wt = XGetAtomName (dsp, card32);
		strtolower (wt);
		bold = strstr (wt, "bold") || strstr (wt, "demi");
		XFree (wt);
	    } else
		bold = 0;

	    /* decide whether italic */
	    if (XGetFontProperty (fsp, XAT("SLANT"), &card32)) {
		char *sl = XGetAtomName (dsp, card32);
		strtolower (sl);
		ital = strstr (sl, "o") || strstr (sl, "i");
		XFree (sl);
	    } else if (XGetFontProperty (fsp, XAT("ITALIC_ANGLE"), &card32)) {
		ital = card32 != 90*64;
	    } else
		ital = 0;
	}

	/* get pixel size */
	if (XGetFontProperty (fsp, XAT("PIXEL_SIZE"), &card32))
	    pixsz = card32;
	else if(XGetFontProperty(fsp,XAT("POINT_SIZE"),&card32)) {
	    unsigned long res;
	    if (XGetFontProperty(fsp, XAT("RESOLUTION"), &res))
		pixsz = card32*res/72/10;
	    else
		pixsz = PSDEFSIZ;
	} else
	    pixsz = PSDEFSIZ;

	/* TODO: how to free memory but retain fid?
	XFreeFont (dsp, fsp);
	*/

	/* add to psfi[] cache */
	psfi = (PSFontInfo*)XtRealloc(static_cast<char *>((void*)psfi),(npsfi+1)*sizeof(PSFontInfo));
	fi = &psfi[npsfi++];
	fi->psname = XtNewString (PSOut::fontName (fam, bold, ital).c_str());
	fi->pixsz = pixsz;
	fi->fid = fid;

	/* done */
	XSetErrorHandler (oldhandler);
	XtFree (fam);
	return (fi);
}

static void
checkState (const char * funcname, XPSState s)
{
	if (xpsc.state != s) {
	    printf ("XPS%s(): state is %d but expected %d\n",
					funcname, (int)xpsc.state, (int)s);
	    abort();
	}
}

/* prepare the named file for writing postscript into.
 * return 0 if ok, else report why with xe_msg(), reset xpsc and return -1.
 */
static int
XPSOpen (char * fn)
{
	checkState ("Open", ASKING);

	FILE *fp = fopend (fn, NULL, "w");
	if (!fp) {
	    xpsc_close();
	    return (-1);
	}

	pso.open (fp);
	xpsc.state = OPEN;

	return (0);
}

/* create the print dialog */
static void
create_print_w()
{
	Widget w;
	Widget f_w, rc_w;
	Widget thinlw_w, letter_w, bandw_w, filetb_w;
	Widget rb_w;
	Arg args[20];
	int n;

	/* create the form dialog -- title gets set later */
	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNiconName, "Print"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	print_w = XtCreatePopupShell ("Print", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (print_w);
	set_something (print_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (print_w, "XEphem*Print.x", printcategory, 0);
	sr_reg (print_w, "XEphem*Print.y", printcategory, 0);

	/* make a rowcolumn for stuff */

	n = 0;
	XtSetArg (args[n], XmNmarginHeight, 10); n++;
	XtSetArg (args[n], XmNmarginWidth, 10); n++;
	XtSetArg (args[n], XmNspacing, 5); n++;
	rc_w = XmCreateRowColumn (print_w, motif_str("VRC"), args, n);
	XtAddCallback (rc_w, XmNhelpCallback, help_cb, 0);
	XtManageChild (rc_w);

	/* make a prompt for the title */

	n = 0;
	w = XmCreateLabel (rc_w, motif_str("TitleL"), args, n);
	set_xmstring (w, XmNlabelString, "Title:");
	XtManageChild (w);

	n = 0;
	title_w = XmCreateTextField (rc_w, motif_str("Title"), args, n);
	wtip (title_w, "Enter desired text to appear across top of print file");
	XtManageChild (title_w);

	/* add a separator */

	n = 0;
	w = XmCreateSeparator (rc_w, motif_str("Sep0"), args, n);
	XtManageChild (w);

	/* form for two side-by-side radio boxes */

	n = 0;
	f_w = XmCreateForm (rc_w, motif_str("PF"), args, n);
	XtManageChild (f_w);

	    /* make the color/B&W radio box */

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    rb_w = XmCreateRadioBox (f_w, motif_str("CGRB"), args, n);
	    XtManageChild (rb_w);

		n = 0;
		color_w = XmCreateToggleButton (rb_w, motif_str("Color"), args, n);
		set_xmstring (color_w, XmNlabelString, " Color");
		wtip (color_w, "When on, attempt to print in full color");
		XtManageChild (color_w);
		sr_reg (color_w, NULL, printcategory, 1);

		n = 0;
		bandw_w = XmCreateToggleButton (rb_w, motif_str("BW"), args, n);
		set_xmstring (bandw_w, XmNlabelString, " Black");
		wtip (bandw_w, "When on, print in black only (no color)");
		XtManageChild (bandw_w);

		/* color inits both */
		XmToggleButtonSetState(bandw_w,
				    !XmToggleButtonGetState(color_w), False);

	    /* make the letter/A4 radio box */

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 30); n++;
	    rb_w = XmCreateRadioBox (f_w, motif_str("PSZ"), args, n);
	    XtManageChild (rb_w);

		n = 0;
		letter_w = XmCreateToggleButton (rb_w, motif_str("Letter"), args, n);
		set_xmstring (letter_w, XmNlabelString, " Letter");
		wtip (letter_w, "Set size for US Letter (8\275x11 inch) paper");
		XtManageChild (letter_w);

		n = 0;
		A4_w = XmCreateToggleButton (rb_w, motif_str("A4"), args, n);
		set_xmstring (A4_w, XmNlabelString, " A4");
		wtip (A4_w, "Set size for A4 (210x297 mm) paper");
		XtManageChild (A4_w);
		sr_reg (A4_w, NULL, printcategory, 1);

		/* A4 inits both */
		XmToggleButtonSetState(letter_w,
				    !XmToggleButtonGetState(A4_w), False);

	    /* make the line width radio box */

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 60); n++;
	    rb_w = XmCreateRadioBox (f_w, motif_str("LWSZ"), args, n);
	    XtManageChild (rb_w);

		n = 0;
		thinlw_w = XmCreateToggleButton (rb_w, motif_str("Thin"), args, n);
		set_xmstring (thinlw_w, XmNlabelString, " Thin lines");
		wtip (thinlw_w, "Use thin lines");
		XtManageChild (thinlw_w);

		n = 0;
		thicklw_w = XmCreateToggleButton (rb_w, motif_str("Thick"), args, n);
		set_xmstring (thicklw_w, XmNlabelString, " Thick lines");
		wtip (thicklw_w, "Use thick lines");
		XtManageChild (thicklw_w);
		sr_reg (thicklw_w, NULL, printcategory, 1);

		/* thick inits both */
		XmToggleButtonSetState(thinlw_w,
				    !XmToggleButtonGetState(thicklw_w), False);

	/* add a separator */

	n = 0;
	w = XmCreateSeparator (rc_w, motif_str("Sep1"), args, n);
	XtManageChild (w);

	/* make the fake "to file" toggle button and filename text field */

	n = 0;
	f_w = XmCreateForm (rc_w, motif_str("FileF"), args, n);
	XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    filetb_w = XmCreateToggleButton (f_w, motif_str("Save"), args, n);
	    set_xmstring (filetb_w, XmNlabelString, " Save to file: ");
	    wtip(filetb_w,"When on, plot will be saved to file named at right");
	    XtManageChild (filetb_w);
	    sr_reg (filetb_w, NULL, printcategory, 1);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, filetb_w); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    filename_w = XmCreateTextField (f_w, motif_str("Filename"), args, n);
	    defaultTextFN (filename_w, 1, "xephem.ps", NULL);
	    wtip (filename_w, "Name of postscript file to create");
	    XtManageChild (filename_w);
	    sr_reg (filename_w, NULL, printcategory, 1);

	/* make the fake "print" toggle button and print command text field */

	n = 0;
	f_w = XmCreateForm (rc_w, motif_str("PrintF"), args, n);
	XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    prtb_w = XmCreateToggleButton (f_w, motif_str("Print"), args, n);
	    set_xmstring (prtb_w, XmNlabelString, " Print command:");
	    wtip (prtb_w, "When set, send postscript directly to printer using command at right");
	    XtManageChild (prtb_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, prtb_w); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    prcmd_w = XmCreateTextField (f_w, motif_str("PrintCmd"), args, n);
	    wtip (prcmd_w, "Command which will print a postscript file given name of file as first and only argument");
	    XtManageChild (prcmd_w);
	    sr_reg (prcmd_w, NULL, printcategory, 1);

	/* connect them together so they work like a radio box */

	XtAddCallback (filetb_w, XmNvalueChangedCallback, toggle_cb,
							    (XtPointer)prtb_w);
	XtAddCallback (prtb_w, XmNvalueChangedCallback, toggle_cb,
							(XtPointer)filetb_w);

	/* value of Save sets both */
	XmToggleButtonSetState(prtb_w, !XmToggleButtonGetState(filetb_w),False);

	/* add another separator */

	n = 0;
	w = XmCreateSeparator (rc_w, motif_str("Sep2"), args, n);
	XtManageChild (w);

	/* add the command buttons across the bottom */

	n = 0;
	XtSetArg (args[n], XmNfractionBase, 10); n++;
	f_w = XmCreateForm (rc_w, motif_str("CmdF"), args, n);
	XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 1); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 3); n++;
	    w = XmCreatePushButton (f_w, motif_str("Ok"), args, n);
	    XtAddCallback (w, XmNactivateCallback, ok_cb, 0);
	    wtip (w, "Commence printing and close this dialog");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 4); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 6); n++;
	    w = XmCreatePushButton (f_w, motif_str("Cancel"), args, n);
	    XtAddCallback (w, XmNactivateCallback, cancel_cb, 0);
	    wtip (w, "Close this dialog and do nothing");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 7); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 9); n++;
	    w = XmCreatePushButton (f_w, motif_str("Help"), args, n);
	    XtAddCallback (w, XmNactivateCallback, help_cb, 0);
	    wtip (w, "Additional information");
	    XtManageChild (w);
}

/* called by either of the Save or Print togle buttons to enforce their
 * radio behavior. client is the opposite Widget.
 */
static void
/* ARGSUSED */
toggle_cb (Widget w, XtPointer client, XtPointer call)
{
	if (XmToggleButtonGetState(w)) {
	    Widget otherw = (Widget)client;
	    XmToggleButtonSetState (otherw, False, False);
	} else
	    XmToggleButtonSetState (w, True, False); /* just like a RB :-) */
}

/* called to reset the pending print query sequence */
static void
no_go()
{
	checkState ("no_go", ASKING);
	xpsc_close();
}

/* called when the Ok button is hit in the print dialog */
/* ARGSUSED */
static void
ok_cb (Widget w, XtPointer client, XtPointer call)
{
	pso.color = XmToggleButtonGetState (color_w);
	pso.a4 = XmToggleButtonGetState (A4_w);
	pso.thick = XmToggleButtonGetState (thicklw_w);
	xpsc.wantpr = XmToggleButtonGetState (prtb_w);

	if (xpsc.wantpr) {
	    /* print */
	    char name[2048];

	    tempfilename (name, "xepr", ".ps");
#if defined(__NUTC__)
	    xpsc.prfile = XtMalloc (PATH_MAX+1);
	    _NutPathToWin32 (name, xpsc.prfile, 1);
#else
	    xpsc.prfile = XtNewString (name);
#endif
	    if (XPSOpen (xpsc.prfile) == 0)
		call_go();

	} else {
	    /* save to file -- ask whether to clobber if it already exits */
	    char *name = XmTextFieldGetString (filename_w);

	    if (existd (name,NULL) == 0 && confirm()) {
		char buf[1024];
		(void) sprintf (buf, "%s exists:\nOk to Overwrite?", name);
		query (print_w, buf, "Yes -- Overwrite", "No -- Cancel",
					    NULL, saveas_confirm, no_go, NULL);
	    } else
		saveas_confirm();

	    XtFree (name);
	}

	XtPopdown (print_w);
}

/* called by Cancel */
/* ARGSUSED */
static void
cancel_cb (Widget w, XtPointer client, XtPointer call)
{
	no_go();
	XtPopdown (print_w);
}

/* called by Help */
/* ARGSUSED */
static void
help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"Select Color or Grayscale;",
"Select Letter or A4 size;",
"Select to save to file (and give filename) or print (and give command);",
"Then press Ok.",
};

	hlp_dialog ("Print", msg, sizeof(msg)/sizeof(msg[0]));
}

/* called when we have confirmed it's ok to clobber an existing save file */
static void
saveas_confirm()
{
	char *name = XmTextFieldGetString (filename_w);
	if (XPSOpen (name) == 0)
	    call_go();
	XtFree (name);
}


/* finished with xpsc */
static void
xpsc_close()
{
	pso.abandon();

	if (xpsc.prfile)
	    XtFree (xpsc.prfile);

	if (xpsc.lcnum)
	    setlocale (LC_NUMERIC, xpsc.lcnum);

	memset (&xpsc, 0, sizeof(xpsc));

}

/* called when it's confirmed to try and print or save */
/* ARGSUSED */
static void
call_go ()
{
	/* call the user's function */
	if (xpsc.go)
	    (*xpsc.go) ();
	else {
	    printf ("call_go() but no (*go)(). state = %d\n", (int)xpsc.state);
	    abort();
	}

	/* clean up if the user forgot */
	switch (xpsc.state) {
	case CLOSED:
	    break;
	case ASKING:
	    printf ("call_go() state = %d\n", (int)xpsc.state);
	    abort();
	    break;	/* :-) */
	case OPEN:
	    XPSClose ();
	    break;
	case XDRAWING:
	    XPSXEnd();
	    XPSClose();
	    break;
	}
}

/* fill a circle with upper left bounding box at [x,y] with diameter diam.
 * use custom bitmaps because many X servers get it poorly.
 */
static void
x_fill_circle (Display * dsp, Drawable win, GC gc, int x, int y, int diam)
{
	static unsigned char star2_bits[] = {
	   0x03, 0x03};
	static unsigned char star3_bits[] = {
	   0x07, 0x07, 0x07};
	static unsigned char star4_bits[] = {
	   0x06, 0x0f, 0x0f, 0x06};
	static unsigned char star5_bits[] = {
	   0x0e, 0x1f, 0x1f, 0x1f, 0x0e};
	static unsigned char star6_bits[] = {
	   0x1e, 0x3f, 0x3f, 0x3f, 0x3f, 0x1e};
	static unsigned char star7_bits[] = {
	   0x1c, 0x3e, 0x7f, 0x7f, 0x7f, 0x3e, 0x1c};
	static unsigned char star8_bits[] = {
	   0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c};
	static unsigned char star9_bits[] = {
	   0x38, 0x00, 0xfe, 0x00, 0xfe, 0x00, 0xff, 0x01, 0xff, 0x01, 0xff,
	   0x01, 0xfe, 0x00, 0xfe, 0x00, 0x38, 0x00};
	static unsigned char star10_bits[] = {
	   0x78, 0x00, 0xfe, 0x01, 0xfe, 0x01, 0xff, 0x03, 0xff, 0x03, 0xff,
	   0x03, 0xff, 0x03, 0xfe, 0x01, 0xfe, 0x01, 0x78, 0x00};
	static unsigned char star11_bits[] = {
	   0xf8, 0x00, 0xfe, 0x03, 0xfe, 0x03, 0xff, 0x07, 0xff, 0x07, 0xff,
	   0x07, 0xff, 0x07, 0xff, 0x07, 0xfe, 0x03, 0xfe, 0x03, 0xf8, 0x00};
	static unsigned char star12_bits[] = {
	   0xf0, 0x00, 0xfe, 0x07, 0xfe, 0x07, 0xfe, 0x07, 0xff, 0x0f, 0xff,
	   0x0f, 0xff, 0x0f, 0xff, 0x0f, 0xfe, 0x07, 0xfe, 0x07, 0xfe, 0x07,
	   0xf0, 0x00};
	static unsigned char *star_bits[] = {
	    NULL,
	    NULL,
	    star2_bits,
	    star3_bits,
	    star4_bits,
	    star5_bits,
	    star6_bits,
	    star7_bits,
	    star8_bits,
	    star9_bits,
	    star10_bits,
	    star11_bits,
	    star12_bits,
	};
	static Pixmap pms[XtNumber(star_bits)];

	/* build the pixmaps the first time through */
	if (!pms[2]) {
	    int i;
	    for (i = 0; i < (int)XtNumber(pms); i++)
		if (star_bits[i])
		    pms[i] = XCreateBitmapFromData (dsp, win,
						(char *)(star_bits[i]), i, i);
	}

	/* see whether the special cases apply */
	if (diam < 1)
	    return;
	if (diam < 2) {
	    XDrawPoint (dsp, win, gc, x, y);
	    return;
	}
	if (diam >= (int)XtNumber(pms)) {
	    XFillArc (dsp, win, gc, x, y, diam, diam, 0, 360*64);
	    return;
	}

	/* draw smaller dots with the bitmaps */
	XSetClipMask (dsp, gc, pms[diam]);
	XSetClipOrigin (dsp, gc, x, y);
	XFillRectangle (dsp, win, gc, x, y, diam, diam);
	XSetClipMask (dsp, gc, None); /* TODO: probably should put back old */
}

/* fill a star with upper left bounding box at [x,y] with diameter diam.
 * try to simulate antialiasing.
 */
static void
x_drawstar (Display * dsp, Drawable win, GC gc, int x, int y, int diam)
{
	static GC gc1;
	XGCValues gcv;
	Pixel hp;

	/* skip if invisible */
	if (diam <= 0)
	    return;

	/* build helper GC first time */
	if (!gc1)
	    gc1 = XCreateGC (dsp, win, 0L, NULL);

	/* 1 and 2 are single pixels */
	if (diam == 1) {
	    XDrawPoint (dsp, win, gc, x, y);	/* already dimmed */
	    return;
	}
	if (diam == 2) {
	    XDrawPoint (dsp, win, gc, x+1, y+1);
	    return;
	}

	/* halo is dimmed version of main color */
	XGetGCValues (dsp, gc, (unsigned long) GCForeground, &gcv);
	hp = haloCache (dsp, gcv.foreground);
	XSetForeground (dsp, gc1, hp);

	/* center with surrounding halo */
	switch (diam) {
	case 3:
	    XFillRectangle (dsp, win, gc1, x, y, 3, 2);
	    XDrawLine (dsp, win, gc, x+1, y, x+1, y+1);
	    break;
	case 4:
	    x += 1;
	    y += 1;
	    diam -= 1;
	    XFillArc (dsp, win, gc, x, y, diam, diam, 0, 360*64);
	    XDrawArc (dsp, win, gc1, x, y, diam, diam, 0, 360*64);
	    break;
	default:
	    XFillArc (dsp, win, gc, x, y, diam, diam, 0, 360*64);
	    XDrawArc (dsp, win, gc1, x, y, diam, diam, 0, 360*64);
	}
}

/* given a pixel, find a dimmed halo color.
 * cache for later.
 */
static Pixel
haloCache (Display *dsp, Pixel p)
{
	static struct _hc { Pixel p, hp; } *hcache;
	static int nhcache;
	XColor xc;
	double r, g, b;
	double h, s, v;
	int i;

	/* check cache */
	for (i = 0; i < nhcache; i++)
	    if (hcache[i].p == p)
		return (hcache[i].hp);

	/* nope, create halo pixel */
	xc.pixel = p;
	XQueryColor (dsp, xe_cm, &xc);
	r = (double)xc.red/65535.0;
	g = (double)xc.green/65535.0;
	b = (double)xc.blue/65535.0;
	toHSV (r, g, b, &h, &s, &v);
	v *= 0.40;
	toRGB (h, s, v, &r, &g, &b);
	xc.red = (int)(r*65535);
	xc.green = (int)(g*65535);
	xc.blue = (int)(b*65535);
	XAllocColor (dsp, xe_cm, &xc);

	/* add to hcache and return */
	hcache = (struct _hc *) realloc(hcache, (nhcache+1)*sizeof(struct _hc));
	hcache[nhcache].p = p;
	hcache[nhcache].hp = xc.pixel;
	return (hcache[nhcache++].hp);
}

