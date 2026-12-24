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
/* mainmodel.h: the main window's state and behaviour, without a window (50, requested by Forrest
 * Cowcat).  GUI/xephem/mainmenu.cpp's static state (Now, tminc, nstep, mspause, newcir, autotz,
 * autodt, DeltaT, the step option, the site name) and its functions that are not widgets --
 * mm_initres, chg_fld, prompt_ok_cb, mm_gostop, mm_go, mm_stop, mm_step_now, redraw_screen,
 * mm_now, mm_twilight, print_*, mm_setll, mm_setsite, mm_sitename, mm_newcaldate, mm_startrt,
 * mm_step_cb -- in the same order, line for line.  What mainmenu.cpp did to a widget goes to a
 * MainView instead: the Windows window (mainwin.cpp), or tests/mainmodel_test.cpp, which plays the
 * same steps as the Motif program and compares every field with it.  No Windows or X headers.
 */
#ifndef MAINMODEL_H
#define MAINMODEL_H

#include <stdio.h>

#include <string>

#include "mainview.h"

/* what calmenu.cpp's calendar shows (calm_set) */
#define	CAL_ROWS	6		/* rows in the date matrix */
#define	CAL_COLS	7		/* columns in the date matrix */
#define	CAL_NYEARS	12		/* num entries in the year pulldown */
#define	CAL_NO_DATE	999		/* anything outside -31..31 */
struct CalState {
    std::string title;			/* tz_w: "UTC Calendar" */
    std::string month, year;		/* m_w, y_w */
    int years[CAL_NYEARS];		/* ymenu_w[] */
    std::string dow[CAL_COLS];		/* dnames[] */
    std::string day[CAL_ROWS*CAL_COLS];	/* d_w[] labels, NM / FM over printed */
    int date[CAL_ROWS*CAL_COLS];	/* their userData: day of this month, CAL_NO_DATE */
    int today[CAL_ROWS*CAL_COLS];	/* 1 today (reversed), 2 other month, 0 this month */
};

/* what the main window shows; mainmenu.cpp's widgets */
class MainView
{
    public:
	virtual ~MainView() {}
	virtual void show (MVFid fid, const char *s) = 0;	/* a field's button (f_showit) */
	virtual void status (const char *s) = 0;		/* status_w */
	virtual void goLabel (const char *s) = 0;		/* go_w: Update / Stop */
	virtual void newcir (int on) = 0;			/* NEW CIRCUMSTANCES: start / stop blinking */
	virtual void markers (int dst, int sunup, int moon) = 0;	/* moon: moon_pm[] index, -1 none */
	virtual void timer (long ms) = 0;			/* call MainModel::tick() in ms; < 0: cancel */
	virtual void calendar (const CalState &c) = 0;		/* calm_set, when it changed */
	virtual void progress (int percent) = 0;		/* pm_up (0), pm_set; < 0: pm_down */
	virtual void allUpdate (Now *, int) {}			/* 52: broadcast.cpp's all_update */
	/* 63: the tools (tools_w.h) */
	virtual int anyIson (void) { return (0); }		/* any_ison */
	virtual void fieldLog (const char *, const DtCell &) {}	/* field_log */
	virtual int solve (double, double *) { return (0); }	/* srch_eval */
	virtual void record (void) {}				/* plot, listing */
};

class MainModel
{
    public:
	MainModel ();
	void attach (MainView *v) { view = v; }

	Now now;			/* where when and how, right now */

	/* the window is built: settings from the resources (mm_initres) */
	void initres (void);
	/* a field's prompt was answered (prompt_ok_cb); text from OK or the Apply shortcut */
	void promptOk (MVFid fid, const char *text);
	/* a step option from the Step prompt's buttons (mm_step_cb) */
	void stepOption (const MVStepOption *sop);
	/* Update / Stop (0), -1, +1 (mm_gostop) */
	void gostop (int dir);
	/* RT button (keepnow_cb -> mm_startrt) */
	void startrt (void);
	/* 52: a view's Animation demo: steps of stepsz hours without end; again, or 0: stop (mm_movie) */
	void movieloop (double stepsz);
	/* 64: time and place from a file's lines, one each step, until its end or Stop (ext_ok_cb, ext_stop) */
	bool external (const char *fn);
	bool externalOn (void) const { return (ext_fp != NULL); }
	void externalStop (void) { mm_stop(); }
	/* the timer asked for with MainView::timer (mm_timer_cb) */
	void tick (void);
	/* calendar buttons (calmenu.cpp): code 0 a day button, 1 a month (1..12), 2 a year, with
	 * its userData; the shortcuts << < Now > >> are cuts 0..4 (today_cb)
	 */
	void calendarPick (int code, int x);
	void calendarCut (int c);
	void newcaldate (double newmjd);
	/* a preference changed (preferences.cpp: pref_*_cb redraw_screen (1)) */
	void redraw (int how_much) { redraw_screen (how_much); }

