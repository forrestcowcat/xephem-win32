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
/* mainmodel.cpp: see mainmodel.h.  50, requested by Forrest Cowcat.  Each function is the one of
 * GUI/xephem/mainmenu.cpp with the same name (the comments are its own); a widget call became a
 * MainView call, xe_msg host_msg, getXRes / setXRes xehost().getRes / setRes.  The other windows
 * mainmenu.cpp tells (all_update, plot, listing, srch_eval, the progress meter) are told through
 * MainView.
 */

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "astro.h"
#include "preferences.h"
#include "xedata.h"
#include "host.h"
#include "mainmodel.h"

#define	NO_PAUSE_DELAY	25	/* min ms delay to use, regardless of mspause */
#define	MANYSTEPS	1000000	/* "many" steps */
#define	MAXPNSTEP	1000	/* max steps for auto showing progress meter */
#define	NOWPAUSE	10000	/* default Pause when staying in sync, ms */
#define	RTC_SS_OPTION	(&mv_step_options[0])

static char snres[] = "Sitename";		/* name of X resource */
static char nosite[] = "<No site defined>";	/* display/save if !msitename */
#define	MAXSITENL	25	/* max site name after abbreviation */

MainModel &
mainmodel ()
{
	static MainModel m;
	return (m);
}

/* the user's DeltaT, as mainmenu.cpp's mm_mjed (GUI/win32/prefs_w.cpp) */
double
mmw_mjed (Now *np)
{
	return (np->n_mjd + mainmodel().DeltaT/86400.0);	/* do NOT just use mjd macro! */
}

MainModel::MainModel ()
{
	memset (&now, 0, sizeof(now));
	DeltaT = 0;
	stepopt = RTC_SS_OPTION;
	absitename[0] = '\0';
}

/* datamenu.cpp dm_riset: the user's horizon and limb options */
void
w_riset (Now *np, Obj *op, RiseSet *rsp)
{
	double dis;	/* rads apparent horizon is above true */

	/* user's displacement correction */
	dis = -degrad (mainmodel().hzndeg);

	/* add semi-diameter if want wrt limb */
	if (mainmodel().limb)
	    dis += degrad(op->s_size/3600./2.0);

	riset_cir (np, op, dis, rsp);
}

/* formats.cpp f_showit: nothing while the screen is off (f_off) */
void
MainModel::showit (MVFid fid, const char *s)
{
	if (!scrnoff) {
	    if (shown[fid] != s) {
		shown[fid] = s;
		view->show (fid, s);
	    }
	}
}

/* mainmenu.cpp's mm_field_map[].name */
const char *
MainModel::fieldName (MVFid fid)
{
	static const char *const names[MAG_FID + 1] = {
	    "JD", "UTCDate", "UTCTime", "LST", "TZName", "TZone", "LDate", "LTime", "DeltaT", "TwiDip",
	    "DawnT", "DuskT", "NightLen", "LSTMN", NULL, "StepSz", "NSteps", "Pause", "SiteNm", "Lat",
	    "Long", "Elev", "TempC", "Pres", "Equinox", "MagDec"};

	return (names[fid]);
}

/* show and log a cell of data/mainview.cpp as the original f_xxx did */
void
MainModel::mm_show (MVFid fid, const DtCell &c)
{
	view->fieldLog (fieldName (fid), c);
	showit (fid, c.s);
}

void
MainModel::f_string (MVFid fid, const char *s)
{
	DtCell c;

	dc_string (c, s);
	mm_show (fid, c);
}

/* set things to their initial resource settings */
void
MainModel::initres ()
{
	/* list of FIDs we get from resources, in order */
	typedef struct {
	    MVFid fid;
	    const char *res;
	} InitMap;
	static const InitMap imap[] = {
	    {EPOCH_FID,	"Equinox"},
	    {LAT_FID,	"Lat"},
	    {LONG_FID,	"Long"},
	    {ELEV_FID,	"Elevation"},
	    {NSTEP_FID,	"NSteps"},
	    {PAUSE_FID,	"Pause"},
	    {PRES_FID,	"Pressure"},
	    {DIP_FID,	"TwilightDip"},
	    {DT_FID,	"DeltaT"},
	    {STPSZ_FID,	"StepSize"},
	    {TEMP_FID,	"Temp"},
	    {TZONE_FID,	"TZone"},
	    {TZN_FID,	"TZName"},
	    {SITE_FID,	snres},		/* overrides others if valid */
	};
	std::string sn;
	int i;

	/* init to now first */
	time_fromsys (&now);

	/* then scan other fields so they can override.
	 * N.B. save Sitename early because Lat/Long will set it to null.
	 */
	const char *snp = xehost().getRes (snres, NULL);
	bool havesn = snp != NULL;
	if (snp)
	    sn = snp;
	for (i = 0; i < (int)(sizeof(imap)/sizeof(imap[0])); i++) {
	    std::string v;
	    const char *cp = NULL;
	    if (imap[i].fid == SITE_FID) {
		if (havesn)
		    cp = sn.c_str();
	    } else if ((cp = xehost().getRes (imap[i].res, NULL)) != NULL) {
		v = cp;
		cp = v.c_str();
	    }
	    if (cp)
		chg_fld (imap[i].fid, cp);
	}

	redraw_screen (1);

	/* button info */
	print_idle();
}

