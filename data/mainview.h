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
/* mainview.h: the main window's numbers, without a GUI.  [patched] 21, requested by Forrest
 * Cowcat: mm_step_now, mm_twilight, the fields of mm_now, print_magdecl and print_tminc of
 * GUI/xephem/mainmenu.cpp moved here line for line (data/mainview.cpp).  Each f_xxx(fw(FID), ...)
 * of the original fills a DtCell (data/datatable.h): the text and the value logged for plotting.
 */
#ifndef MAINVIEW_H
#define MAINVIEW_H

#include "astro.h"
#include "datatable.h"
#include "sitesfile.h"

/* the ways time can be stepped (was mainmenu.cpp's).
 * the fixed ones use tminc (in hours); the variable ones compute it each iteration.
 */
typedef enum {
    FIXED_SS, STEPDAWN_SS, STEPDUSK_SS, STEPSUNRISE_SS, STEPSUNSET_SS,
    STEPFULLMOON_SS, STEPNEWMOON_SS, RTC_SS, STEPMOONRISE_SS, STEPMOONSET_SS
} StepCode;

/* rise/set as the Data Table options say (dm_riset) */
typedef void (*MVRiset) (Now *np, Obj *op, RiseSet *rsp);

/* take one time step of kind stepcode at np.  return 0, or -1 with the reason in msg[] when no
 * dawn, dusk, rise or set was found within two days (the caller then stops looping).
 */
extern int mv_step (Now *np, StepCode stepcode, int reverse, double tminc, MVRiset riset,
								char msg[]);

/* the Night box: dawn, dusk, length of night, twilight dip, LST at midnight */
struct MVTwilight {
    DtCell dawn_c, dusk_c, lon_c, dip_c, lstm_c;
};
extern void mv_twilight (Now *np, MVTwilight &t);

/* the Local and Time boxes (all: also temperature, pressure and equinox) */
struct MVNow {
    DtCell tzn_c, tzone_c, ld_c, lt_c, dt_c, ut_c, ud_c, jd_c,
	lst_c, lat_c, lng_c, elev_c, temp_c, pres_c, epoch_c;
};
extern void mv_now (Now *np, int all, int autodt, double DeltaT, MVNow &f);

/* magnetic declination; returns magdecl()'s status, msg[] says why when < 0 (then 0 is shown) */
extern int mv_magdecl (Now *np, DtCell &c, char msg[]);

/* the Step field: title of a named step option, else tminc */
extern void mv_tminc (StepCode stepcode, const char *title, double tminc, DtCell &c);

/* [patched] 29, requested by Forrest Cowcat: the input side of the main window.  The field ids,
 * the step options and chg_fld()/mm_set_step_code() of GUI/xephem/mainmenu.cpp moved here.
 */

/* field ids (was mainmenu.cpp's FID).
 * N.B. must be in same order as they appear in mainmenu.cpp's mm_field_map[].
 */
typedef enum {
    JD_FID, UD_FID, UT_FID, LST_FID,TZN_FID, TZONE_FID, LD_FID, LT_FID, DT_FID,
    DIP_FID, DAWN_FID, DUSK_FID, LON_FID, LSTM_FID, GAP_FID, STPSZ_FID, NSTEP_FID,
    PAUSE_FID, SITE_FID, LAT_FID, LONG_FID, ELEV_FID, TEMP_FID, PRES_FID,
    EPOCH_FID, MAG_FID
} MVFid;

/* one way to step time */
struct MVStepOption {
    const char *title;	/* name of this step option as a string */
    StepCode stepcode;	/* one of the StepCodes enum codes */
    double inc;		/* if code is FIXED_SS: fixed time step, in hours */
    const char *tip;	/* quick tip */
};
/* N.B. RT Clock is first: mv_step_options[0] */
extern const MVStepOption mv_step_options[];
extern const int mv_nstep_options;

/* set *sopp (NULL: just use *tminc) and maybe *tminc from the step code string bp: the title of
 * a step option, r/R for the clock, else a literal time value (d days, s sidereal days, y years,
 * else h:m:s).
 */
extern void mv_set_step_code (const char *bp, const MVStepOption **sopp, double *tminc);

/* what chg_fld works on besides Now */
struct MVInput {
    int datefmt;	/* pref_get(PREF_DATE_FORMAT) */
    int english;	/* pref_get(PREF_UNITS) == PREF_ENGLISH */
    double DeltaT;
    int autodt, autotz, nstep, mspause;
    double tminc;
    const MVStepOption *stepopt;

    /* set for the GUI to follow up, in this order: mm_setll(lat, lng, 0), mm_twilight(),
     * print_nstep(), print_mspause(), print_tminc()
     */
    int setll, twilight, pnstep, pmspause, ptminc;
};

/* react to field fid according to the string input at bp: crack the buffer and update np and in.
 * return 1 if this invalidates any of the times or needs all related fields updated, else 0.
 * SITE_FID is the GUI's (sites list); it and any id that is not an input return -1.
 */
extern int mv_chg_fld (MVFid fid, const char *bp, Now *np, MVInput &in);

/* lat/long changed by hand: set them and guess a timezone from the longitude (was mm_setll) */
extern void mv_setll (Now *np, double l, double L, int *autotz);

/* [patched] 41: mm_setsite's location and time zone steps, ext_readnext's scan */
extern void mv_setsite_ll (Now *np, const Site *sp);
extern void mv_setsite_tz (Now *np, const Site *sp);
extern int mv_ext_scan (FILE *fp, Now *np);

#endif /* MAINVIEW_H */
