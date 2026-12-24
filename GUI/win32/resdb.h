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
/* resdb.h: CowKit's X resource database under the name used here.  Both programs share one set of
 * settings: fallbacks[] (GUI/xephem/fallbacks.cpp), then $TELHOME/archive/config/XEphem, then the
 * user's file (~/.xephem/XEphem), the later ones winning.  Written here in 48; 50 moved it into
 * CowKit (cowkit_motif/Xlib/Xrm.h), requested by Forrest Cowcat.
 */
#ifndef RESDB_H
#define RESDB_H

#include <cowkit_motif/Xlib/Xrm.h>

using ResDB = cowkit::motif::XrmDatabase;

#endif /* RESDB_H */