/* react to the field fid according to the string input at bp.
 * return 1 if we change a field that invalidates any of the times or
 * to update all related fields.
 */
int
MainModel::chg_fld (MVFid fid, const char *bp)
{
	MVInput in;
	int new_;

	if (fid == SITE_FID) {
	    new_ = sitesSearch (bp);
	    if (new_ >= 0) {
		setsite (&sites[new_], 0);
		new_ = 1;
	    } else {
		/* just change name */
		mm_sitename (bp);
		new_ = 0;
	    }
	    return (new_);
	}

	in.datefmt = pref_get(PREF_DATE_FORMAT);
	in.english = pref_get(PREF_UNITS) == PREF_ENGLISH;
	in.DeltaT = DeltaT;
	in.autodt = autodt;
	in.autotz = autotz;
	in.nstep = nstep;
	in.mspause = mspause;
	in.tminc = tminc;
	in.stepopt = stepopt;
	new_ = mv_chg_fld (fid, bp, &now, in);
	if (new_ < 0)
	    return (0);
	DeltaT = in.DeltaT;
	autodt = in.autodt;
	autotz = in.autotz;
	nstep = in.nstep;
	mspause = in.mspause;
	tminc = in.tminc;
	stepopt = in.stepopt;

	if (in.setll)
	    mm_setll (now.n_lat, now.n_lng, 0);
	if (in.twilight)
	    mm_twilight ();
	if (in.pnstep)
	    print_nstep ();
	if (in.pmspause)
	    print_mspause ();
	if (in.ptminc)
	    print_tminc();

	return (new_);
}

/* user selected OK or APPLY to a prompt for field fid: use the new value */
void
MainModel::promptOk (MVFid fid, const char *text)
{
	if (chg_fld (fid, text)) {
	    if (autotz)
		(void) tz_fromsys (&now);
	    if (autodt)
		DeltaT = deltat(now.n_mjd);
	    mm_now (1);
	    mm_newcir(1);
	    newcir_ = 1;
	}
}

