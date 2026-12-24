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
/* skyscene_w.h: the Sky View of the Windows interface without its windows (56, requested by Forrest
 * Cowcat): what GUI/xephem/skyviewmenu*.cpp and skyfiltmenu.cpp do between the widgets and
 * data/skyview.h, skydraw.h, skyfilter.h -- the options, the aim, the picture, trails, markers, the
 * coordinates in the corners, zooming, what is under the pointer.  Names are the Motif program's.
 * No Windows headers.
 */
#ifndef SKYSCENE_W_H
#define SKYSCENE_W_H

#include <list>
#include <string>
#include <vector>

#include "skydraw.h"
#include "skyfilter.h"
#include "skyimage_w.h"
#include "trails_w.h"
#include "viewres_w.h"

class PSOut;		/* data/psout.h */

/* the filter window's kinds of objects, in its order: FilterTB, FilterCat */
struct SkyFilterItem {
    const char *label, *name;		/* name: the toggle's, for its resource */
    int type;				/* one of ObjType_t */
    int cls;				/* one of the f_class codes if type is FIXED */
};
struct SkyFilterCat {
    const char *title, *tip;
    std::vector<SkyFilterItem> items;
};
extern const std::vector<SkyFilterCat> &skyfilters (void);

class SkyScene
{
    public:
	SkyScene (void);
	void colors (void);	/* 66 */
	~SkyScene ();
	SkyScene (const SkyScene &) = delete;
	SkyScene &operator= (const SkyScene &) = delete;

	/* the Options window's toggles, first from the resources */
	int aa_mode, cyl_proj;		/* Alt/Az, not RA/Dec; cylindrical, not spherical */
	int justdots, flip_lr, flip_tb, want_eq, want_ec, want_ga, want_eyep, want_magscale, want_compass;
	int want_automag, want_fs, want_livedrag, want_hznmap, want_clipping, want_report;
	int want_conf, want_conb, want_conn, want_cona;
	int want_grid, want_autogrid, want_aagrid, want_gridlbl;
	std::string hgrid, vgrid;	/* the grid's steps */
	int lblflags[SVL_N];		/* lbl_lfs, ...: OBJF_NLABEL, OBJF_MLABEL by category */
	int brightest[SVL_N];		/* lbl_bfs_w, ...: how many to label */
	int user_automagoff;		/* set when user manually turns off automag */
	std::string cnsfile;		/* constellation figures: CnsFigFile */
	SVFilter F;			/* the filter as it is in effect */
	int want_keeptelvis = 0;	/* Keep visible (the telescope) */

	/* the aim and size of the view */
	double sv_altdec, sv_azra, sv_vfov, sv_hfov = 0, sv_dfov = 0;
	int sv_w = 0, sv_h = 0;

	XCanvas main;			/* sv_pm: the picture */
	XCanvas win;			/* what the window shows: main, and what comes and goes over it */
	uint32_t bg_p;			/* the drawing area's background: borders in the picture */

	void resized (int w, int h);	/* the drawing area's new size: all is drawn */
	void all (Now *np = NULL);	/* sv_all */
	void print (PSOut &out);	/* 67: what goes into the file */
	void copy_sky (void);		/* sv_copy_sky */
	void update (void);		/* sv_update */
	void newdb (int appended);	/* sv_newdb, without the update */
	std::string stamp;		/* the time all() drew */

	/* the three scales: value 5' a step */
	enum Scale { FOV_S, ALTDEC_S, AZRA_S };
	enum { FOV_STEP = 5, FOV_MAX = 180*(60/FOV_STEP), AZRA_MAX = 4320 - 1, ALTDEC_MAX = 1080 };
	int scale[3];
	std::string label (Scale s) const;	/* the label under it */
	void read_scale (Scale s);	/* sv_read_scale: from scale[] */
	void set_scale (Scale s, int cutzoom);	/* sv_set_scale: to scale[] */
	void set_fov (double vfov);	/* sv_set_fov */

	bool up = false;		/* sv_ison: the window shows; loadfs() does nothing else */
	struct { int x = 0, y = 0; bool in = false, buttons = false; } ptr;	/* where the mouse is */

