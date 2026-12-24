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
/* mainview.cpp: see mainview.h.  [patched] 21, requested by Forrest Cowcat. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "xedata.h"
#include "host.h"
#include "mainview.h"

int
mv_step (Now *np, StepCode stepcode, int reverse, double tminc, MVRiset dm_riset, char msg[])
{
#define	RSACC	(30./3600./24.)	/* nominal rise/set accuracy, days */
#define	BADRS	(RS_ERROR|RS_CIRCUMPOLAR|RS_NEVERUP)
	double dawn, dusk;
	RiseSet rs;
	int status;
	Obj *op;
	int ret = 0;

	switch (stepcode) {
	case STEPDAWN_SS:
	    twilight_cir (np, dip, &dawn, &dusk, &status);
	    if ((status & (BADRS|RS_NORISE))
					|| (!reverse && mjd > dawn - RSACC)
					|| (reverse && mjd < dawn + RSACC)) {
		/* try another few days */
		Now n;
		(void) memcpy ((void *)&n, (void *)np, sizeof(Now));
		n.n_mjd += reverse ? -1 : 1;
		twilight_cir (&n, dip, &dawn, &dusk, &status);
		if (status & (BADRS|RS_NORISE)) {
		    n.n_mjd += reverse ? -1 : 1;
		    twilight_cir (&n, dip, &dawn, &dusk, &status);
		    if (status & (BADRS|RS_NORISE)) {
			strcpy (msg, "No dawn within two days.");
			ret = -1;
		    } else
			mjd = dawn;
		} else
		    mjd = dawn;
	    } else
		mjd = dawn;
	    break;

	case STEPDUSK_SS:
	    twilight_cir (np, dip, &dawn, &dusk, &status);
	    if ((status & (BADRS|RS_NOSET))
					|| (!reverse && mjd > dusk - RSACC)
					|| (reverse && mjd < dusk + RSACC)) {
		/* try another few days */
		Now n;
		(void) memcpy ((void *)&n, (void *)np, sizeof(Now));
		n.n_mjd += reverse ? -1 : 1;
		twilight_cir (&n, dip, &dawn, &dusk, &status);
		if (status & (BADRS|RS_NOSET)) {
		    n.n_mjd += reverse ? -1 : 1;
		    twilight_cir (&n, dip, &dawn, &dusk, &status);
		    if (status & (BADRS|RS_NOSET)) {
			strcpy (msg, "No dusk within two days.");
			ret = -1;
		    } else
			mjd = dusk;
		} else
		    mjd = dusk;
	    } else
		mjd = dusk;
	    break;

	case STEPSUNRISE_SS:
	    op = db_basic(SUN);
	    dm_riset (np, op, &rs);
	    if ((rs.rs_flags & (BADRS|RS_NORISE))
				|| (!reverse && mjd > rs.rs_risetm - RSACC)
				|| (reverse && mjd < rs.rs_risetm + RSACC)) {
		/* try another few days */
		Now n;
		(void) memcpy ((void *)&n, (void *)np, sizeof(Now));
		n.n_mjd += reverse ? -1 : 1;
		dm_riset (&n, op, &rs);
		if (rs.rs_flags & (BADRS|RS_NORISE)) {
		    n.n_mjd += reverse ? -1 : 1;
		    dm_riset (&n, op, &rs);
		    if (rs.rs_flags & (BADRS|RS_NORISE)) {
			strcpy (msg, "No sunrise within two days.");
			ret = -1;
		    } else
			mjd = rs.rs_risetm;
		} else
		    mjd = rs.rs_risetm;
	    } else
		mjd = rs.rs_risetm;
	    break;

	case STEPSUNSET_SS:
	    op = db_basic(SUN);
	    dm_riset (np, op, &rs);
	    if ((rs.rs_flags & (BADRS|RS_NOSET))
				|| (!reverse && mjd > rs.rs_settm - RSACC)
				|| (reverse && mjd < rs.rs_settm + RSACC)) {
		/* try another few days */
		Now n;
		(void) memcpy ((void *)&n, (void *)np, sizeof(Now));
		n.n_mjd += reverse ? -1 : 1;
		dm_riset (&n, op, &rs);
		if (rs.rs_flags & (BADRS|RS_NOSET)) {
		    n.n_mjd += reverse ? -1 : 1;
		    dm_riset (&n, op, &rs);
		    if (rs.rs_flags & (BADRS|RS_NOSET)) {
			strcpy (msg, "No sunset within two days.");
			ret = -1;
		    } else
			mjd = rs.rs_settm;
		} else
		    mjd = rs.rs_settm;
	    } else
		mjd = rs.rs_settm;
	    break;

	case STEPMOONRISE_SS:
	    op = db_basic(MOON);
	    dm_riset (np, op, &rs);
	    if ((rs.rs_flags & (BADRS|RS_NORISE))
				|| (!reverse && mjd > rs.rs_risetm - RSACC)
				|| (reverse && mjd < rs.rs_risetm + RSACC)) {
		/* try another few days */
		Now n;
		(void) memcpy ((void *)&n, (void *)np, sizeof(Now));
		n.n_mjd += reverse ? -1 : 1;
		dm_riset (&n, op, &rs);
		if (rs.rs_flags & (BADRS|RS_NORISE)) {
		    n.n_mjd += reverse ? -1 : 1;
		    dm_riset (&n, op, &rs);
		    if (rs.rs_flags & (BADRS|RS_NORISE)) {
			strcpy (msg, "No moonrise within two days.");
			ret = -1;
		    } else
			mjd = rs.rs_risetm;
		} else
		    mjd = rs.rs_risetm;
	    } else
		mjd = rs.rs_risetm;
	    break;

	case STEPMOONSET_SS:
	    op = db_basic(MOON);
	    dm_riset (np, op, &rs);
	    if ((rs.rs_flags & (BADRS|RS_NOSET))
				|| (!reverse && mjd > rs.rs_settm - RSACC)
				|| (reverse && mjd < rs.rs_settm + RSACC)) {
		/* try another few days */
		Now n;
		(void) memcpy ((void *)&n, (void *)np, sizeof(Now));
		n.n_mjd += reverse ? -1 : 1;
		dm_riset (&n, op, &rs);
		if (rs.rs_flags & (BADRS|RS_NOSET)) {
		    n.n_mjd += reverse ? -1 : 1;
		    dm_riset (&n, op, &rs);
		    if (rs.rs_flags & (BADRS|RS_NOSET)) {
			strcpy (msg, "No moonset within two days.");
			ret = -1;
		    } else
			mjd = rs.rs_settm;
		} else
		    mjd = rs.rs_settm;
	    } else
		mjd = rs.rs_settm;
	    break;

	case STEPFULLMOON_SS:
	    if (reverse) {
		/* start over a month ahead and search for prior full moon */
		double M, mjdn, mjdf;
		M = mjd + 32.0;
		do {
		    M -= 1.0;
		    moonnf (M, &mjdn, &mjdf);
		} while (mjdf >= mjd);
		mjd = mjdf;
	    } else {
		/* start over a month back and search for next full moon */
		double M, mjdn, mjdf;
		M = mjd - 32.0;
		do {
		    M += 1.0;
		    moonnf (M, &mjdn, &mjdf);
		} while (mjdf <= mjd);
		mjd = mjdf;
	    }
	    break;

	case STEPNEWMOON_SS:
	    if (reverse) {
		/* start over a month ahead and search for prior new moon */
		double M, mjdn, mjdf;
		M = mjd + 32.0;
		do {
		    M -= 1.0;
		    moonnf (M, &mjdn, &mjdf);
		} while (mjdn >= mjd);
		mjd = mjdn;
	    } else {
		/* start over a month back and search for next new moon */
		double M, mjdn, mjdf;
		M = mjd - 32.0;
		do {
		    M += 1.0;
		    moonnf (M, &mjdn, &mjdf);
		} while (mjdn <= mjd);
		mjd = mjdn;
	    }
	    break;

	/* FIXED_SS step options just use tminc */
	case FIXED_SS:
	    inc_mjd (np, tminc, reverse, 0);
	    break;

	/* increment in real time (wrt last set_t0()) */
	case RTC_SS:
	    inc_mjd (np, tminc, reverse, 1);
	    break;

	default:
	    printf ("mv_step(): bogus stepcode: %d\n", stepcode);
	    abort();
	}