/* what prompt() sets up for field fid */
MainModel::Prompt
MainModel::prompt (MVFid fid)
{
	Prompt p;

	if (fid == SITE_FID) {
	    p.sites = 1;
	    return (p);
	}

	/* mm_field_map[]'s prompts, and mm_set_alt_prompts() */
	switch (fid) {
	case JD_FID: p.label = "Julian Date: "; break;
	case UD_FID: {
	    static const char *a[] = {"UTC date (m/d/y or year.d): ", "UTC date (y/m/d or year.d): ",
							"UTC date (d/m/y or year.d): "};
	    p.label = a[pref_get(PREF_DATE_FORMAT)]; break; }
	case UT_FID: p.label = "UTC time (h:m:s): "; break;
	case LST_FID: p.label = "Local sidereal time (h:m:s): "; break;
	case TZN_FID: p.label = "Fixed Timezone abbreviation:"; break;
	case TZONE_FID: p.label = "Fixed offset behind UTC (h:m:s):"; break;
	case LD_FID: {
	    static const char *a[] = {"Local date (m/d/y or year.d): ", "Local date (y/m/d or year.d): ",
							"Local date (d/m/y or year.d): "};
	    p.label = a[pref_get(PREF_DATE_FORMAT)]; break; }
	case LT_FID: p.label = "Local time (h:m:s): "; break;
	case DT_FID:
	    p.label = autodt ? "Enter fixed value for TT - UT1, in seconds\n(Automatic model will be turned off): "
			     : "Enter fixed value for TT - UT1, in seconds,\nor press Auto to use model: ";
	    break;
	case DIP_FID: p.label = "Sun's twilight dip, degrees below"; break;
	case STPSZ_FID: p.label = "Select one of the above shortcuts\nor enter any time step as follows:\n"
		"    h m s, or\n    <x>d for x days, or\n    <x>s for x sidereal days, or\n"
		"    <x>y for x tropical years"; break;
	case NSTEP_FID: p.label = "Number of steps to run: "; break;
	case PAUSE_FID: p.label = "Seconds to pause between steps: "; break;
	case LAT_FID: p.label = "Geographic Latitude (+ north) (d:m:s): "; break;
	case LONG_FID: p.label = "Longitude (+ west) (d:m:s): "; break;
	case ELEV_FID: p.label = pref_get(PREF_UNITS) == PREF_ENGLISH ? "Elevation above sea level (ft): "
							: "Elevation above sea level (m): "; break;
	case TEMP_FID: p.label = pref_get(PREF_UNITS) == PREF_ENGLISH ? "Temperature (degrees F): "
							: "Temperature (degrees C): "; break;
	case PRES_FID: p.label = pref_get(PREF_UNITS) == PREF_ENGLISH ? "Atmospheric pressure (inches of Mercury):"
							: "Atmospheric pressure (hPa):"; break;
	case EPOCH_FID: p.label = "Precession Epoch (decimal year): "; break;
	default:
	    return (p);	/* no prompt: Dawn, Dusk, Length, LST@0, Mag decl */
	}

	/* preload the text string -- skip any leading blanks */
	if (pref_get (PREF_PRE_FILL) == PREF_PREFILL) {
	    const char *txt = shown[fid].c_str();
	    while (*txt == ' ')
		txt++;
	    p.text = txt;
	}

	/* set up for the special shortcuts */
	switch (fid) {
	case LT_FID:
	case UT_FID:
	    p.apply = "00:00:00";
	    break;
	case DT_FID:
	    if (autodt) {
		if (pref_get (PREF_PRE_FILL) == PREF_PREFILL) {
		    /* strip "Auto" from prompt */
		    const char *txt = shown[fid].c_str();
		    while (*txt && !isdigit((unsigned char)*txt))
			txt++;
		    p.text = txt;
		}
	    } else
		p.apply = "Auto";
	    break;
	case STPSZ_FID:
	    p.steps = 1;
	    break;
	case EPOCH_FID:
	    p.apply = now.n_epoch == EOD ? "2000" : "Of Date";
	    break;
	case NSTEP_FID:
	    p.apply = nstep >= 25 ? "1" : "1000000";
	    break;
	case PAUSE_FID:
	    p.apply = mspause == 0 ? "30" : "0";
	    break;
	case PRES_FID:
	    if (now.n_pressure > 0)
		p.apply = "0\n(No refraction)";
	    break;
	default:
	    break;
	}
	return (p);
}

/* called when any of the canned step size buttons is activated. */
void
MainModel::stepOption (const MVStepOption *sop)
{
	stepopt = sop;
	if (sop->stepcode == FIXED_SS)
	    tminc = sop->inc;
	else
	    tminc = 0.0;	/* just to reset things for the next time */
	set_t0 (&now);
	print_tminc ();
}

/* keep XEphem time in sync with computer */
void
MainModel::startrt ()
{
	/* RT Clock stepping */
	set_t0 (&now);
	stepopt = RTC_SS_OPTION;

	/* many steps */
	nstep = MANYSTEPS;

	/* use same pause unless 0 */
	if (mspause == 0)
	    mspause = NOWPAUSE;

	/* set to computer time */
	time_fromsys (&now);
	newcaldate (now.n_mjd);

	print_running(0);
	mm_go(0);

	/* record we are running RT */
	xehost().setRes ("AutoRT", "1");
}

/* called by the calendar subsystem to set a new UT date. */
void
MainModel::newcaldate (double newmjd)
{
	now.n_mjd = newmjd;
	set_t0 (&now);
	if (autotz)
	    (void) tz_fromsys (&now);
	if (autodt)
	    DeltaT = deltat(now.n_mjd);
	mm_now (1);
	mm_newcir(1);
	newcir_ = 1;
}

/* calmenu.cpp date_changed_cb: one of the calendar pushbuttons is activated.
 * code is DAY, MONTH or YEAR; x is the new value, ie, a month, day or year.
 * N.B. we honor PREF_ZONE
 */
