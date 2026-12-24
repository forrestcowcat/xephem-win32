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
/* closepairs.h: the Close Pairs tool's search, without a GUI.  [patched] 40, requested by Forrest
 * Cowcat.  init_bands, add_obj, free_band, racmp_f, find_close, add_pair, pair_cmpf and the list
 * lines of dspl_pairs of GUI/xephem/closemenu.cpp moved here line for line.  The progress meter
 * (pm_set) is a callback.
 */
#ifndef CLOSEPAIRS_H
#define CLOSEPAIRS_H

#include <string>
#include <vector>

#include "astro.h"

#define	CP_MINSEP	degrad(.1)	/* smallest sep the dialog allows (MINSEP) */

/* record of a band.
 * opp is malloced -- can hold nmem, nuse of which are in use.
 */
typedef struct {
    int nuse;		/* number of Obj * actually in use in opp now */
    int nmem;		/* number of Obj * there is room for in opp now */
    Obj **opp;		/* malloced list of Object pointers, or NULL */
} CPBand;

/* record of a pair.
 * used to collect pairs as the bands are scanned.
 */
typedef struct {
    Obj *op1, *op2;	/* two objects */
    float sep;		/* separation, rads (float to save memory) */
} CPPair;

typedef void (*CPProgress) (int percent);	/* pm_set; may be NULL */

/* deal the db objects brighter than mag (and up, when topocentric) into bands of sep: number of
 * bands at *bpp, or -1 (it said why) */
extern int cp_init_bands (double sep, double mag, CPBand **bpp, CPProgress pm_set);
extern void cp_free_band (CPBand bp[], int nb);
/* pairs closer than maxsep in *ppp (malloced; free it even on -1): count or -1 */
extern int cp_find_close (CPBand bp[], int nb, double maxsep, int wander, int ownmoons,
						CPPair **ppp, CPProgress pm_set);
/* sort pp, drop duplicates, the list's lines (as dspl_pairs made them) */
extern void cp_lines (CPPair pp[], int np, std::vector<std::string> &lines, CPProgress pm_set);
/* "Found n ... Pairs <= sep" */
extern void cp_count_msg (char buf[128], int ns, double sep);

#endif /* CLOSEPAIRS_H */