#undef	RSACC
#undef	BADRS
	return (ret);
}

void
mv_twilight (Now *np, MVTwilight &t)
{
	static char nope[] = "-----";
	double dusk, dawn;
	Now midnight;
	int status;

	twilight_cir (np, dip, &dawn, &dusk, &status);

	/* twilight_cir gives UTC times; switch to LOCAL if prefered */
	if (pref_get(PREF_ZONE) == PREF_LOCALTZ) {
	    dawn -= np->n_tz/24.0;
	    dusk -= np->n_tz/24.0;
	}

	/* print what we can of dusk and dawn */
	if (status & (RS_NORISE|RS_ERROR|RS_CIRCUMPOLAR|RS_NEVERUP))
	    dc_string (t.dawn_c, nope);
	else
	    dc_mtime (t.dawn_c, mjd_hr(dawn));
	if (status & (RS_NOSET|RS_ERROR|RS_CIRCUMPOLAR|RS_NEVERUP))
	    dc_string (t.dusk_c, nope);
	else
	    dc_mtime (t.dusk_c, mjd_hr(dusk));

	/* length of night */
	if (status & RS_NEVERUP)
	    dc_mtime (t.lon_c, 24.0);
	else if (status & RS_CIRCUMPOLAR)
	    dc_mtime (t.lon_c, 0.0);
	else if (status & RS_ERROR)
	    dc_string (t.lon_c, nope);
	else if ((status & RS_NORISE) && (status & RS_NOSET))
	    dc_string (t.lon_c, nope);
	else {
	    /* at least one of dusk and dawn.
	     * if only rise, assume set at prior midnight.
	     * if only set, assume rises at next midnight.
	     * N.B. dawn+dusk are mjd
	     */
	    double tmp;
	    if (status & RS_NORISE)
		dawn = .5;
	    else if (status & RS_NOSET)
		dusk = -.5;
	    tmp = (dawn - dusk)*24.0;
	    range (&tmp, 24.0);
	    dc_mtime (t.lon_c, tmp);
	}

	/* dip */
	dc_double (t.dip_c, "%g\260", raddeg(dip));

	/* LST at midnight tonight */
	midnight = *np;
	midnight.n_mjd = mjd_day(mjd+1-tz/24.0) + tz/24.0;
	now_lst (&midnight, &dusk);
	dc_time (t.lstm_c, dusk);
}

