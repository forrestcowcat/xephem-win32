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
/* lunarview.h: the Moon view's image and lunar features, without a GUI.  [patched] 23, requested
 * by Forrest Cowcat: from GUI/xephem/moonmenu.cpp, moved line for line (data/lunarview.cpp) --
 * reading and shrinking auxil/moon.fts, black and white dithering, flips, the image <-> lunar
 * coordinates, sunrise longitude, libration and age (m_info), the earthshine edges and the shaded
 * image as gray levels (image_setup), and the lunar feature database (lo/lodb.xml).
 * (moonview.h is the planets' moons; this is our Moon.)
 */
#ifndef LUNARVIEW_H
#define LUNARVIEW_H

#include <vector>

#include "astro.h"
#include "drawlist.h"

/* the moon image; obviously, size and centering metrics are tuned to a particular image */
#define	LV_XEVERS	3	/* required version in header */
#define LV_MOONRAD	311	/* radius of moon image, pixels */
#define LV_TOPMARG	25	/* top margin of moon image, pixels */
#define LV_LEFTMARG	25	/* left margin of moon image, pixels */
#define	LV_MNROWS	670	/* number of rows in moon image */
#define	LV_MNCOLS	670	/* number of columns in moon image */
#define	LV_CLNG	degrad(-4.6)	/* longitude of image center, rads east */
#define	LV_CLAT	degrad(1.0)	/* latitude of image center, rads north */
#define	LV_SYNP		29.53	/* average synodic period, days */
#define	LV_ESHINEF	10	/* earthshine factor range: 0 .. this */

typedef struct {
    double curlt, curlg;	/* lat/long under cursor */
    double cursunalt;		/* sun alt under cursor now */
    double curnsrt;		/* next sunrise under cursor, tz mjd */
    double curnsst;		/* next sunset under cursor, tz mjd */
    double srlng;		/* longitude of the rising sun */
    double sslat;		/* lat of subsolar point */
    double llat, llong;		/* current libration in lat and long */
    double limb;		/* limb angle, rads ccw from up */
    double tilt;		/* angle of limb tilt, degrees towards earth */
    double age;			/* days since new moon */
} MoonInfo;

/* lunar database */
typedef struct {
    char *name;			/* malloced name */
    char *type;			/* malloced type (may be shared) */
    double lt, lg;		/* lunar coords, lat N and long E, rads */
    int x, y;			/* image location, X pixels coords */
    char pl;			/* whether want label */
    char **lofiles;		/* malloced list of lunar orbiter file names */
    int nlofiles;		/* number of lofiles */
} MoonDB;

/* what the view shows now (was moonmenu.cpp's statics) */
struct LunarView {
    unsigned char *mimage;	/* malloced array of the moon image at its current size */
    int topmarg, leftmarg;	/* current TOPMARG/LEFTMARG after resize */
    int moonrad;		/* current MOONRAD after resize, pixels */
    int mnrows, mncols;		/* current size of image after resize, pixels */
    MoonInfo minfo;		/* stats about the current situation */
    MoonDB *moondb;		/* malloced array from file */
    int nmoondb;		/* entries in moondb[] */
};

/* read auxil/moon.fts and shrink it by f into lv (mimage and the metrics); dither to 0/255 when bw.
 * return 0, else -1 with the reason in msg[] (lv unchanged).
 */
extern int lv_load (LunarView &lv, const char *sharedir, int f, int bw, char msg[]);	/* msg: 3072 */
extern void lv_resize (unsigned char *in, int nr, int nc, int f, unsigned char *out);
extern void lv_bwdither (LunarView &lv);
extern void lv_fliplr (LunarView &lv);
/* return 0, else -1 with msg[] (rows too long; mimage unchanged) */
extern int lv_fliptb (LunarView &lv, char msg[]);

/* image [x,y] <-> lunar lat/long; see lunarview.cpp */
extern int lv_xy2ll (const LunarView &lv, int x, int y, double *ltp, double *lgp);
extern int lv_ll2xy (const LunarView &lv, double lt, double lg, int *xp, int *yp);

/* m_info: fill lv.minfo for np (and the point under the cursor, lv.minfo.curlt/curlg) */
extern void lv_info (LunarView &lv, Now *np);

/* earthshine edges of image row y (fliplr: the image is flipped left/right) */
extern int lv_esedges (const LunarView &lv, int fliplr, int y, double sinsrl, int right,
							int *lxp, int *rxp);
/* image_setup: gray level 0..nmgray-1 of each pixel [fy*mncols + x], earthshine factor esf */
extern void lv_shade (const LunarView &lv, int fliplr, int fliptb, int esf, int nmgray,
							std::vector<int> &v);

/* the feature database: return 0; -1 with msg[] (an error); 1 with msg[] (read, but empty) */
extern int lv_readdb (LunarView &lv, const char *sharedir, char msg[]);
extern void lv_freedb (LunarView &lv);
extern void lv_dbloc (LunarView &lv);
/* the entry closest to image [x,y] (with flips), or NULL */
extern MoonDB *lv_closest (const LunarView &lv, int fliplr, int fliptb, int x, int y);

/* [patched] 24: the strokes drawn over the image (m_umbra, m_sub, m_mark_libr, m_grid, m_labels,
 * m_orientation) as drawing lists, in the original X call order, in window coordinates (image +
 * LV_BORD).  Colours: the view's two pens.  Hooks: steps only the GUI can do. */
#define	LV_BORD		150	/* extra drawing area border for labels/stars */
#define	LV_LMFRAC	40	/* libr marker is 1/x this of total size */
#define	LV_LGAP		20	/* gap between NSEW labels and image edge */
enum { LV_FG, LV_ANNOT, LV_NCOLORS };		/* m_fgc, m_agc */
enum { LVH_FONT,	/* XSetFont (m_agc, the view's font) */
       LVH_DASH,	/* m_fgc to LineOnOffDash */
       LVH_SOLID };	/* m_fgc back to LineSolid */
struct LVDrawIn {
    int fliplr, fliptb;		/* the flip options (the image itself is flipped already) */
    int labels, spacecraft;	/* the Labels and Spacecraft options */
    int shrink;			/* current shrink factor (1 = full size) */
    int fw, fa, fd;		/* the font's "W": width, ascent, descent */
};
extern void lv_umbra (const LunarView &lv, Now *np, const LVDrawIn &in, DrawList &dl);
extern void lv_sub (const LunarView &lv, const LVDrawIn &in, DrawList &dl);
extern void lv_mark_libr (const LunarView &lv, const LVDrawIn &in, DrawList &dl);
extern void lv_grid (const LunarView &lv, const LVDrawIn &in, DrawList &dl);
extern int lv_wantlabel (const MoonDB *mp, const LVDrawIn &in);
extern void lv_labels (const LunarView &lv, const LVDrawIn &in, DrawList &dl);
extern void lv_orientation (const LunarView &lv, const LVDrawIn &in, DrawList &dl);

#endif /* LUNARVIEW_H */
