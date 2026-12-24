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
/* telwin_w.h: the telescope's windows of the Windows interface: the INDI control panel (indiwin_w.cpp:
 * indimenu.cpp), the INDI configuration and the two fifos (scopewin_w.cpp: scope.cpp, skyfifos.cpp).
 * 68, requested by Forrest Cowcat.  After w32.h; indiprops.h (net.h) goes before astro.h.
 */
#ifndef TELWIN_W_H
#define TELWIN_W_H

#include <string>

#include "indiprops.h"
#include "astro.h"

/* indiwin_w.cpp */
extern void indi_open (void);			/* indi_manage */
extern void indi_start (void);			/* indi_createShell: connects if Connect is on; not shown */
extern IndiProps &indi_props (void);

/* scopewin_w.cpp */
extern void scope_open (void);			/* sc_manage */
extern void scope_close (void);			/* sc_unmanage */
extern void scope_gethost (std::string &host, std::string &port);	/* sc_gethost */
extern void tel_start (void);			/* when Sky View is made: the inbound fifo, the marker, INDI */
extern bool tel_on (void);			/* telIsOn */
extern void tel_goto (Obj *op);			/* telGoto */

/* skywin_w.cpp */
extern void sky_scopemark (Obj *op);		/* sv_scopeMark */
extern bool sky_hznok (Obj *op);		/* sv_hznOpOk */
extern void sky_keeptel (bool on);		/* sv_showkeeptelvis */
extern void sky_image (FImage *fip, const std::string &name);	/* sf_newFITS; takes fip's memory */

#endif /* TELWIN_W_H */