/* the fields of mm_now() */
void
mv_now (Now *np, int all, int autodt, double DeltaT, MVNow &f)
{
	double lmjd = mjd - tz/24.0;
	double jd = mjd + MJD0;
	char buf[32];
	double tmp;

	dc_string (f.tzn_c, tznm);
	dc_sexa (f.tzone_c, tz, 3, 3600);
	dc_date (f.ld_c, mjd_day(lmjd));
	dc_time (f.lt_c, mjd_hr(lmjd));
	if (autodt)
	    dc_double (f.dt_c, "(Auto) %6.2f", DeltaT);
	else
	    dc_double (f.dt_c, "%.2f", DeltaT);

	dc_time (f.ut_c, mjd_hr(mjd));
	dc_date (f.ud_c, mjd_day(mjd));

	dc_double (f.jd_c, "%13.5f", jd);

	now_lst (np, &tmp);
	dc_time (f.lst_c, tmp);

	dc_dms_angle (f.lat_c, lat);
	dc_dms_angle (f.lng_c, -lng);	/* + west */
	if (pref_get(PREF_UNITS) == PREF_ENGLISH) {
	    tmp = elev * (ERAD*FTPM);	/* want ft, not earth radii*/
	    dc_double (f.elev_c, "%7.1f ft", tmp);
	} else {
	    tmp = elev * ERAD;		/* want m, not earth radii */
	    dc_double (f.elev_c, "%8.1f m", tmp);
	}

	if (all) {

	    tmp = temp;
	    if (pref_get(PREF_UNITS) == PREF_ENGLISH) {
		tmp = 9.*temp/5. + 32.0;   /* C -> F */
		strcpy (buf, "%5.1f F");
	    } else {
		strcpy (buf, "%5.1f C");
	    }
	    dc_double (f.temp_c, buf, tmp);

	    tmp = pressure;
	    if (pref_get(PREF_UNITS) == PREF_ENGLISH) {
		tmp /= 33.86;    /* want to see in. Hg, not hPa */
		dc_double (f.pres_c, "%5.2f in", tmp);
	    } else {
		dc_double (f.pres_c, "%5.0f hPa", tmp);
	    }

	    if (epoch == EOD)
		dc_string (f.epoch_c, "Of Date");
	    else {
		mjd_year (epoch, &tmp);
		dc_double (f.epoch_c, "%7.1f", tmp);
	    }
	}
}

