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
/* drawlist_w.h: play a DrawList (data/drawlist.h) back on an XCanvas -- the Windows interface's
 * GUI/xephem/drawlist_x.cpp.  49, requested by Forrest Cowcat.  The same calls in the same order,
 * with the screen half of the XPS* calls (ps.cpp: x_fill_circle's small dots, x_drawstar's halo),
 * so a view comes out with the pixels it has on X.  No Windows or X headers: tests/drawlist_w_test.cpp
 * checks it on Linux against the X calls themselves.
 */
#ifndef DRAWLIST_W_H
#define DRAWLIST_W_H

#include <stdint.h>

#include "drawlist.h"
#include "psout.h"
#include "xcanvas.h"

struct DLWTarget {
    XCanvas *cv;
    const XPen *pens;		/* indexed by DLOp::color: the view's GCs */
    PickList *lists;		/* indexed by DLOp::list */
    const uint32_t *imgpix;	/* DL_IMAGE: pixel of each index */
    uint32_t imgbg;		/* DL_IMAGE: pixel of index -1 */
    void (*hook) (const DLOp &op, XCanvas &cv, void *arg);
    void *hookarg;
};

extern void dl_render_w (const DrawList &dl, const DLWTarget &t);

/* Print... (67): what the original's XPS* calls draw on cv while out is set also goes into the
 * PostScript file.  A view's print() sets it around one redraw. */
struct DLWPrint {
    PSOut *out = NULL;
    const XCanvas *cv = NULL;		/* the picture that is printed (xpsc.win) */
    bool paperset = false;
    uint32_t papercolor = 0;		/* draws as no ink */
};
extern DLWPrint dlw_ps;

/* fit [x0,y0] w x h into pwid x phei inches at the top of the page and draw(); then out is ready for
 * the caption (data/pscap.h).  halves: round the width as most views do */
template <class F> void
dlw_print (PSOut &out, const XCanvas &cv, int x0, int y0, int w, int h, int pw, int px0, F draw)
{
	out.begin (x0, y0, w, h, px0, 10*72, pw);
	dlw_ps = DLWPrint();
	dlw_ps.out = &out;
	dlw_ps.cv = &cv;
	draw();
	dlw_ps = DLWPrint();
	out.end();
}

/* XPSPaperColor */
inline void
dlw_paper (uint32_t rgb)
{
	dlw_ps.paperset = true;
	dlw_ps.papercolor = rgb;
}

/* XPSPixmap: what is on cv so far.  bg: this colour is white; -1 none */
extern void dlw_pspixmap (const XCanvas &cv, int w, int h, int64_t bg, bool black);

/* the XPS* calls of the views that do not use a DrawList: on cv, and into the file */
namespace xps {
extern void fillRectangle (XCanvas &cv, const XPen &p, int x, int y, int w, int h);
extern void drawRectangle (XCanvas &cv, const XPen &p, int x, int y, int w, int h);
extern void drawLine (XCanvas &cv, const XPen &p, int x1, int y1, int x2, int y2);
extern void drawLines (XCanvas &cv, const XPen &p, const std::vector<int> &xy, int mode);
extern void drawArc (XCanvas &cv, const XPen &p, int x, int y, int w, int h, int a1, int a2);
extern void fillArc (XCanvas &cv, const XPen &p, int x, int y, int w, int h, int a1, int a2);
extern void fillArcs (XCanvas &cv, const XPen &p, const std::vector<int> &xywhaa);
extern void drawString (XCanvas &cv, const XPen &p, int x, int y, const char *s, int n);
/* only the file's half */
extern void ellipse (const XCanvas &cv, const XPen &p, const int e[7], bool fill);
extern void turned (const XCanvas &cv, const XPen &p, double angle, double mag, int x, int y, const char *s, int align);
}

/* ps.cpp's screen helpers */
extern void dlw_fill_circle (XCanvas &cv, const XPen &p, int x, int y, int diam);
extern void dlw_drawstar (XCanvas &cv, const XPen &p, int x, int y, int diam);
extern uint32_t dlw_halo (uint32_t rgb);	/* haloCache on a 24-bit TrueColor screen */

/* RGB <-> HSV, all [0..1) */
extern void dlw_toHSV (double r, double g, double b, double *hp, double *sp, double *vp);
extern void dlw_toRGB (double h, double s, double v, double *rp, double *gp, double *bp);

#endif /* DRAWLIST_W_H */
