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
/* imtools.h: the Sky View image tools' numbers, without a GUI.  [patched] 41, requested by
 * Forrest Cowcat.  From GUI/xephem/skyip.cpp, line for line: the histogram, the contrast
 * presets and colormap (state in SIContrast; the gamma scale and the Reverse toggle are
 * fields the GUI copies to and from its widgets), the whole-image stats, and the zoom
 * magnification (into an SVImage).  From GUI/xephem/imregmenu.cpp: the 2-star registration
 * transform, applying it to the pixels and to the WCS.  From GUI/xephem/skyfits.cpp: the
 * time of observation from the FITS header.
 */
#ifndef IMTOOLS_H
#define IMTOOLS_H

#include "astro.h"
#include "ip.h"
#include "skyview.h"

/* zoom support (moved from GUI/xephem/skyip.h) */
typedef struct {
    int x0, y0, x1, y1;		/* aoi corners */
    double ad;			/* alt/dec */
    double ar;			/* az/ra */
    double fov;			/* fov */
} ZM_Undo;			/* info about each undo level */

/* contrast state, the statics of skyip.cpp */
struct SIContrast {
    int lopix, hipix;		/* current LUT lo and hi image pixel values */
    int *histo;			/* malloced histogram of current image */
    int h_mini, h_maxi;		/* histo[] index to first and last pixel used */
    int h_peaki;		/* index of largest value in histo[] */
    char *colormap;		/* malloced gray[] indeces for current image */
    int ngray;			/* number of pixels usable in gray[] (in) */
    int want_inv;		/* set when want inverse video effect */
    ImStats wims;		/* handy stats for whole image */
    int gamma;			/* gamma scale value: in, and out when gamma_set */
    int gamma_set;		/* set when the gamma scale must be set to gamma */
    int inv_set;		/* set when the Reverse toggle must be set to want_inv */
};

extern char sic_lopixkw[], sic_hipixkw[], sic_gammakw[];	/* our FITS keywords */

extern void sic_setMag (SVImage &im, int ww, int wh, double imx, double imy, double imw,
    double imh);
extern void sic_chooseMag (SVImage &im, int ww, int wh, int lr, int tb, ZM_Undo *zp, int nz);
extern void sic_build_histo (SIContrast &C, FImage *fip);
extern void sic_build_colormap (SIContrast &C);
extern void sic_defContrast (SIContrast &C, FImage *fip);
extern void sic_mcontrast (SIContrast &C);
extern void sic_sharper (SIContrast &C);
extern void sic_duller (SIContrast &C);
extern void sic_narrow (SIContrast &C);
extern void sic_wide (SIContrast &C);
extern void sic_full (SIContrast &C);
extern void sic_brighter (SIContrast &C);
extern void sic_darker (SIContrast &C);
extern void sic_wholeStats (SIContrast &C, const FImage *fip);

/* image registration (imregmenu.cpp) */
typedef struct {
    double x0, y0;			/* one star coord */
    double x1, y1;			/* second star coord */
} StarPair;				/* pair of star coords */

typedef struct {
    double A, B, C, D, E, F;		/* x' = Ax+By+C y' = Dx+Ey+F */
    double scale, theta;		/* scale and rotation (rads) */
} XForm;				/* linear 2D transform */

extern void imr_find2dXform (StarPair *s0, StarPair *s1, XForm *xf);
extern void imr_imXform (FImage *s, FImage *d, XForm *xf);
extern void imr_wcsXform (FImage *im, StarPair *s0, StarPair *s1, XForm *xf);

/* skyfits.cpp */
extern int imt_fitsObs (FImage *fip, double *mjdp);

#endif /* IMTOOLS_H */