/* print_magdecl() without its message */
int
mv_magdecl (Now *np, DtCell &c, char msg[])
{
        double yr, md;
	char dir[1024];
	int s;

	mjd_year (mjd, &yr);
	sprintf (dir, "%s/auxil", getShareDir());
	s = magdecl (lat, lng, elev*ERAD, yr, dir, &md, msg);
	if (s < 0)
	    md = 0;
	dc_dms_angle (c, md);
	return (s);
}

/* print_tminc() */
void
mv_tminc (StepCode stepcode, const char *title, double tminc, DtCell &c)
{
	char buf[32];

	switch (stepcode) {

	/* step options that are variable and identified by a name */
	case STEPDAWN_SS:	/* same as .. */
	case STEPDUSK_SS:	/* same as .. */
	case STEPSUNRISE_SS:	/* same as .. */
	case STEPSUNSET_SS:	/* same as .. */
	case STEPMOONRISE_SS:	/* same as .. */
	case STEPMOONSET_SS:	/* same as .. */
	case STEPFULLMOON_SS:	/* same as .. */
	case STEPNEWMOON_SS:	/* same as .. */
	case RTC_SS:
	    sprintf (buf, "%9s", title);
	    dc_string (c, buf);
	    break;

	/* FIXED_SS step options just use tminc */
	case FIXED_SS:
	    if (fabs(tminc) >= 48.0)
		dc_double (c, "%8.7gd", tminc/24.0);
	    else
		dc_sexa (c, tminc, 3, 3600);
	    break;

	default:
	    printf ("print_tminc(): bogus stepcode: %d\n", stepcode);
	    abort();
	}
}

/* ---- [patched] 29, requested by Forrest Cowcat: the main window's input side ---- */

/* N.B. leave RT Clock first!! */
const MVStepOption mv_step_options[] = {
    {"Clock",		RTC_SS,		 0.0,	"Advance by elapsed time"},
    {"24:00:00",	FIXED_SS,	24.0,	"Step by 1 day"},
    {" 1:00:00",	FIXED_SS,	1.0,	"Step by 1 hour"},
    {" 0:05:00",	FIXED_SS,	5./60.,	"Step by 5 minutes"},
    {" 0:01:00",	FIXED_SS,	1./60.,	"Step by 1 minute"},
    {"Dawn",		STEPDAWN_SS,	 0.0,	"Step to next dawn"},
    {"Dusk",		STEPDUSK_SS,	 0.0,	"Step to next dusk"},
    {"Sun rise",	STEPSUNRISE_SS,	 0.0,	"Step to next sun rise"},
    {"Sun set",		STEPSUNSET_SS,	 0.0,	"Step to next sun set"},
    {"Moon rise",	STEPMOONRISE_SS, 0.0,	"Step to next moon rise"},
    {"Moon set",	STEPMOONSET_SS,	 0.0,	"Step to next moon set"},
    {"Full moon",	STEPFULLMOON_SS, 0.0,	"Step to next full moon"},
    {"New moon",	STEPNEWMOON_SS,	 0.0,	"Step to next new moon"},
    {"Sidereal Day",	FIXED_SS,  24.*SIDRATE,	"Step by 1 Earth rotation"},
    {"Sidereal Month",	FIXED_SS,  27.3215*24.,	"Step by 1 Lunar revolution"},
};
const int mv_nstep_options = (int)(sizeof(mv_step_options)/sizeof(mv_step_options[0]));

/* if the code is one that defines a fixed tminc, set it too.
 * if bp doesn't match any of the step options, we assume it's a
 * literal time value.
 * N.B. continue to support RTC and rtc as code strings for compatability.
 */
void
mv_set_step_code (const char *bp, const MVStepOption **sopp, double *tminc)
{
	int i;

	for (i = 0; i < mv_nstep_options; i++) {
	    const MVStepOption *sop = &mv_step_options[i];
	    if (strcmp (sop->title, bp) == 0) {
		*sopp = sop;
		if (sop->stepcode == FIXED_SS)
		    *tminc = sop->inc;
		return;
	    }
	}

	if (bp[0] == 'r' || bp[0] == 'R')
	    *sopp = &mv_step_options[0];
	else {
	    *sopp = NULL;
	    if (strpbrk(bp, "dD"))
		*tminc = atod(bp) * 24.0;
	    else if (strpbrk(bp, "sS"))
		*tminc = atod(bp) * 24.0 * SIDRATE;
	    else if (strpbrk(bp, "yY"))
		*tminc = atod(bp) * 365.2425 * 24.0; /* mean gregorian */
	    else
		f_scansexa (bp, tminc);
	}
}