	/* what a prompt starts with (mainmenu.cpp's prompt()): the prompt text, the field's current
	 * text with PREF_PREFILL, the Apply button's label ("" none), whether the step options show */
	struct Prompt {
	    std::string label, text, apply;
	    int steps = 0;
	    int sites = 0;	/* SITE_FID: the sites list instead (sites_manage) */
	};
	Prompt prompt (MVFid fid);

	/* sites (sites.cpp's list): read once */
	int nsites (void);
	const Site *site (int i);
	int sitesSearch (const char *glob, int start = 0);
	void setsite (const Site *sp, int update);
	void setll (double l, double L, int update) { mm_setll (l, L, update); }	/* 54: a view's Set Main */

	double DeltaT;		/* user's specific deltat, unless autodt is on */
	/* datamenu.cpp's rise/set options for dm_riset: Horizon (degrees, as typed) and Limb */
	double hzndeg = 0;
	int limb = 1;
	int running (void) const { return (interval != 0); }
	std::string field (MVFid fid) const { return (shown[fid]); }
	const char *siteName (void) const { return (havesite ? msitename.c_str() : NULL); }	/* mm_getsite */
	static const char *fieldName (MVFid fid);	/* 63: what the tools call it */

    private:
	MainView *view = nullptr;
	double tminc = 0;	/* hrs to inc time each loop (see StepOptions) */
	int nstep = 0;		/* steps to go before stopping */
	int mspause = 0;	/* msecs to pause between steps */
	int startnstep = 0;	/* nstep at start of 0-pause loop */
	int newcir_ = 1;	/* new circumstances - don't inc time */
	int movie = 0;
	FILE *ext_fp = nullptr;	/* if set, file to read time/loc from */
	int autotz = 0;		/* whether to use tz_fromsys() each time step */
	int autodt = 1;		/* compute delta if on, else use DeltaT */
	int interval = 0;	/* set while waiting in a pause loop (mm_interval_id) */
	int scrnoff = 0;	/* f_off / f_on */
	const MVStepOption *stepopt;
	std::string msitename;	/* site name, "" if none */
	bool havesite = false;
	char absitename[25];	/* MAXSITENL */
	std::string shown[MAG_FID + 1];
	std::string laststatus;
	int lastnstep = 876476, lastmspause = 98764, lastmags = -100, newcirflag = 0;
	Site *sites = nullptr;
	int nsites_ = -1;

	void showit (MVFid fid, const char *s);
	void mm_show (MVFid fid, const DtCell &c);
	void f_string (MVFid fid, const char *s);
	int chg_fld (MVFid fid, const char *bp);
	void redraw_screen (int how_much);
	void mm_now (int all);
	void mm_twilight (void);
	void mm_pms (void);
	void mm_go (int dir);
	void mm_stop (void);
	int ext_readnext (void);
	void mm_step_now (int reverse);
	void mm_newcir (int y);
	void mm_setll (double l, double L, int update);
	void mm_sitename (const char *name);
	void print_magdecl (void);
	void print_tminc (void);
	void print_updating (void);
	void print_idle (void);
	void print_running (int reverse);
	void print_status (const char *s);
	void print_nstep (void);
	void print_mspause (void);
	void read_sites (void);
	void calm_set (void);
	void mm_nfmoon (CalState &c, double jd, double tzone, int m, int f, int nd);
	double cal_last_jd = -1e5, cal_last_tz = 1e10;
	int cal_last_wkstart = 1, cal_last_zp = -1, cal_wason = -1;
    public:
	int cal_dirty = 0;	/* calm_newres: colours changed, paint again */
	CalState cal;
};

extern MainModel &mainmodel (void);
/* dm_riset: with the user's horizon and limb options */
extern void w_riset (Now *np, Obj *op, RiseSet *rsp);

#endif /* MAINMODEL_H */
