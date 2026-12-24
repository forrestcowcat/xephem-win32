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
/* gallery.h: the image gallery's index, without a GUI.  [patched] 40, requested by Forrest
 * Cowcat.  The catalog reading (readCatalogs' directory scan, read1Catalog, addName), the sort
 * (gt_cmp), the lookups (namefind, gal_opfind), galReset and trimws of
 * GUI/xephem/gallerymenu.cpp moved here line for line.  Its statics are fields of GalIndex.
 */
#ifndef GALLERY_H
#define GALLERY_H

#include <stdio.h>

#include "astro.h"
#include "lilxml.h"

#define	GAL_NMALINC	100	/* n to grow gallery[] each time (NMALINC) */

struct GalIndex {
    XMLEle *galroot[2];		/* XML doc tree for the shar and priv gallery */
    XMLEle **gallery;		/* malloced pointers to all <name> elements */
    int ngallery;		/* n gallery entries in use */
    int mgallery;		/* n gallery entries malloced */
};

/* reset, then read every .gly in dir[0] (shared) and dir[1] (private) */
extern void gl_readCatalogs (GalIndex &G, char *(&dir)[2]);
/* read one gallery index into *dp, adding its <name>s */
extern void gl_read1Catalog (GalIndex &G, FILE *fp, XMLEle **dp, char *idxpath);
extern void gl_addName (GalIndex &G, XMLEle *np);
/* sort gallery[] by name (strnncmp) */
extern void gl_sort (GalIndex &G);
/* index of the first entry named name (ignoring case and whitespace), else -1 */
extern int gl_namefind (GalIndex &G, char *name);
/* ... for any name of op (also its other names in the db) */
extern int gl_opfind (GalIndex &G, Obj *op);
extern void gl_reset (GalIndex &G);
/* trim whitespace off both ends of s IN PLACE */
extern char *gl_trimws (char *s);

#endif /* GALLERY_H */
