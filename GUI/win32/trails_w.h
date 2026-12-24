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
/* trails_w.h: the drawing half of GUI/xephem/trailmenu.cpp for the Windows interface (54, requested
 * by Forrest Cowcat): tr_draw with its time stamps, and the trail state resource.  The set up
 * window is trailwin_w.cpp.  No Windows headers.
 */
#ifndef TRAILS_W_H
#define TRAILS_W_H

#include <functional>

#include "trts.h"
#include "xcanvas.h"

/* tr_draw: a line from [lx,ly] to [x,y], with a tick mark and stamp at its end (tp) and maybe its
 * start (ltp); mark: the stamp in brackets */
extern void trw_draw (XCanvas &cv, const XPen &gc, int mark, int ticklen, const TrTS *tp, const TrTS *ltp,
    const TrState &s, int lx, int ly, int x, int y);

/* tr_getres, tr_setres: s stays as it is if there is no such resource */
extern void trw_getres (const char *name, TrState &s);
extern void trw_setres (const char *name, TrState &s);

/* TrCB: the time stamps and options chosen; 0: ok, the dialog may close */
typedef std::function<int (TrTS *ts, TrState *statep)> TrwCB;

/* dateOK (xmisc.cpp): 0 ok, else -1 after saying why */
extern int trw_dateok (Now *np, Obj *op);

#ifdef W32_H
/* trailwin_w.cpp: ask how to make a trail (tr_setup); cb is called when Ok or Apply is pressed.  The
 * dialog goes when closed, or with its owner.  After w32.h */
extern void tr_setup_w (HWND owner, const char *title, const char *hdr, const TrState &init, const TrwCB &cb);
#endif

#endif /* TRAILS_W_H */
