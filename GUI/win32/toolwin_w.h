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
/* toolwin_w.h: the tool windows (63, requested by Forrest Cowcat), for mainwin.cpp.  After viewwin_w.h. */
#ifndef TOOLWIN_W_H
#define TOOLWIN_W_H

extern void plot_open (void);			/* toolwin_w.cpp */
extern void list_open (void);
extern void solve_open (void);
extern void progress_open (void);
extern ViewWin *datawin (void);			/* datawin_w.cpp */
extern void datawin_setup (void);		/* 67: its Setup window: dm_setup_cb */
extern void objlist_open (void);		/* 67: skylistwin_w.cpp: Sky View > List: sl_manage */
extern void objlist_close (void);		/* sl_unmanage */
extern void obslog_open (void);			/* 67: obswin_w.cpp: Tools > Observers log book: ol_manage */
extern bool obslog_up (void);			/* ol_isUp */
extern void obslog_set (Obj *op);		/* ol_setObj */
extern ViewWin *pairswin (void);		/* pairswin_w.cpp */
extern ViewWin *coordswin (void);
extern ViewWin *nightwin (void);		/* nightwin_w.cpp */
extern void sun_annotate (XCanvas &cv);		/* 68: the annotation over the Sun's picture */
extern ViewWin *sunwin (void);			/* sunwin_w.cpp */

#endif /* TOOLWIN_W_H */