void
MainModel::calendarPick (int code, int x)
{
	Now *np = &now;
	double jd;
	double newmjd = 0;
	int localtz;
	int m, y;
	double d;

	if (x == CAL_NO_DATE)
	    return;

	localtz = pref_get (PREF_ZONE) == PREF_LOCALTZ;
	jd = localtz ? mjd - tz/24.0 : mjd;

	mjd_cal (jd, &m, &d, &y);

	switch (code) {
	case 1:		/* MONTH */
	    cal_mjd (x, d, y, &newmjd);
	    break;
	case 0:		/* DAY */
	    d = x + mjd_hr(jd)/24.0;	/* preserve any partial day */
	    cal_mjd (m, d, y, &newmjd);
	    break;
	case 2:		/* YEAR */
	    cal_mjd (m, d, x, &newmjd);
	    break;
	}

	if (localtz)
	    newmjd += tz/24.0;

	/* this function always wants UTC */
	newcaldate (newmjd);
}

/* calmenu.cpp today_cb: Now or its helpers are pressed; c is BACKBACK, BACK, TONOW, FORW, FORWFORW */
void
MainModel::calendarCut (int c)
{
	Now *np = &now;
	Now n;
	double newmjd;

	switch (c) {
	case 0: newmjd = mjd - 7; break;
	case 1: newmjd = mjd - 1; break;
	case 2:
	    time_fromsys (&n);
	    newmjd = n.n_mjd;
	    break;
	case 3: newmjd = mjd + 1; break;
	case 4: newmjd = mjd + 7; break;
	default: newmjd = mjd; break;
	}

	/* this always wants UTC */
	newcaldate (newmjd);
}

/* calmenu.cpp calm_set: set the calendar to the time of now.
 * use local time if PREF_ZONE is PREF_LOCALTZ
 * only really do it if f_ison() changed or f_ison() now and day changed.
 */
void
MainModel::calm_set ()
{
	static const char mnames[][10] = {
	   "January  ", "February ", "March    ", "April    ", "May      ", "June     ",
	   "July     ", "August   ", "September", "October  ", "November ", "December "
	};
	static const char dnames[CAL_COLS][3] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
	Now *np = &now;
	int f;		/* day of week of first day of month Sun=0 */
	int nd;		/* number of days in this month */
	double jd;	/* current mjd; corrected for TZ if PREF_LOCALTZ */
	double jd0;	/* mjd of first day of the month */
	int localtz;
	char buf[64];
	int zonepref;
	int m, y;
	double d;
	int ison, new_;
	int i;

	/* preliminaries for time zone */
	zonepref = pref_get(PREF_ZONE);
	localtz = (zonepref == PREF_LOCALTZ);
	jd = localtz ? mjd - tz/24.0 : mjd;

	/* set name of current timezone preference in title */
	fs_tz (buf, zonepref, np);
	(void) strcat (buf, " Calendar");
	if (!scrnoff)
	    cal.title = buf;

	/* proceed if f_ison() changed or on and things have changed */
	ison = !scrnoff;
	new_ = ison != cal_wason || tz != cal_last_tz || cal_last_zp != zonepref
			    || (ison && mjd_day(cal_last_jd) != mjd_day(jd))
			    || pref_get (PREF_WEEKSTART) != cal_last_wkstart
			    || cal_dirty;
	cal_dirty = 0;
	cal_wason = ison;
	cal_last_tz = tz;
	cal_last_zp = zonepref;
	cal_last_wkstart = pref_get (PREF_WEEKSTART);
	if (!new_) {
	    if (ison)
		view->calendar (cal);	/* the title may be new */
	    return;
	}

	/* remember the new jd we are working on */
	cal_last_jd = jd;

	/* get today's month, day, year */
	mjd_cal (jd, &m, &d, &y);

	/* label the month */
	if (ison)
	    cal.month = mnames[m-1];

	/* label the year and set the menu entries around it */
	(void) sprintf (buf, "%d", y);
	if (ison)
	    cal.year = buf;
	for (i = 0; i < CAL_NYEARS; i++)
	    cal.years[i] = (y - CAL_NYEARS/3) + i; /* current year about 1/3 down list */

	/* find day of week of first day of month */
	cal_mjd (m, 1.0, y, &jd0);
	if (mjd_dow (jd0, &f) < 0) {
	    /* can't figure it out - too hard before Gregorian */
	    for (i = 0; i < CAL_ROWS*CAL_COLS; i++) {
		cal.date[i] = CAL_NO_DATE;
		if (ison)
		    cal.day[i] = "  ";
	    }
	    view->calendar (cal);
	    return;
	}

	/* slip f one if start weeks on sat or mon, and
	 * print names of days slipped too
	 */
	switch (pref_get(PREF_WEEKSTART)) {
	case PREF_SAT:
	    f = (f+1)%7;
	    for (i = 0; i < CAL_COLS; i++)
		cal.dow[i] = dnames[(i+6)%7];
	    break;
	case PREF_SUN:
	    /* f is ok */
	    for (i = 0; i < CAL_COLS; i++)
		cal.dow[i] = dnames[i];
	    break;
	case PREF_MON:
	    f = (f+6)%7;	/* really (f-1)%7 */
	    for (i = 0; i < CAL_COLS; i++)
		cal.dow[i] = dnames[(i+1)%7];
	    break;
	}

	/* find number of days in this month */
	mjd_dpm (jd0, &nd);

	/* print the calendar.
	 * set userData to the day of the month.
	 */
	for (i = 0; i < CAL_ROWS*CAL_COLS; i++) {
	    int date = i-f+1;
	    if (i < f || i > f + nd - 1) {
		/* prev or next month */
		double tmpjd, tmpd;
		int tmpm, tmpy;
		cal_mjd (m, (double)(date), y, &tmpjd);
		mjd_cal (tmpjd, &tmpm, &tmpd, &tmpy);
		(void) sprintf (buf, "%2d", (int)floor(tmpd+0.5));
		cal.today[i] = 2;
	    } else {
		(void) sprintf (buf, "%2d", date);
		cal.today[i] = date == (int)d;	/* reverse colors on today */
	    }

	    if (ison)
		cal.day[i] = buf;
	    cal.date[i] = date;
	}

	/* over print the new and full moons for days near this month.
	 * TODO: don't really know which dates to use here (see moonnf())
	 *   so try several to be fairly safe. have to go back to 4/29/1988
	 *   to find the full moon on 5/1 for example.
	 */
	if (ison) {
	    mm_nfmoon (cal, jd0-15, tz, m, f, nd);
	    mm_nfmoon (cal, jd0-3, tz, m, f, nd);
	    mm_nfmoon (cal, jd0+15, tz, m, f, nd);
	    mm_nfmoon (cal, jd0+30, tz, m, f, nd);
	}

	view->calendar (cal);
}

