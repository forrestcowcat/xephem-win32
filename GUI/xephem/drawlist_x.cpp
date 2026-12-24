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
/* drawlist_x.cpp: see drawlist_x.h.  [patched] 14, requested by Forrest Cowcat.
 * The X calls are the ones the views made themselves before 14, in the same order.
 */
#include <stdlib.h>
#include <vector>

#include <Xm/Xm.h>

#include "xephem.h"
#include "drawlist_x.h"

/* the XImage code of jm_fimage / jm_timage */
static void
put_image (const DLOp &op, const DLXTarget &t)
{
	Display *dsp = t.dsp;
	XImage *xip;
	int depth;
	int bpp;
	int nbytes;
	char *data;
	int sz = op.w, x, y;

	/* create a working image */
	get_something (t.depth_w, XmNdepth, (XtArgVal)&depth);
	bpp = depth>=17 ? 32 : (depth >= 9 ? 16 : 8);
	nbytes = op.w*op.h*bpp/8;
	data = XtMalloc (nbytes);
	xip = XCreateImage (dsp, DefaultVisual (dsp, DefaultScreen(dsp)),
	    /* depth */         depth,
	    /* format */        ZPixmap,
	    /* offset */        0,
	    /* data */          data,
	    /* width */         op.w,
	    /* height */        op.h,
	    /* pad */           bpp,
	    /* bpl */           0);
	xip->bitmap_bit_order = LSBFirst;
	xip->byte_order = LSBFirst;

	for (y = 0; y < op.h; y++)
	    for (x = 0; x < op.w; x++) {
		int i = op.img[(size_t)y*sz + x];
		unsigned long p = i < 0 ? t.imgbg : t.imgpix[i];
		if (i >= 0 && op.bgidx >= 0 && p == t.imgpix[op.bgidx])
		    p = t.imgbg;
		XPutPixel (xip, x, y, p);
	    }

	/* copy to win */
	XPutImage (dsp, t.win, t.gcs[op.color], xip, 0, 0, op.x, op.y, op.w, op.h);

	/* done */
	free ((void *)xip->data);
	xip->data = NULL;
	XDestroyImage (xip);
}

