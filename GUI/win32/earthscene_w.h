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
/* earthscene_w.h: the Earth view of the Windows interface without its windows: what
 * GUI/xephem/earthmenu.cpp, earthmenu2.cpp and earthmenu3.cpp do between the widgets and
 * data/earthview.h -- the objects (favorites) with their trails, the map, the texts under the
 * pointer, the popup, the Objects window's numbers.  54, requested by Forrest Cowcat.  No Windows
 * headers.  The weather map needs the network: planned for 60, with the Sun view's pictures.
 */
#ifndef EARTHSCENE_W_H
#define EARTHSCENE_W_H

#include <functional>
#include <string>
#include <vector>

#include "datatable.h"
#include "earthview.h"
#include "sitesfile.h"
#include "trails_w.h"
#include "viewres_w.h"

class PSOut;		/* data/psout.h */

/* one entry of an object's trail; [0] is where it is now */
struct EarthTrail {
    Now t_now;				/* Now for object at a given time */
    Obj t_obj;				/* it's Obj at that time */
    double t_sublat, t_sublng;		/* sub lat/lng of object at that time */
    int t_lbl;				/* whether this tickmark gets labeled */
    short lvis, lx, ly;			/* if land mark visible: screen x and y */
};

/* one row of the Objects window: EObj, its toggles as ints */
struct EarthObj {
    Obj *op = NULL;			/* handy pointer from favs; NULL: a row not in use */
    std::string name;
    TrState trstate;			/* initial and retaining trails options */
    std::vector<EarthTrail> trail;
    int show = 0, wantlbl = 0, wantfoot = 0, wantorb = 0, showtr = 0, track = 0, pick = 0;
    uint32_t pix = 0;			/* color to draw */
    int shownbefore = 0;		/* set after first shown */
    short ovis = 0, ox = 0, oy = 0;	/* if orbit visible: screen x and y */
};

class EarthScene
{
    public:
	XCanvas pm;			/* e_pm: the picture alone */
	EarthScene (void);
	void colors (void);	/* 66 */

	enum Wants { GRID, SITES, SUNLIGHT, LIVEDRAG, MAINMARKER, NITELITES, INERTIALF, NWANTS };
	enum Column { SHOW, LABEL, FOOT, ORBIT };	/* those with a toggle for all */

	/* the controls, first from the resources */
	int proj[5];			/* the projection toggles, by EVProj */
	int wants[NWANTS];
	int zoom, latsv, longsv;	/* ZoomScale, LatScale, LongScale (+W) */

	/* the sites list (mainmodel's); set before use */
	std::function<int (void)> nsites;
	std::function<const Site *(int)> site;

	std::vector<EarthObj> objs;	/* eobjs: the first nfavs are in use */
	int nfavs = 0;

	XCanvas main;			/* the window: the picture and the texts over it */
	void resized (void);		/* e_exp_cb after main was resized: a new picture */

	EVProj projection (void) const { return (ev.proj); }
	bool spherical (void) const { return (ev.proj == SPHG || ev.proj == SPHI); }
	bool setupwx (bool reload, bool rebuild);	/* 67: e_setupwxpm: false: there is no weather map */
	void setproj (void);		/* a projection toggle changed: which one is on now */
	void buildfavs (void);		/* e_buildfavs */
	void update (Now *np);		/* e_update: the objects as they are now; then all() */
	void all (void);		/* e_all: draw everything, set the scales */
	void setelatlng (double lt, double lg);
	void frommain (void);		/* Set from Main */
	void fromscales (void);		/* e_latlong_cb */
	void lat0 (void);		/* e_lat0_cb */
	void tb (int want);		/* e_tb_cb after wants[want] changed */
	double lat_ (void) const { return (ev.elat); }
	double lng_ (void) const { return (ev.elng); }
	const Site *refsite (void) const { return (refsiteok ? &refsite_ : NULL); }

	/* the Objects window's toggles, after they changed */
	void changed (int i, int *tb);	/* one of objs[i]'s */
	void toggleAll (Column c);	/* a column's heading */
	bool needTrail (int i) const { return (objs[(size_t)i].trail.size() <= 1); }
	int mktrail (int i, TrTS ts[], TrState *statep);	/* e_mktrail */
	struct Stats { DtCell slat = {}, slng = {}, alt = {}, range = {}, rrate = {}, sun = {}, age = {}; };
	Stats stats (int i) const;	/* e_show_esat_stats */

	/* the pointer (e_motion_eh) */
	bool over (int x, int y, double *lt, double *lg) const;	/* over the Earth */
	void track (double lt, double lg);		/* e_track_latlng: its place, on the window */
	void untrack (void) { copy_pm(); }
	void greatCircle (double lt, double lg);	/* e_plotGreatCircle */
	void map (void);				/* e_map: button 1 let go */
	void print (PSOut &out);	/* 67: what goes into the file */
	void drag (int dx, int dy);			/* button 2 */
	void grab (struct HandDrag &h, int dx, int dy);	/* button 1: the globe by hand */
	void noTrack (void);
	struct Popup {
	    std::vector<std::string> lines;		/* none: not over the Earth */
	    double lt = 0, lg = 0;			/* for Point */
	    const Site *sp = NULL;
	};
	Popup popup (int x, int y);			/* e_popup */
	void point (const Popup &p);			/* e_point_cb */

    private:
	EVView ev;
	double ira = 0, idec = 0;	/* inertial frame ra/dec, rads */
	Site refsite_;			/* current reference Site info, if siteok */
	int refsiteok = 0;
	TrState defts;
	uint32_t bg, ecolors[EV_NCOLORS];
	XPen gcs[EV_NGCS];		/* e_gc, e_olgc: they keep what the hooks set */
	XPen strgc;
	VRGif day, night;		/* deipix, neipix */
	uint32_t penpix = 0;
	EarthObj *cur = NULL;		/* the hooks' object */
	int last_lst_w = 0, last_lmt_w = 0, last_ll_w = 0, last_db_w = 0;

	void copy_pm (void);
	VRGif wx;			/* 67: the weather map: as it came, */
	XCanvas wxpm;			/* and with the night: e_wxpm */
	double wxmjd = 0;
	bool wxgray (int p) const;
	void newwx (void);
	void getcircle (int *w, int *h, int *d, int *wb, int *hb) const;
	void render (const DrawList &dl, EarthObj *eop = NULL);
	static void hook (const DLOp &op, XCanvas &cv, void *arg);
	bool images (void);
	void drawei (int ww, int wh, int d, int xb, int yb);
	void drawsites (int d, int wb, int hb);
	void drawtrail (EarthObj &o, int d, int wb, int hb);
	void name (EarthObj &o, int x, int y);
	void resettrail (EarthObj &o, Now *np, int discard);
};

#endif /* EARTHSCENE_W_H */