/* print the new and full moons for the months surrounding jd, where
 * m is the month-of-year for the current month and f is index into d_w[]
 * of the first day of this month and nd is number of days of month `m'.
 */
void
MainModel::mm_nfmoon (CalState &c, double jd, double tzone, int m, int f, int nd)
{
	static const char nms[] = "NM", fms[] = "FM";
	double jdn, jdf;	/* mjd of new and full moons near jd */
	int mm, ym;
	double dm;
	int ndays;
	int di;

	moonnf (jd, &jdn, &jdf);
	if (pref_get(PREF_ZONE) == PREF_LOCALTZ) {
	    jdn -= tzone/24.0;
	    jdf -= tzone/24.0;
	}

	mjd_cal (jdn, &mm, &dm, &ym);
	if ((mm == m - 1) || (mm == 12 && m == 1)) {
	    mjd_dpm (jdn, &ndays);
	    dm -= ndays;
	} else if ((mm ==  m + 1) || (mm == 1 && m == 12)) {
	    dm += nd;
	} else if (mm != m)
	    dm = -f;
	di = (int)floor(dm + f - 1);
	if (di >= 0 && di < CAL_ROWS*CAL_COLS)
	    c.day[di] = nms;

	mjd_cal (jdf, &mm, &dm, &ym);
	if ((mm == m - 1) || (mm == 12 && m == 1)) {
	    mjd_dpm (jdf, &ndays);
	    dm -= ndays;
	} else if ((mm ==  m + 1) || (mm == 1 && m == 12)) {
	    dm += nd;
	} else if (mm != m)
	    dm = -f;
	di = (int)floor(dm + f - 1);
	if (di >= 0 && di < CAL_ROWS*CAL_COLS)
	    c.day[di] = fms;
}

/* mm_movie */
void
MainModel::movieloop (double stepsz)
{
	/* stop any current movie */
	if (movie) {
	    if (interval) {
		view->timer (-1);
		interval = 0;
	    }
	    nstep = 1;
	    redraw_screen (1);
	    print_idle();
	    movie = 0;
	    return;
	}

	/* that's it if zero step size */
	if (stepsz == 0.0)
	    return;

	/* note movie is about to be running */
	movie = 1;

	/* init nstep and mspause to reasonable for long fast looping */
	startnstep = nstep = MANYSTEPS;
	print_nstep();
	mspause = 0;
	print_mspause();

	/* set the time increment to stepsz */
	stepopt = NULL;		/* no special increment */
	tminc = stepsz;
	print_tminc();
	print_running(0);

	/* start fresh looping */
	mm_go(0);
}

