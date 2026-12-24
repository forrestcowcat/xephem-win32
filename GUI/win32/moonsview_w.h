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
/* moonsview_w.h: the planet-with-moons views (Jupiter, Saturn, Uranus, the Mars moons) of the Windows
 * interface, without the window: what jupmenu.cpp, satmenu.cpp, uranusmenu.cpp and marsmmenu.cpp do
 * between the widgets and data/moonview.h.  The four Motif files are one here, told apart by a table.
 * 52, requested by Forrest Cowcat.  No Windows headers.
 */
#ifndef MOONSVIEW_W_H
#define MOONSVIEW_W_H

#include <string>
#include <vector>

#include "datatable.h"
#include "moonview.h"
#include "viewres_w.h"
#include "fldstars_w.h"

class PSOut;		/* data/psout.h */

struct MoonsKind {
    MoonViewKind kind;
    int planet, nmoons;
    const char *mapwin;		/* 68: the main drawing area; topda is the other */
    const char *res;		/* the shell's name: XEphem*<res>... */
    const char *upres;		/* resource that tells whether the view is up, NULL: none */
    const char *title, *infotitle, *toptitle;
    const char *stats;		/* the info dialog's name in the resources */
    const char *tv, *topda;	/* the top view's: dialog, drawing area */
    const char *fg, *bg;	/* colour resources */
    const char *font;		/* font resource of the main pen */
    const char *radii;		/* "Jupiter radii" */
    const char *zradii;		/* in the Z column's tip */
    double moviestep;		/* hours */
};
extern const MoonsKind moonskinds[4];	/* by MoonViewKind */

enum { MC_EV, MC_SV, MC_PS, MC_TR, MC_X, MC_Y, MC_Z, MC_RA, MC_DEC, MC_MAG, MC_N };	/* jupmenu's C* */
struct MoonColumn { const char *label, *suffix, *tip; int moononly; };
extern const MoonColumn mooncols[MC_N];

class MoonsScene
{
    public:
	explicit MoonsScene (const MoonsKind &k);
	void colors (void);	/* 66 */
	const MoonsKind &k;

	/* the controls, first from the resources */
	int topview = 0, skybkg, brmoons, tags, flip_tb, flip_lr;
	int scale, limmag;
	std::string grsl;	/* Jupiter: GRS Sys II longitude, as typed */

	XCanvas main, top;	/* resize() them to the drawing areas first */

	/* *_update: compute; draw != 0: also draw main, and top if topview */
	void update (Now *np, int draw);
	void print (PSOut &out);	/* 67: *_print, what goes into the file */

	/* what the info dialog shows */
	DtCell cell[X_MAXNMOONS][MC_N] = {};	/* 63: with the numbers, for the tools */
	std::string tag[X_MAXNMOONS], name[X_MAXNMOONS];
	DtCell extra[2] = {};	/* Jupiter: CML I, II; Saturn: ring tilt from earth, sun */
	std::string stamp;

	/* the popup's lines for what is close to [x,y] on the main (0) or top view; empty: nothing */
	std::vector<std::string> pick (int ontop, int x, int y);

	ViewStars stars;		/* 64: behind it; clear() when the view closes */

    private:
	PickList picks[MV_SO_N];
	VRGif gif;
	int gifct;		/* Saturn: which tilt is in gif */
	int noim = 0;
	XPen pens[3];
	std::string dlfont;
	double pole_ra = 0, pole_dec = 0;
	const unsigned char *map (double etilt);
	static void hook (const DLOp &op, XCanvas &cv, void *arg);
};

#endif /* MOONSVIEW_W_H */
