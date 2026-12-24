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
/* solsysview.h: the Solar System view described without a GUI.
 * [patched] 18, requested by Forrest Cowcat: from GUI/xephem/solsysmenu.cpp -- the projection
 * (ss_loc), where a favorite is at a moment (hloc_add's arithmetic) and the drawing of the main and
 * stereo views (ss_redraw, st_redraw, ss_allobj) as a DrawList in the original X call order.
 * The GUI keeps the widgets, the favorites' point lists, the trails dialog and the pens.
 */
#ifndef SOLSYSVIEW_H
#define SOLSYSVIEW_H

#include <vector>

#include "astro.h"
#include "drawlist.h"
#include "trts.h"

/* heliocentric coordinates, and enough info to locate it on screen */
typedef struct {
    Obj o;		/* copy of Obj at the given moment */
    TrTS trts;		/* mjd when Obj was valid and whether to timestamp */
    int sx, sy;		/* main view window coords of object */
    int stx;		/* stereo view x coord (y is the same in both) */
    double x, y, z;	/* heliocentric cartesian coords */
} HLoc;

/* one of "all objects" as drawn in the main view, for picking */
typedef struct {
    Obj *op;		/* into the real DB */
    short sx, stx, sy;	/* dot location on screen */
} AllP;

#define	SS_WANTLBL	FUSER2	/* mark object to be labeled */
#define	SS_MINMAG	3.0	/* minimum mag factor, pixels/AU */
#define	SS_MAXMAG	250.0	/* maximum mag factor, pixels/AU */

/* where the eye is: from the three scales and the stereo parallax */
struct SolSysEye {
    double scale;		/* pixels per au */
    double selt, celt;		/* sin/cos heliocentric lat of eye */
    double selg, celg;		/* sin/cos heliocentric lng of eye (+90) */
    int parallax;		/* stereo: offset of the sun, pixels */
};
extern void ss_eye (SolSysEye &e, int dist_sv, int hlat_sv, int hlng_sv, int parallax);

/* location of hp->{x,y,z} in a window of nx x ny: sets hp->{sx,sy,stx} */
extern void ss_loc (HLoc *hp, const SolSysEye &e, unsigned nx, unsigned ny);

/* the circumstances of favorite op at np into hp (Earth for the MOON, from the SUN) */
extern void ss_hloc (HLoc *hp, Obj *op, Now *np, int lbl);

/* the view's colours (DLOp::color): the background, the ecliptic, "all objects", then one per
 * favorite (SS_FAV + its index) */
enum { SS_BG, SS_ECL, SS_ALL, SS_FAV };

/* what only the GUI can do (DLOp::hook):
 *   SS_HOOK_EFONT  set the ecliptic pen's font;
 *   SS_HOOK_TRAIL  tr_draw from point d[1]-1 to point d[1] of favorite d[0], at d[2],d[3] to
 *                  d[4],d[5], in colour DLOp::color;
 *   SS_HOOK_ANNOT  the user's annotation (ano_draw) */
enum { SS_HOOK_EFONT, SS_HOOK_TRAIL, SS_HOOK_ANNOT };

struct SolSysIn {
    int stview;			/* the stereo view (else the main one) */
    unsigned nx, ny;		/* its size */
    SolSysEye eye;
    int ecliptic, dbtoo, trails, legs, nametags;	/* the options */
    Now *np;
    int (*dateok) (Now *np, Obj *op);	/* the GUI's dateOK: 0 ok, else it says why */
    int nfavs;
    Obj **favs;
    int *npoints;		/* per favorite */
    HLoc **points;		/* per favorite: [0] now, then the trail; sx,sy,stx are set here */
};

struct SolSysOut {
    Obj *allop;			/* "all objects" are drawn with this one's pen (NULL: none) */
    int anytrails;		/* trail segments drawn */
    std::vector<AllP> allp;	/* main view, dbtoo: every "all objects" dot */
};

extern void ss_describe (DrawList &dl, SolSysIn &in, SolSysOut &out);

#endif /* SOLSYSVIEW_H */
