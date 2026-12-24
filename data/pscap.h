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
/* pscap.h: what Print... writes below each view's picture, without a GUI.
 *
 * 67, requested by Forrest Cowcat: the Motif views' own xx_ps_annotate() functions, so the Windows
 * interface writes the same page.  site is the site's name, NULL none.
 */
#ifndef PSCAP_H
#define PSCAP_H

#include <string>
#include <vector>

#include "astro.h"
#include "lunarview.h"
#include "marsview.h"
#include "psout.h"
#include "trts.h"

struct PSSky {
    double fov = 0, alt = 0, az = 0, ra = 0, dec = 0;	/* sv_getcenter() */
    double altdec = 0, vfov = 0;		/* the middle in the view's own coordinates */
    bool image = false;				/* an image is shown: */
    std::string imgfile, imgobj;
    bool aa = false, trails = false, compass = false, fliptb = false, fliplr = false;
    bool grid = false, aagrid = false;
    std::string hgrid, vgrid;			/* the steps, as shown */
    int neyep = 0;				/* eyepieces shown, and the largest's size */
    double eyepw = 0, eyeph = 0;
};

struct PSEarthObj {
    const Obj *op;
    double sublat, sublng;
};

struct PSEarth {
    const char *view = "";		/* the projection */
    double lt = 0, lg = 0;		/* map center */
    double sslat = 0, sslong = 0;
    bool marker = false;
    std::vector<PSEarthObj> objs;	/* the targets shown */
};

extern void pscap_jupiter (PSOut &out, Now *np, const char *site, double grs);	/* grs: longitude of the Great Red Spot */
extern void pscap_saturn (PSOut &out, Now *np, const char *site);
extern void pscap_uranus (PSOut &out, Now *np, const char *site);
extern void pscap_marsmoons (PSOut &out, Now *np, const char *site);
extern void pscap_mars (PSOut &out, Now *np, const char *site, const MarsView &mv);
extern void pscap_moon (PSOut &out, Now *np, const char *site, const MoonInfo &minfo, bool sky);	/* sky: the sky background is on */
extern void pscap_night (PSOut &out, Now *np, const char *site);
extern void pscap_sun (PSOut &out, Now *np, double crn);	/* crn: Carrington number */
extern void pscap_solsys (PSOut &out, Now *np, double elt, double elng, const TrState *trail);	/* elt, elng: the eye; trail: what the trails are, NULL none */
extern void pscap_sky (PSOut &out, Now *np, const char *site, const PSSky &sky);
extern void pscap_earth (PSOut &out, Now *np, const char *site, const PSEarth &earth);
extern void pscap_binary (PSOut &out, const char *text);	/* the ephemeris, a line each */

#endif /* PSCAP_H */