	/* ---- the options' callbacks (they draw) ---- */
	void grab (struct HandDrag &h, int dx, int dy);	/* button 1: the sky by hand */
	void set_aa (int aa);		/* sv_aa_cb */
	void set_cyl (int cyl);		/* sv_cyl_cb */
	void option (int *p);		/* sv_option_cb: *p is changed already */
	void grid (int *p);		/* sv_grid_cb: *p is changed already */
	void gridtext (void);		/* sv_gridtf_cb: hgrid, vgrid are changed */
	bool loadcns (const std::string &fn);	/* sv_loadcnsfigs_cb */
	const char *gridlabel (int h) const;	/* gridStepLabel */

	/* the filter */
	void setmaglimits (int st, int ss, int ds, int s);
	bool filterOn (const SkyFilterItem &i) const;
	void filterSet (const SkyFilterItem &i, bool on);
	void automag (double fov);	/* svf_automag */
	void amagoff (void) { want_automag = 0; }	/* sv_amagoff */
	void dimmer (int n);		/* svtb_brighter_cb (1), svtb_dimmer_cb (-1) */

	/* the toolbar's buttons that turn groups on and off */
	void tb_constel (int set);
	void tb_names (int set);
	void tb_planes (int set);
	void tb_grid (void);

	/* moving about */
	void shortcut (int what, double factor);	/* sv_shortcuts */
	void wheel (int in);
	void drag (int fromx, int fromy, int tox, int toy);	/* button 2 */
	bool dragScale (Scale s, bool done);	/* sv_scale_cb: scale[s] is new; whether it drew */
	void set_altdec (int deg);	/* sv_altdecsc_cb */
	void fov90 (void);		/* sv_fovsc_cb 0 */
	void point (double altdec, double azra);	/* there, and draw */

	/* where things are */
	SVView view (void) const;	/* sv_view */
	int loc (double altdec, double azra, int *xp, int *yp) const;
	int unloc (int x, int y, double *altdecp, double *azrap) const;
	int objdiam (Obj *op) const;
	SkyImage img;			/* the FITS image */
	const bool &imon = img.ok;	/* it is on: si_ison() */
	const SVImage &im = img.im;
	void si_off (void);

	/* ---- the image on the map (62, skyimage_w.cpp) ---- */
	void im_new (FImage *fip, const std::string &name, int autocon);	/* sf_newFITS: fip's memory is taken */
	bool im_read (const std::string &fn);	/* sf_readFile */
	bool im_write (const std::string &fn);	/* save_file */
	void im_newFITS (void);		/* sv_newFITS */
	void im_show (void);		/* sv_dspFITS */
	void im_pixmap (bool zoomed);	/* si_newPixmap, for this map */
	void im_setFOV (void);		/* setImFOVScales */
	void im_dot (double ix, double iy, int rad, int color);	/* sv_drawimdot */
	void im_snap (int wx, int wy, int *sxp, int *syp);	/* si_findSnap */
	void im_glass (bool first, int sx, int sy, bool stats);	/* si_doGlass */
	void im_slice (int state, int wx, int wy);	/* si_doSlice: -1 new, 0 erase, 1 draw */
	void im_drawSlice (void);	/* its plot: drawSlice */
	void im_photom (double ix, double iy);	/* imPhotom */
	void im_setRef (double ix, double iy, double mag);	/* si_setPhotomRef */
	void im_roi (void);		/* si_doROI */
	void im_wcsMatch (void);	/* wcsMatch */
	void im_markstars (void);	/* si_markstars_cb */
	bool im_register (bool other);	/* ir_ref_cb, ir_reg_cb */
	void im_regstar (int wx, int wy);	/* ir_setstar */

	/* zoom: wzm is the box drawn with the mouse */
	ZM_Undo wzm;
	bool zoomok = false;		/* svtb_zoomok: there is a box to zoom into */
	bool unzoomok (void) const { return (!zm_undo.empty() && zm_cundo > 0); }
	std::vector<ZM_Undo> zm_undo;
	size_t zm_cundo = 0;		/* current depth on zm_undo */
	bool zoomin (void);		/* svtb_zoomin_cb: false: the box's center is outside */
	void unzoom (void);		/* svtb_unzoom_cb */
	void zm_cutundo (void) { zm_undo.resize (zm_cundo); }
	void zm_noundo (void);
	void zm_flip (int lr);
	void zm_draw (void);		/* on win; twice erases */