int
mv_chg_fld (MVFid fid, const char *bp, Now *np, MVInput &in)
{
	int new_ = 0;
	double tmp;

	in.setll = in.twilight = in.pnstep = in.pmspause = in.ptminc = 0;

	switch (fid) {
	case JD_FID:
	    mjd = atod(bp) - MJD0;
	    set_t0 (np);
	    new_ = 1;
	    break;

	case UD_FID:
	    {
		double day, newmjd0;
		int month, year;

		mjd_cal (mjd, &month, &day, &year); /* init with now */
		f_sscandate (bp, in.datefmt, &month, &day, &year);
		cal_mjd (month, day, year, &newmjd0);

		/* if don't see a decimal retain current hours */
		if (strchr(bp,'.'))
		    mjd = newmjd0;
		else
		    mjd = newmjd0 + mjd_hr(mjd)/24.0;
	    }
	    set_t0 (np);
	    new_ = 1;
	    break;

	case UT_FID:
	    f_scansexa (bp, &tmp);
	    mjd = mjd_day(mjd) + tmp/24.0;
	    set_t0 (np);
	    new_ = 1;
	    break;

	case LD_FID:
	    {
		double day, newlmjd0;
		int month, year;

		mjd_cal (mjd-tz/24.0, &month, &day, &year); /* now */
		f_sscandate (bp, in.datefmt, &month, &day, &year);
		cal_mjd (month, day, year, &newlmjd0);

		/* if don't see a decimal retain current hours */
		if (strchr(bp,'.'))
		    mjd = newlmjd0;
		else
		    mjd = newlmjd0 + mjd_hr(mjd-tz/24.0)/24.0;
		mjd += tz/24.0;
	    }
	    set_t0 (np);
	    new_ = 1;
	    break;

	case LT_FID:
	    f_scansexa (bp, &tmp);
	    mjd = mjd_day(mjd-tz/24.0) + (tmp + tz)/24.0;
	    set_t0 (np);
	    new_ = 1;
	    break;

	case DT_FID:
	    if (strchr (bp, 'A') || strchr (bp, 'a')) {
		in.DeltaT = deltat(mjd);
		in.autodt = 1;
	    } else {
		in.DeltaT = atod (bp);
		in.autodt = 0;
	    }
	    new_ = 1;
	    break;

	case LST_FID:
	    {
		double lst, gst, utc;

		/* read goal */
		f_scansexa (bp, &lst);

		/* compute new mjd based on basic transform */
		gst = lst - radhr(lng); /* convert to gst */
		range (&gst, 24.0);
		gst_utc (mjd_day(mjd), gst, &utc);
		mjd = mjd_day(mjd) + utc/24.0;

		/* repeat to add apparent refinements within now_lst() */
		now_lst (np, &tmp);
		tmp -= lst;
		if (tmp < -12) tmp += 24;
		if (tmp >  12) tmp -= 24;
		mjd -= tmp*(SIDRATE/24.0);
	    }
	    set_t0 (np);
	    new_ = 1;
	    break;

	case TZN_FID:
	    (void) strncpy (tznm, bp, sizeof(tznm)-1);
	    in.autotz = 0;
	    new_ = 1;
	    break;

	case TZONE_FID:
	    /* TZONE_FID */
	    f_scansexa (bp, &tz);
	    in.autotz = 0;
	    new_ = 1;
	    break;

	case LONG_FID:
	    f_scansexa (bp, &tmp);
	    lng = degrad (-tmp); 	/* want <0 radians west */
	    in.setll = 1;
	    new_ = 1;
	    break;

	case LAT_FID:
	    f_scansexa (bp, &tmp);
	    lat = degrad (tmp);
	    in.setll = 1;
	    new_ = 1;
	    break;

	case ELEV_FID:
	    if (sscanf (bp, "%lf", &elev) == 1) {
		if (in.english)
		    elev /= (ERAD*FTPM);	/* ft to earth radii */
		else
		    elev /= ERAD;		/* m to earth radii */
		new_ = 1;
	    }
	    break;

	case DIP_FID:
	    if (f_scansexa (bp, &tmp) == 0) {
		if (tmp < 0)
		    host_msg (1, "Twilight dip must be at least 0");
		else {
		    dip = degrad(tmp);
		    in.twilight = 1;
		}
	    }
	    break;

	case NSTEP_FID:
	    (void) sscanf (bp, "%d", &in.nstep);
	    in.pnstep = 1;
	    break;

	case PAUSE_FID:
	    /* [patched] 35, BUGFIXES 28: tmp was used even when nothing could be read */
	    if (sscanf (bp, "%lf", &tmp) == 1)
		in.mspause = (int)(tmp*1000 + 0.5);
	    in.pmspause = 1;
	    break;

	case TEMP_FID:
	    if (sscanf (bp, "%lf", &temp) == 1) {
		if (in.english)
		    temp = 5./9.*(temp - 32.0);	/* want degs C */
		if (temp < -100 || temp > 100) {
		    host_msg (0, "NOTICE: very unusual temperature: %g C", temp);
		}
		new_ = 1;
	    }
	    break;

	case PRES_FID:
	    if (sscanf (bp, "%lf", &pressure) == 1) {
		if (in.english)
		    pressure *= 33.86;		/* want hPa */
		if (pressure < 0 || pressure > 4000) {
		    host_msg (0,
			    "NOTICE: very unusual atmospheric pressure: %g hPa",
								    pressure);
		}
		new_ = 1;
	    }
	    break;

	case EPOCH_FID:
	    if (bp[0] == 'e' || bp[0] == 'E' || bp[0] == 'o' || bp[0] == 'O')
		epoch = EOD;
	    else {
		double e;
		e = atod(bp);
		year_mjd (e, &epoch);
	    }
	    new_ = 1;
	    break;

	case STPSZ_FID:
	    mv_set_step_code (bp, &in.stepopt, &in.tminc);
	    set_t0 (np);
	    in.ptminc = 1;
	    break;

	default:
	    new_ = -1;
	    break;
	}

	return (new_);
}

