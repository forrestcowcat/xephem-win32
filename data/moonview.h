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
/* moonview.h: the planet-with-moons views (Jupiter, Saturn, Uranus, Mars moons), described without a
 * GUI.  [patched] 14, requested by Forrest Cowcat: what jm_draw_map / sm_draw_map / um_draw_map /
 * marsm_draw_map in GUI/xephem/ drew with X is now a DrawList (data/drawlist.h), made here line for
 * line (data/jupview.cpp, data/satview.cpp, data/moonview.cpp), and played back by the GUI.
 */
#ifndef MOONVIEW_H
#define MOONVIEW_H

#include "drawlist.h"

/* the views' colours (their GCs: fg, bg, fg^bg with GXxor) */
enum { MV_FG, MV_BG, MV_XOR };
/* pick lists */
enum { MV_SO_MAIN, MV_SO_SHADOW, MV_SO_TOP, MV_SO_N };
/* steps for the GUI: PostScript copy of the pixmap so far; sky background (d: ra, dec, rads per
 * pixel, radius); user annotation */
enum { MV_HOOK_PSPIXMAP, MV_HOOK_SKYBKG, MV_HOOK_ANNOT };

#define	JUP_MAPW	512		/* jupitermap.gif: width */
#define	JUP_MAPH	256		/* height */
#define	JUP_MAPGRSX	125		/* x of the Great Red Spot */
#define	SAT_MAPW	550		/* saturnNN.gif: width */
#define	SAT_MAPH	242		/* height */

struct MoonViewIn {
    unsigned nx, ny;		/* main drawing area */
    unsigned tnx, tny;		/* top view, if want_top */
    int want_top;
    int sv;			/* Scale slider, 0..100 */
    int fmag;			/* limiting magnitude */
    int flip_tb, flip_lr, brmoons, tags, skybkg;
    DLFont font;
    /* the planet's picture as gif colour indices, NULL: none.  Jupiter: JUP_MAPW x JUP_MAPH;
     * Saturn: SAT_MAPW x SAT_MAPH for the tilt sat_closesttilt() picks, upside down if the tilt is < 0
     */
    const unsigned char *mappix;
    double grsl;		/* Jupiter: GRS System II longitude, degrees (the text field) */
};

/* Jupiter.  md[] as from jupiter_data() */
extern void jup_describe (const MoonViewIn &in, Obj *jop, double jupsize, double cmlII,
    double pole_ra, double pole_dec, MoonData md[J_NMOONS], DrawList &main, DrawList &top);

/* Saturn.  etilt: ring tilt from earth, front +S rads */
extern void sat_describe (const MoonViewIn &in, Obj *sop, double etilt, double satsize,
    double pole_ra, double pole_dec, MoonData md[S_NMOONS], DrawList &main, DrawList &top);
/* the saturnNN.gif closest to the tilt: NN with the sign of the tilt */
extern int sat_closesttilt (double tilt);

/* Uranus, Mars moons */
extern void uranus_describe (const MoonViewIn &in, Obj *uop, double usize,
    MoonData md[U_NMOONS], DrawList &main, DrawList &top);
extern void marsm_describe (const MoonViewIn &in, Obj *mop, double msize,
    MoonData md[M_NMOONS], DrawList &main, DrawList &top);

/* the coordinate conversions behind the views' user annotation (jm_ano, jt_ano, sm_ano, ...): w2x 1 =
 * planet radii to pixels, else back.  return whether visible.
 */
enum MoonViewKind { MV_JUPITER, MV_SATURN, MV_URANUS, MV_MARS };
extern int mv_main_xy (MoonViewKind k, unsigned nx, unsigned ny, int sv, int flip_tb, int flip_lr,
    double *pX, double *pY, int *xp, int *yp, int w2x);
extern int mv_top_xy (MoonViewKind k, unsigned nx, unsigned ny, int sv, int flip_lr, double *pX,
    double *pZ, int *xp, int *yp, int w2x);

#endif /* MOONVIEW_H */
