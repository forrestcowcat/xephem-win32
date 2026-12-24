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
/* marsview.h: the Mars view, without a GUI.  [patched] 15, requested by Forrest Cowcat: the
 * projection, the shaded and blurred disk, the feature list, the grid, the labels and the size bar
 * of GUI/xephem/marsmenu.cpp moved here line for line (data/marsview.cpp); the drawing is a
 * DrawList (data/drawlist.h) the GUI plays back.
 */
#ifndef MARSVIEW_H
#define MARSVIEW_H

#include <stdio.h>
#include <vector>

#include "drawlist.h"

#define	MARS_IMH	1440		/* n rows in marsmap.jpg */
#define	MARS_IMW	(MARS_IMH*2)	/* n columns */
#define	MARS_BORD	80		/* extra drawing area border for labels/stars */

/* the view's colours (marsmenu.cpp's m_fgc, m_bgc, m_agc) */
enum { MA_FG, MA_BG, MA_ANNOT };
/* steps for the GUI: put the disk image (m_xim) at BORD,BORD; PostScript copy of the pixmap so far;
 * user annotation */
enum { MA_HOOK_IMAGE, MA_HOOK_PSPIXMAP, MA_HOOK_ANNOT };

/* what the view shows now (was marsmenu.cpp's statics) */
struct MarsView {
    Obj *op;			/* current mars info */
    int winsz;			/* n rows&cols in the disk image */
    double cml;			/* current central meridian longitude, rads */
    double slt;			/* current subearth latitude, rads */
    double sslt, cslt;		/*   " handy sin/cos */
    double pa;			/* current N pole position angle, rads */
    double spa, cpa;		/*   " handy sin/cos */
    int seeing;			/* seeing, tenths of arc seconds */
    double cm_dec, sm_dec;	/* handy cos and sin of mars' dec */
    int fakepos;		/* set when cml/slt/pa etc are not true */
    int flip_lr, flip_tb;
};

/* image coords (0 in the center, +x right, +y down) to and from the drawing area's, with flipping */
inline int mars_ix2xx (const MarsView &m, int x) { return MARS_BORD + m.winsz/2 + (m.flip_lr ? -x : x); }
inline int mars_iy2xy (const MarsView &m, int y) { return MARS_BORD + m.winsz/2 + (m.flip_tb ? -y : y); }
inline int mars_xx2ix (const MarsView &m, int x) { return (x - (MARS_BORD + m.winsz/2)) * (m.flip_lr ? -1 : 1); }
inline int mars_xy2iy (const MarsView &m, int y) { return (y - (MARS_BORD + m.winsz/2)) * (m.flip_tb ? -1 : 1); }

/* the surface features of auxil/mars_db */
struct MarsFeature {
    char name[32];		/* name */
    double lt, lg;		/* lat/long, rads +N/+W */
    double dia;			/* dia or largest dimenstion, km */
    int type;			/* index into MarsFeatures::t */
};
struct MarsFeatureType {
    char type[128];		/* type */
    int n;			/* count */
};
struct MarsFeatures {
    std::vector<MarsFeature> f;		/* sorted by name */
    std::vector<MarsFeatureType> t;	/* in the order first seen */
};
/* read fp into mf, replacing what was there.  return the number of features */
extern int mars_read_features (FILE *fp, MarsFeatures &mf);

/* fresh mars info at np: op, cm_dec/sm_dec, cml, slt, pa and their sin/cos; fakepos = 0 */
extern void mars_view_now (MarsView &mv, Now *np);
/* a hand-chosen centre: lat l, long L, pa 0; fakepos = 1 */
extern void mars_view_newpos (MarsView &mv, double l, double L);

/* [x,y] (image coords) to true mars lat/long, rads.  0 if over the planet, else -1 */
extern int mars_xy2ll (const MarsView &mv, int x, int y, double *lp, double *Lp);
/* true mars lat/long to [x,y].  0 if on the front face, else -1 (x,y still computed) */
extern int mars_ll2xy (const MarsView &mv, double l, double L, int *xp, int *yp);

/* the disk: winsz x winsz values, 0 = background, else the grey level 1..255 (the GUI turns it into
 * one of its red ramp colours).  mimage: MARS_IMW x MARS_IMH grey levels.  progress gets 0..99 */
extern void mars_image (const MarsView &mv, const unsigned char *mimage,
    std::vector<unsigned char> &out, void (*progress) (int pct));

/* the smallest feature whose (foreshortened) size covers [x,y] (image coords), else NULL */
extern const MarsFeature *mars_close_feature (const MarsView &mv, const MarsFeatures &mf, int x,
    int y);

/* width and ascent of a string in the label font */
typedef void (*DLTextExtents) (const char *s, int l, int *width, int *ascent, void *arg);

struct MarsDrawIn {
    int grid;				/* draw the grid */
    std::vector<int> selected;		/* features to label, 1-based as XmListGetSelectedPos */
    DLTextExtents extents;
    void *extarg;
};
/* m_drawpm: the whole view */
extern void mars_describe (const MarsView &mv, const MarsFeatures &mf, const MarsDrawIn &in,
    DrawList &dl);
/* m_grid alone, as when the Grid option is turned on */
extern void mars_describe_grid (const MarsView &mv, DrawList &dl);

#endif /* MARSVIEW_H */