void
mv_setll (Now *np, double l, double L, int *autotz)
{
	int hr;

	lat = l;
	lng = L;

	/* guess a timezone from longitude */
	hr = ((((int)floor((raddeg(-L)+7.5)/15))+24)%24);
	if (hr > 12)
	    hr -= 24;
	*autotz = 0;
	tz = hr;
	sprintf (tznm, "UTC%c%d", hr > 0 ? '-' : '+', abs(hr));
}

/* called to set new site information in Now: the location part of mm_setsite.
 * [patched] 41, line for line from GUI/xephem/mainmenu.cpp.
 */
void
mv_setsite_ll (Now *np, const Site * sp)
{
	/* update everything */
	lat = sp->si_lat;
	lng = sp->si_lng;
	elev = sp->si_elev/ERAD;	/* m to earth radii */
}

/* the time zone part of mm_setsite: TZ from the site, then tz and tznm from the system.
 * [patched] 41, line for line from GUI/xephem/mainmenu.cpp.
 */
void
mv_setsite_tz (Now *np, const Site * sp)
{
	static char envbuf[128]; /* putenv() wants stable string */

	snprintf (envbuf, sizeof(envbuf), "TZ=%s", sp->si_tzdefn);
#ifdef _WIN32
	/* [patched] 72, BUGFIXES 65: an empty TZ is UTC to the C library, but Windows' putenv() removes
	 * the variable then, and the computer's own zone comes in; tz_posix() takes ":" for UTC
	 */
	if (!sp->si_tzdefn[0])
	    snprintf (envbuf, sizeof(envbuf), "TZ=:");
#endif
	putenv (envbuf);
	tzset();
	(void) tz_fromsys (np);
}

/* read the next entry from fp, the loop of ext_readnext.
 * if find one, set Now time/lat/long and return 0, else return -1 at end of file.
 * [patched] 41, line for line from GUI/xephem/mainmenu.cpp.
 */
int
mv_ext_scan (FILE *fp, Now *np)
{
	double rjd, rlat, rlng;
	char buf[1024];

	while (fgets (buf, sizeof(buf), fp)) {
	    if (sscanf (buf, "%lf %lf %lf", &rjd, &rlat, &rlng) == 3) {
		/* update the new time/lat/long */
		lat = rlat;
		lng = -rlng; 	/* we want <0 radians west */
		mjd = rjd - MJD0;
		return (0);
	    }
	}

	return (-1);
}
