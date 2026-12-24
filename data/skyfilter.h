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
/* skyfilter.h: the Sky View filter's decisions, without a GUI.  [patched] 39, requested by
 * Forrest Cowcat.  svf_filter_ok, svf_bright_ok, the AutoMag table (svf_initautomag, am_cf) and
 * the pick in svf_automag of GUI/xephem/skyfiltmenu.cpp moved here line for line.  The dialog's
 * rapid-access tables and mag limits (type_table, fclass_table, stmag, ssmag, dsmag, magstp) are
 * passed in SVFilter; the GUI keeps one and the dialog's widgets.
 */
#ifndef SKYFILTER_H
#define SKYFILTER_H

#include "astro.h"

struct SVFilter {
    char type_table[NOBJTYPES];	/* indexed by Obj.o_type */
    char fclass_table[NCLASSES];	/* indexed by Obj.f_class when FIXED */
    int stmag, ssmag, dsmag;	/* faintest star, solar system, deep-sky mags */
    int magstp;			/* mag step per dot size */
};

/* automag settings: one row of the AutoMag resource */
struct SVAutoMag {
    double r;		/* max FOV radius for this mag, rads */
    int st;		/* star faintest mag */
    int ss;		/* sol sys faintest mag */
    int ds;		/* deep-sky faintest mag */
    int s;		/* mag step per dot size */
};

/* 1 if op passes the type/class tables and is possibly bright enough, else 0 */
extern int svf_filter_ok_d (const SVFilter &F, Obj *op);
/* 1 if op is ever possibly brighter than the limits, else 0 */
extern int svf_bright_ok_d (const SVFilter &F, Obj *op);
/* digest the AutoMag resource text am (NULL: none): number of entries, sorted by r, in a malloced
 * *ampp (set only when > 0); messages via host_msg as the original's xe_msg */
extern int svf_initautomag_d (const char *am, SVAutoMag **ampp);
/* the entry of amp (namp > 0) svf_automag uses for fov */
extern int svf_automag_pick (const SVAutoMag *amp, int namp, double fov);

#endif /* SKYFILTER_H */
