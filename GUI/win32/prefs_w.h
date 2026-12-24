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
/* prefs_w.h: the Preferences menu's settings for the Windows interface (50; the table was in
 * mainwin.cpp in 48).  No Windows headers: tests/mainmodel_test.cpp uses it too.
 */
#ifndef PREFS_W_H
#define PREFS_W_H

#include "preferences.h"
#include "resdb.h"

/* preferences.cpp's prefsets[]: resource name, tip, label, options (name, label, tip) */
struct PrefOpt { const char *name, *label, *tip; };
struct PrefSet { const char *pdname, *tip, *label; PrefOpt op[3]; };
extern const PrefSet prefsets[];
extern const int NPREFSETS;
extern int prefval[];		/* chosen option of each */

/* set all from the resources, as the toggle buttons get them */
extern void prefs_init (const ResDB &db);
/* option opt of set was chosen; returns 1 if the main window must be redrawn (pref_*_cb) */
extern int prefs_choose (int set, int opt);

#endif /* PREFS_W_H */