void
dl_render (const DrawList &dl, const DLXTarget &t)
{
	Display *dsp = t.dsp;
	Drawable win = t.win;

	for (const DLOp &op : dl.ops) {
	    GC gc = t.gcs[op.color];

	    switch (op.kind) {
	    case DL_FILLRECT:
		if (op.ps)
		    XPSFillRectangle (dsp, win, gc, op.x, op.y, op.w, op.h);
		else
		    XFillRectangle (dsp, win, gc, op.x, op.y, op.w, op.h);
		break;
	    case DL_LINE:
		if (op.ps)
		    XPSDrawLine (dsp, win, gc, op.x, op.y, op.w, op.h);
		else
		    XDrawLine (dsp, win, gc, op.x, op.y, op.w, op.h);
		break;
	    case DL_LINES: {
		std::vector<XPoint> xp (op.pts.size()/2);
		for (size_t i = 0; i < xp.size(); i++) {
		    xp[i].x = (short)op.pts[2*i];
		    xp[i].y = (short)op.pts[2*i+1];
		}
		int mode = op.mode ? CoordModePrevious : CoordModeOrigin;
		if (op.ps)
		    XPSDrawLines (dsp, win, gc, xp.data(), (int)xp.size(), mode);
		else
		    XDrawLines (dsp, win, gc, xp.data(), (int)xp.size(), mode);
		break;
		}
	    case DL_POINT:
		if (op.ps)
		    XPSDrawPoint (dsp, win, gc, op.x, op.y);
		else
		    XDrawPoint (dsp, win, gc, op.x, op.y);
		break;
	    case DL_STAR:
		XPSDrawStar (dsp, win, gc, op.x, op.y, op.w);
		break;
	    case DL_STRING:
		if (op.ps)
		    XPSDrawString (dsp, win, gc, op.x, op.y, op.text.data(), (int)op.text.size());
		else
		    XDrawString (dsp, win, gc, op.x, op.y, op.text.data(), (int)op.text.size());
		break;
	    case DL_FILLARC:
		if (op.ps)
		    XPSFillArc (dsp, win, gc, op.x, op.y, op.w, op.h, op.a1, op.a2);
		else
		    XFillArc (dsp, win, gc, op.x, op.y, op.w, op.h, op.a1, op.a2);
		break;
	    case DL_ARC:
		if (op.ps)
		    XPSDrawArc (dsp, win, gc, op.x, op.y, op.w, op.h, op.a1, op.a2);
		else
		    XDrawArc (dsp, win, gc, op.x, op.y, op.w, op.h, op.a1, op.a2);
		break;
	    case DL_IMAGE:
		put_image (op, t);
		break;
	    case DL_PICK:
		t.lists[op.list].v.push_back (PickObj{op.obj, op.x, op.y});
		break;
	    case DL_PICKRESET:
		t.lists[op.list].reset();
		break;
	    case DL_HOOK:
		if (t.hook)
		    (*t.hook) (op, win, t.hookarg);
		break;
	    case DL_POINTS: {	/* [patched] 18: the batched kinds */
		std::vector<XPoint> xp (op.pts.size()/2);
		for (size_t i = 0; i < xp.size(); i++) {
		    xp[i].x = (short)op.pts[2*i];
		    xp[i].y = (short)op.pts[2*i+1];
		}
		int mode = op.mode ? CoordModePrevious : CoordModeOrigin;
		if (op.ps)
		    XPSDrawPoints (dsp, win, gc, xp.data(), (int)xp.size(), mode);
		else
		    XDrawPoints (dsp, win, gc, xp.data(), (int)xp.size(), mode);
		break;
		}
	    case DL_SEGMENTS: {
		std::vector<XSegment> xs (op.pts.size()/4);
		for (size_t i = 0; i < xs.size(); i++) {
		    xs[i].x1 = (short)op.pts[4*i];
		    xs[i].y1 = (short)op.pts[4*i+1];
		    xs[i].x2 = (short)op.pts[4*i+2];
		    xs[i].y2 = (short)op.pts[4*i+3];
		}
		if (op.ps)
		    XPSDrawSegments (dsp, win, gc, xs.data(), (int)xs.size());
		else
		    XDrawSegments (dsp, win, gc, xs.data(), (int)xs.size());
		break;
		}
	    case DL_ARCS: {
		std::vector<XArc> xa (op.pts.size()/6);
		for (size_t i = 0; i < xa.size(); i++) {
		    xa[i].x = (short)op.pts[6*i];
		    xa[i].y = (short)op.pts[6*i+1];
		    xa[i].width = (unsigned short)op.pts[6*i+2];
		    xa[i].height = (unsigned short)op.pts[6*i+3];
		    xa[i].angle1 = (short)op.pts[6*i+4];
		    xa[i].angle2 = (short)op.pts[6*i+5];
		}
		if (op.ps)
		    XPSDrawArcs (dsp, win, gc, xa.data(), (int)xa.size());
		else
		    XDrawArcs (dsp, win, gc, xa.data(), (int)xa.size());
		break;
		}
	    case DL_FILLARCS: {	/* [patched] 35 */
		std::vector<XArc> xa (op.pts.size()/6);
		for (size_t i = 0; i < xa.size(); i++) {
		    xa[i].x = (short)op.pts[6*i];
		    xa[i].y = (short)op.pts[6*i+1];
		    xa[i].width = (unsigned short)op.pts[6*i+2];
		    xa[i].height = (unsigned short)op.pts[6*i+3];
		    xa[i].angle1 = (short)op.pts[6*i+4];
		    xa[i].angle2 = (short)op.pts[6*i+5];
		}
		if (op.ps)
		    XPSFillArcs (dsp, win, gc, xa.data(), (int)xa.size());
		else
		    XFillArcs (dsp, win, gc, xa.data(), (int)xa.size());
		break;
		}
	    case DL_RECTS:
	    case DL_FILLRECTS: {	/* [patched] 35 */
		std::vector<XRectangle> xr (op.pts.size()/4);
		for (size_t i = 0; i < xr.size(); i++) {
		    xr[i].x = (short)op.pts[4*i];
		    xr[i].y = (short)op.pts[4*i+1];
		    xr[i].width = (unsigned short)op.pts[4*i+2];
		    xr[i].height = (unsigned short)op.pts[4*i+3];
		}
		if (op.kind == DL_RECTS) {
		    if (op.ps)
			XPSDrawRectangles (dsp, win, gc, xr.data(), (int)xr.size());
		    else
			XDrawRectangles (dsp, win, gc, xr.data(), (int)xr.size());
		} else {
		    if (op.ps)
			XPSFillRectangles (dsp, win, gc, xr.data(), (int)xr.size());
		    else
			XFillRectangles (dsp, win, gc, xr.data(), (int)xr.size());
		}
		break;
		}
	    case DL_FILLPOLY: {	/* [patched] 27 */
		std::vector<XPoint> xp (op.pts.size()/2);
		for (size_t i = 0; i < xp.size(); i++) {
		    xp[i].x = (short)op.pts[2*i];
		    xp[i].y = (short)op.pts[2*i+1];
		}
		int mode = op.mode ? CoordModePrevious : CoordModeOrigin;
		if (op.ps)
		    XPSFillPolygon (dsp, win, gc, xp.data(), (int)xp.size(), op.a1, mode);
		else
		    XFillPolygon (dsp, win, gc, xp.data(), (int)xp.size(), op.a1, mode);
		break;
		}
	    }
	}
}
