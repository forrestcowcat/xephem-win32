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
/* datawins_w.h: the windows of the Data menu, and the rest of the File menu's (64, requested by Forrest
 * Cowcat).  After w32.h.
 */
#ifndef DATAWINS_W_H
#define DATAWINS_W_H

#include <string>

/* filewins_w.cpp */
extern void files_open (void);			/* Data > Files: db_manage */
extern void index_open (void);			/* Data > Index: obj_manage */
extern void favs_open (void);			/* Data > Favorites: fav_manage */
extern void files_catalogs (void);		/* the catalogs in memory changed */
extern int files_altnames (void);		/* db_chkAltNames */
extern int files_load1 (void);			/* db_load1 */
/* syswins_w.cpp */
extern void webdb_open (void);			/* Data > Download: wdb_manage */
extern void fs_open (void);			/* Data > Field stars: fs_manage */
extern void log_open (void);			/* File > System log: msg_manage */
extern void log_add (const char *text);		/* msg_add */
extern void external_open (void);		/* File > External file: mm_external */
extern void stop_open (void);			/* stopd_up: a window with a Stop button, for the network */
extern void stop_close (void);
extern void stop_hide (void);			/* out of the way of a message */
extern bool stop_pressed (void);		/* also lets it be pressed */
/* gallwin_w.cpp */
extern void gallery_open (void);		/* File > Gallery: gal_manage */
extern bool gallery_has (Obj *op);		/* gal_opfind */
extern void gallery_show (Obj *op);		/* gal_opscroll */

#endif /* DATAWINS_W_H */