/* read the next entry from ext_fp: if there is one set now and return 0, else -1 and it is closed */
int
MainModel::ext_readnext ()
{
	if (!ext_fp)
	    return (-1);
	if (mv_ext_scan (ext_fp, &now) == 0) {
	    mm_setll (now.n_lat, now.n_lng, 0);
	    set_t0 (&now);
	    return (0);
	}
	fclose (ext_fp);
	ext_fp = NULL;
	return (-1);
}

/* ext_ok_cb */
bool
MainModel::external (const char *fn)
{
	ext_fp = fopenh (fn, "r");
	if (!ext_fp) {
	    host_msg (1, "%s: %s", fn, syserrstr());
	    return (false);
	}

	/* read one entry just to test */
	if (ext_readnext() < 0) {
	    host_msg (1, "%s: contains no valid entries", fn);
	    return (false);
	}

	/* rewind to start from beginning */
	rewind (ext_fp);

	/* go */
	print_status ("External control ... press Stop to stop.");
	view->goLabel ("Stop");
	startnstep = nstep = MANYSTEPS;		/* BUGFIXES 48 */
	mm_go(0);
	return (true);
}

/* the timer: mm_timer_cb */
void
MainModel::tick ()
{
	interval = 0;
	mm_go(0);
}

/* stop running */
void
MainModel::mm_stop()
{
	/* close external file if in use */
	if (ext_fp) {
	    fclose (ext_fp);
	    ext_fp = NULL;
	}

	/* turn off timer */
	if (interval) {
	    view->timer (-1);
	    interval = 0;
	}

	/* close progress meter, if up */
	view->progress (-1);

	/* do final screen update if last was partial */
	if (nstep > 1 && mspause == 0)
	    redraw_screen (1);

	/* figure stopping probably means abandon the loop */
	nstep = 1;
	print_nstep ();
	print_idle();

	/* can't be a movie running now either */
	movie = 0;
}

/* common routine to go or stop time.
 * dir is number of steps to go +step (+) or -step (-), or 0 to just GO.
 */
void
MainModel::gostop(int dir)
{
	if (interval) {
	    mm_stop();
	    /* record we have stopped (running RT for sure) */
	    xehost().setRes ("AutoRT", "0");
	} else {
	    if (!dir && nstep > 1) {
		print_running(0);
		startnstep = nstep;
		if (mspause < NO_PAUSE_DELAY && nstep <= MAXPNSTEP)
		    view->progress (0);
	    }
	    if (!newcir_ && view->anyIson())
		mm_now (1);	/* update time fields in case of listing/etc */
	    mm_go(dir);
	}
}

/* increment, update all fields, and go again if more steps.
 * dir is number of steps to go +step (+) or -step (-), or 0 to just GO.
 */
void
MainModel::mm_go(int dir)
{
	int srchdone;
	int drawall;

	/* next Now unless user just made some relevant changes */
	if (ext_fp) {
	    if (ext_readnext() < 0)
		nstep = 0;
	} else if (!newcir_)
	    mm_step_now(dir < 0);

	/* update nsteps remaining.
	 * N.B. don't want "back" to increment when at 1
	 */
	if (nstep == 1)
	    nstep = 0;
	else
	    nstep -= dir ? dir : 1;

	/* recalculate everything and update some fields */
	drawall = newcir_ || nstep <= 1 || mspause > 0 || dir;
	redraw_screen(drawall);

	/* let searching functions change tminc and check for done */
	srchdone = view->solve (now.n_mjd, &tminc) < 0;
	print_tminc(); /* to show possibly new search increment */

	/* update plot and listing files, now that all fields are up
	 * to date and search function has been evaluated.
	 */
	view->record();

	/* stop loop if a search is done, steps are done or single-stepping */
	if (srchdone || nstep < 1 || dir) {
	    if (!dir || nstep < 1)
		nstep = 1;
	    print_nstep ();
	    print_idle();

	    /* update all fields if last didn't already */
	    if (!drawall)
		redraw_screen (1);

	    /* close progress meter, if up */
	    view->progress (-1);
	} else {
	    long ms;

	    if (mspause < NO_PAUSE_DELAY) {
		/* 0 hogs too much */
		ms = NO_PAUSE_DELAY;
	    } else if (mspause >= 1000 && !ext_fp && stepopt && stepopt->stepcode == RTC_SS) {
		/* advance to next multiple of mspause if internal & realtime */
		long spause = mspause/1000;
		ms = 1000L * (spause - (long)(time(NULL)%spause));
	    } else {
		/* keep literal */
		ms = mspause;
	    }

	    interval = 1;
	    view->timer (ms);

	    /* progress meter, if still running fast */
	    if (mspause < NO_PAUSE_DELAY && nstep > 1)
		view->progress (100*(startnstep-nstep)/startnstep);
	}
}

