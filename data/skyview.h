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
/* skyview.h: the Sky View's geometry, without a GUI.  [patched] 31, requested by Forrest Cowcat.
 * sv_loc, sv_unloc, sv_other, sv_fullwhere, sv_ano, segisvis, sv_onscrn, objdiam, x_angle,
 * sv_win2im of GUI/xephem/skyviewmenu*.cpp and si_im2win / si_win2im of skyip.cpp moved here
 * line for line.  The view's globals (aa_mode, cyl_proj, sv_altdec, sv_azra, sv_[vhd]fov, sv_w,
 * sv_h, flips) and the FITS image placement (fmag, f[xy]imoff, nup, elf) are passed in SVView.
 */
#ifndef SKYVIEW_H
#define SKYVIEW_H

#include "astro.h"
#include "ip.h"

#define	SV_MAXXW	16000	/* max X Win pos (SHRT_MAX broke XFree 4.2.0) */
#define	SV_MIND		5	/* min diam for non-star non-planet symbols*/

/* where the FITS image sits in the window (was skyip.cpp's statics) */
struct SVImage {
    const FImage *fip;		/* the image */
    double fmag;		/* screen pix / image pix */
    double fximoff, fyimoff;	/* image offsets that put center on screen */
    int nup;			/* set if fim has north up */
    int elf;			/* set if fim has east left */
};

/* how the sky is shown */
struct SVView {
    int aa_mode;		/* 1 for alt/az or 0 for ra/dec */
    int cyl_proj;		/* 1 for cylindrical proj or 0 for spherical */
    int flip_lr, flip_tb;	/* set when want to flip left/right, top/bottom */
    double altdec;		/* view center alt or dec, rads */
    double azra;		/* view center az or ra, rads */
    double vfov, hfov, dfov;	/* vertical, horizontal, diagonal field of view, rads */
    int w, h;			/* size of the drawing area, pixels */
    int imon;			/* set when a FITS image is shown: then im is used */
    SVImage im;
};

/* FITS image coords <-> window coords (was si_im2win / si_win2im) */
extern void svv_im2win (const SVImage &im, double imx, double imy, int winw, int winh,
						int *winxp, int *winyp);
extern void svv_win2im (const SVImage &im, int winx, int winy, int winw, int winh,
						double *imxp, double *imyp);
/* window coords to image coords allowing for the view's flips (was sv_win2im) */
extern void svv_win2im (const SVView &v, int wx, int wy, double *ix, double *iy);

/* x/y of altdec/azra; always set *x/yp, return whether it is really on screen (was sv_loc) */
extern int svv_loc (const SVView &v, double altdec, double azra, int *xp, int *yp);
/* altdec/azra at x/y; return whether x/y is valid (was sv_unloc) */
extern int svv_unloc (const SVView &v, int x, int y, double *altdecp, double *azrap);

/* all coords of altdec/azra (alt/az if aa else dec/ra) at np (was sv_fullwhere) */
extern void svv_fullwhere (Now *np, double altdec, double azra, int aa, double *altp,
					double *azp, double *rap, double *decp);
/* if aa altdec/azra are alt/az, return dec/ra, else the other way (was sv_other) */
extern void svv_other (Now *np, double altdec, double azra, int aa, double *altdecp,
								double *azrap);
/* window x/y <-> alt/az (arg 1) or ra/dec (arg 0); w2x: from ap/bp to x/y (was sv_ano) */
extern int svv_ano (const SVView &v, Now *np, double *ap, double *bp, int *xp, int *yp,
								int w2x, int arg);
/* whether any part of the segment shows; the visible part (was segisvis) */
extern int svv_segisvis (const SVView &v, int x1, int y1, int x2, int y2, int *cx1,
						int *cy1, int *cx2, int *cy2);
/* cheap check whether op can be on screen, without its s_* fields (was sv_onscrn) */
extern int svv_onscrn (const SVView &v, Now *np, Obj *op);
/* diameter in pixels to draw op, given the faint limits (was objdiam) */
extern int svv_objdiam (const SVView &v, Obj *op, int stmag, int ssmag, int dsmag, int magstp);
/* screen angle CCW from 3 o'clock of position angle pa at ra/dec (was x_angle) */
extern double svv_x_angle (const SVView &v, Now *np, double ra, double dec, double pa);

#endif /* SKYVIEW_H */