	/* trails and marks */
	struct TrailObj {
	    int on;			/* turn trail on/off (discarded if off during update) */
	    TrState trs;		/* general details of the trail setup */
	    Obj *op;			/* pointer to actual db object being trailed */
	    std::vector<TSky> sky;
	};
	std::list<TrailObj> trailobj;	/* newest first */
	TrState trstate;		/* the next trail's setup */
	Obj *track_op = NULL;		/* object to track, when not NULL */
	int anytrails = 0;
	int neyepr = 0;			/* eyepieces drawn, and the largest one's size (largeyepr) */
	double eyepw = 0, eyeph = 0;
	TrailObj *tobj_find (Obj *op);
	bool mktrail (Obj *trop, const TrTS *ts, const TrState *statep);	/* sv_mktrail; false: it is gone */
	/* sv_mark: 0 did all that was asked, else -1 (and said why if xemsg) */
	int mark (Obj *op, int in_center, int out_center, int mark, int xemsg, int use_window, double newfov);

	/* the field stars */
	bool loadfs (int force);	/* sv_loadfs: whether it drew */
	const std::vector<ObjF> &fieldstars (void) const { return (fldstars); }

	/* the coordinates in the corners: on win */
	void report (int new_, int sep, int winx, int winy, double altdec, double azra);
	void erase_report (void);
	void draw_hznProfile (void);	/* on win, exclusive-or: while it is drawn with the mouse */

	/* sv_pick: what is within 10 pixels; both NULL: nothing */
	struct Pick {
	    Obj *op = NULL;		/* a database object */
	    TSky *tsp = NULL;		/* or a trail's point */
	};
	Pick pick (int wx, int wy);

	/* an object's symbol at [x,y] on any canvas, in one pen (the filter window's) */
	void symbol (XCanvas &cv, const XPen &pen, Obj *op, int x, int y, int diam);

    private:
	std::vector<XPen> pens;		/* SVG_*, then dimgc, sv_tmgc, then the objects' colours */
	XPen zm_xorgc;
	SVObjCache cache;
	std::string pf, cf, gf, rf, tf;	/* fonts: labels, constellations, greek, grid, tracking */
	uint32_t annot_p, sky_p, hzn_p, cnsfig_p, cnsbnd_p, cnsnam_p, grid_p, eq_p, mw_p, eyep_p;
	int last_dashed = -1243;	/* sv_set_dashed_cnsgc's */
	std::vector<SVAutoMag> amtab;
	std::vector<ObjF> fldstars;
	TrailObj *trtop = NULL;		/* the one hook() draws */
	int sv_tmx = 0, sv_tmy = 0;
	bool gl_on = false;		/* the magnifying glass is on win, at gl_x,y +- gl_h */
	int gl_x = 0, gl_y = 0, gl_h = 0;
	int sl_x0 = 0, sl_y0 = 0, sl_x1 = 0, sl_y1 = 0;	/* the slice */
	bool sv_tmon = false;		/* the transient marker is on win now */
	bool aatrailwarn = false;
	int trk_w = 0, trk_h = 0, maxrw = 0;	/* the coordinates' boxes */
	double start_altdec = 0, start_azra = 0, start_gl = 0, start_gL = 0, start_pa = 0;
	/* svtb_*_cb: what was on when the group was turned off; -1: never yet */
	int cns_atoff[4] = {-1, 0, 0, 0}, lbl_atoff[SVL_N] = {-1, 0, 0, 0}, pl_atoff[3] = {-1, 0, 0};
	double last_az_polar = 0, last_ra_polar = 0;
	/* loadfs: last call, last shown */
	double lcfov = 0, lcazra = 0, lcaltdec = 0, lsmjd = 0, lsfov = 0, lsra = 0, lsdec = 0;
	int lsmag = 0;

	void drawinit (SVDraw &D, DrawList &dl);
	void render (const DrawList &dl, XCanvas &cv);
	static void hook (const DLOp &op, XCanvas &cv, void *arg);
	static void extents (void *arg, int font, int query, const char *str, int l, SVExtents &e);
	int objgc (Obj *op, int d);	/* objGC, as a pen number */
	void magscale (void);
	void tobj_display_all (void);
	void tobj_newdb (void);
	void tobj_rmobj (Obj *op);
	void allobjs (void);
	void drawtm (int x, int y);
	bool zm_addundo (void);
	void zm_installundo (void);
};

#endif /* SKYSCENE_W_H */