/* set the time according to the desired step increment */
void
MainModel::mm_step_now(int reverse)
{
	StepCode stepcode= stepopt ? stepopt->stepcode : FIXED_SS;
	char msg[128];

	xehost().busy(1);

	if (mv_step (&now, stepcode, reverse, tminc, w_riset, msg) < 0) {
	    host_msg (1, "%s", msg);
	    nstep = 0;
	}

	if (autotz)
	    (void) tz_fromsys (&now);
	if (autodt)
	    DeltaT = deltat(now.n_mjd);

	xehost().busy(0);
}

/* draw all the stuff on the managed menus.
 * if how_much then redraw all fields, else just redo the graphics.
 */
void
MainModel::redraw_screen (int how_much)
{
	xehost().busy(1);

	/* invalidate any cached values in the database */
	db_invalidate();

	/* print the single-step message if this is the last loop */
	if (nstep < 1)
	    print_updating();

	print_nstep();
	print_tminc();
	print_mspause();

	/* if just updating changed fields while plotting or listing
	 * unattended then suppress most screen updates.
	 */
	if (!how_much)
	    scrnoff = 1;

	/* print all the time-related fields */
	mm_now (how_much);

	mm_twilight ();

	/* print stuff on other menus */
	view->allUpdate (&now, how_much);

	/* everything is up to date now */
	newcir_ = 0;
	mm_newcir(0);

	scrnoff = 0;

	xehost().busy(0);
}

/* draw the various marker pixmaps */
void
MainModel::mm_pms()
{
	Obj *op;
	int moon, sunup;

	op = db_basic(MOON);
	db_update (op);
	moon = op->s_alt>0 ? ((int)((op->s_elong+202)/45))%8 : -1;

	op = db_basic(SUN);
	db_update (op);
	sunup = op->s_alt>0;

	view->markers (autotz, sunup, moon);
}

/* print all the time/date/where related stuff: the Now structure. */
void
MainModel::mm_now (int all)
{
	MVNow f;

	mv_now (&now, all, autodt, DeltaT, f);

	mm_pms();
	mm_show (TZN_FID, f.tzn_c);
	mm_show (TZONE_FID, f.tzone_c);
	mm_show (LD_FID, f.ld_c);
	mm_show (LT_FID, f.lt_c);
	mm_show (DT_FID, f.dt_c);

	mm_show (UT_FID, f.ut_c);
	mm_show (UD_FID, f.ud_c);

	mm_show (JD_FID, f.jd_c);

	mm_show (LST_FID, f.lst_c);

	showit (SITE_FID, havesite ? absitename : nosite);
	mm_show (LAT_FID, f.lat_c);
	mm_show (LONG_FID, f.lng_c);
	print_magdecl ();
	mm_show (ELEV_FID, f.elev_c);

	if (all) {
	    mm_show (TEMP_FID, f.temp_c);
	    mm_show (PRES_FID, f.pres_c);
	    mm_show (EPOCH_FID, f.epoch_c);
	}

	calm_set ();
}

/* display dawn/dusk/length-of-night times. */
void
MainModel::mm_twilight ()
{
	MVTwilight t;

	mv_twilight (&now, t);
	mm_show (DAWN_FID, t.dawn_c);
	mm_show (DUSK_FID, t.dusk_c);
	mm_show (LON_FID, t.lon_c);
	mm_show (DIP_FID, t.dip_c);
	mm_show (LSTM_FID, t.lstm_c);
}

void
MainModel::mm_newcir (int y)
{
	if (y) {
	    if (!newcirflag) {
		newcirflag = 1;
		view->newcir (1);
	    }
	} else {
	    if (newcirflag)
		view->newcir (0);
	    newcirflag = 0;
	}
}

