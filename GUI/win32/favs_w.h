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
/* favs_w.h: the favorite objects of the Windows interface (54, requested by Forrest Cowcat): the list
 * behind GUI/xephem/favmenu.cpp's window -- read from the favorites file when first asked for, the
 * same functions.  64: what its window (favwin_w.cpp) does to it.  No Windows headers.
 */
#ifndef FAVS_W_H
#define FAVS_W_H

#include <functional>
#include <string>

#include "astro.h"

extern void fav_add (Obj *op);			/* add, or replace the one of that name */
extern int fav_already (const char *name);	/* its index, or -1 */
extern int fav_get_loaded (Obj ***oppp);	/* those that are on; don't free the list */
extern void fav_newdb (void);			/* the database changed: look them up again */
extern Obj *fav_scan (int *np, int typemask);	/* db_scan's: those on and not in the database */

/* 64: the whole list, on or not */
extern int fav_count (void);
extern bool fav_ison (int i);
extern const char *fav_name (int i);
extern std::string fav_line (int i);		/* in .edb format */
extern void fav_seton (int i, bool on);
extern void fav_move (int i, int by);		/* up (-1) or down (1) */
extern void fav_del (int i);
extern bool fav_addline (const std::string &line, const std::function<bool (const char *name)> &ask);
extern std::string fav_file (void);
extern bool fav_load (const std::string &fn);
extern std::string fav_save (const std::string &name);
extern std::function<void ()> fav_changed;	/* called after any change */

#endif /* FAVS_W_H */
