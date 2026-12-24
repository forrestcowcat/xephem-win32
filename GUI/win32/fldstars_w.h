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
/* fldstars_w.h: the field stars from the big catalogs (GSC, USNO, PPM, Tycho, UCAC) for the Sky View,
 * without their setup window (56, requested by Forrest Cowcat): what GUI/xephem/fsmenu.cpp does, set up from
 * its resources.  64: the settings its window (fswin_w.cpp) changes; the stars behind the planets.  No Windows headers.
 */
#ifndef FLDSTARS_W_H
#define FLDSTARS_W_H

#include <string>
#include <vector>

#include "astro.h"

/* the stars within fov (rads) of ra/dec (at np's epoch) to mag, *opp malloced when the count is > 0;
 * -1 if something looks busted (it has said what) */
extern int fs_fetch_w (Now *np, double ra, double dec, double fov, double mag, ObjF **opp);
extern int fs_pmon_w (void);		/* a catalog with proper motions is on */

/* 64: the catalogs */
struct FSSetup {
    enum Cat { GSCCD, GSCCACHE, GSC23, GSC22, USNO, PPM, TYCHO, UCAC, NCAT };
    bool on[NCAT] = {};
    std::string where[NCAT];		/* a directory, a file, an URL */
    bool nodup = true;			/* skip likely duplicates: within sep arc seconds and mag magnitudes */
    std::string sep, mag;
};
extern const FSSetup &fs_setup_w (void);	/* those in use */
extern void fs_exclude_w (FSSetup &s, int cat);	/* cat was turned on: what goes off with that */
extern bool fs_apply_w (FSSetup &s);		/* fs_save: test and use them; false: s has some turned off */
extern int fs_setnodups_w (int on);		/* fs_setnodups: the state before */

/* the field stars around a planet (jm_loadfs ...): fetched again when it has moved */
class ViewStars
{
    public:
	explicit ViewStars (const char *v) : view(v) {}
	void load (Now *np, double ra, double dec, double fov, double mag, double move);
	void clear (void) { stars.clear(); }
	ObjF *data (void) { return (stars.empty() ? NULL : stars.data()); }
	int count (void) const { return ((int)stars.size()); }
    private:
	const char *view;
	std::vector<ObjF> stars;
	double sra = 0, sdec = 0;
};

#endif /* FLDSTARS_W_H */