/* set and save the displayed site name */
void
MainModel::mm_sitename (const char * name)
{
	havesite = name != NULL;	/* yes, NULL is OK */
	msitename = name ? name : "";
	xehost().setRes (snres, havesite ? msitename.c_str() : nosite);
	std::string full = msitename;	/* sf_abbrev wants a char * */
	sf_abbrev (havesite ? &full[0] : NULL, absitename, MAXSITENL);
	mm_now (1);
}

/* called to set new lat/long Now. */
void
MainModel::mm_setll (double l, double L, int update)
{
	/* update everything */
	now.n_lat = l;
	now.n_lng = L;
	mm_sitename (NULL);

	/* guess a timezone from longitude */
	mv_setll (&now, l, L, &autotz);

	/* ok */
	if (update)
	    redraw_screen(1);
	else {
	    mm_now (1);
	    mm_newcir(1);
	    newcir_ = 1;
	}
}

/* called to set new site information in Now. */
void
MainModel::setsite (const Site * sp, int update)
{
	mv_setsite_ll (&now, sp);
	mm_sitename (sp->si_name);
	autotz = 1;
	mv_setsite_tz (&now, sp);

	/* ok */
	if (update)
	    redraw_screen(1);
	else {
	    mm_now (1);
	    mm_newcir(1);
	    newcir_ = 1;
	}
}

void
MainModel::print_magdecl()
{
	char msg[1024];
	DtCell c;
	int s;

	s = mv_magdecl (&now, c, msg);
	if (s < 0) {
	    if (s != lastmags)
		host_msg (0, "%s", msg);
	}
	lastmags = s;
	mm_show (MAG_FID, c);
}

void
MainModel::print_tminc()
{
	StepCode stepcode= stepopt ? stepopt->stepcode : FIXED_SS;
	DtCell c;

	mv_tminc (stepcode, stepopt ? stepopt->title : "", tminc, c);
	mm_show (STPSZ_FID, c);
}

void MainModel::print_updating() { print_status ("Updating..."); }

void
MainModel::print_idle()
{
	print_status ("Make changes then press Update to run.");
	if (!scrnoff)
	    view->goLabel ("Update");
}

void
MainModel::print_running(int reverse)
{
	if (reverse)
	    print_status ("Running in reverse... press Stop to stop.");
	else
	    print_status ("Running... press Stop to stop.");
	if (!scrnoff)
	    view->goLabel ("Stop");
}

void
MainModel::print_status (const char * s)
{
	/* the original compares the pointer (static strings): same as the text here */
	if (laststatus != s) {
	    if (!scrnoff)
		view->status (s);
	    laststatus = s;
	}
}

void
MainModel::print_nstep()
{
	if (nstep != lastnstep) {
	    char buf[16];
	    snprintf (buf, sizeof(buf), "%7d", nstep);
	    f_string (NSTEP_FID, buf);
	    lastnstep = nstep;
	}
}

void
MainModel::print_mspause()
{
	if (mspause != lastmspause) {
	    char buf[16];
	    snprintf (buf, sizeof(buf), "%7g", mspause/1000.0);
	    f_string (PAUSE_FID, buf);
	    lastmspause = mspause;
	}
}

/* sites.cpp read_files: share then private, sorted by name */
void
MainModel::read_sites ()
{
	char fn[1024];
	FILE *fp;

	free (sites);
	sites = NULL;
	nsites_ = 0;

	snprintf (fn, sizeof(fn), "%s/auxil/%s", getShareDir(), "xephem_sites");
	fp = fopenh (fn, "r");
	if (fp) {
	    sf_read_file (fp, &sites, &nsites_);
	    fclose (fp);
	} else
	    host_msg (1, "%s:\n%s", fn, syserrstr());
	snprintf (fn, sizeof(fn), "%s/%s", xehost().privateDir(), "xephem_sites");
	fp = fopenh (fn, "r");
	if (fp) {
	    sf_read_file (fp, &sites, &nsites_);
	    fclose (fp);
	}

	qsort ((void *)sites, (size_t)nsites_, sizeof(Site), sf_cmpf);
}

int
MainModel::nsites ()
{
	if (nsites_ < 0)
	    read_sites();
	return (nsites_);
}

const Site *
MainModel::site (int i)
{
	return (i >= 0 && i < nsites() ? &sites[i] : NULL);
}

/* sites_search: from the front, or after the one selected in the list */
int
MainModel::sitesSearch (const char *p, int start)
{
	if (nsites_ < 0)
	    read_sites();
	return (sf_search (sites, nsites_, nsites_ > 0 ? start%nsites_ : 0, p));
}
