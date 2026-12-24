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
/* fsformat.cpp: the string formatters of GUI/xephem/formats.cpp, which need no GUI.
 * [patched] 19, requested by Forrest Cowcat: moved here verbatim so data/datatable.cpp can use
 * them; the widget versions (f_ra, f_pangle ...) stay in GUI/xephem/formats.cpp.
 */
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "xedata.h"
#include "datatable.h"

/* print ra, in radians, into string out[] in hours according to precision pref.
 */
void
fs_ra (char out[], double ra)
{
	if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
	    fs_sexa (out, radhr(ra), 2, 600);
	else
	    fs_sexa (out, radhr(ra), 2, 360000);
}

/* print dec, a, in rads, as degrees into string out[] according to desired
 * precision preference.
 */
void
fs_prdec(char out[], double a)
{
	if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
	    fs_sexa (out, raddeg(a), 3, 60);
	else
	    fs_sexa (out, raddeg(a), 3, 36000);
}

/* print time, t, as hh:mm:ss */
void
fs_time (char out[], double t)
{
	range (&t, 24.0);
#ifdef AVOID_24H
	if (t >= 24.0 - 1./3600./2.)
	    t = 0;
#endif /* AVOID_24H */
	fs_sexa (out, t, 2, 3600);
}

/* print time, t, as hh:mm into out[] */
void
fs_mtime (char out[], double t)
{
	range (&t, 24.0);
#ifdef AVOID_24H
	if (t >= 24.0 - 1./60./2.)
	    t = 0;
#endif /* AVOID_24H */
	fs_sexa (out, t, 2, 60);
}

/* print angle, a, in rads, as degrees into string out[] in form ddd:mm */
void
fs_dm_angle(char out[], double a)
{
	fs_sexa (out, raddeg(a), 3, 60);
}

/* print angle, a, in rads, as degrees into string out[] according to desired
 * precision preference.
 */
void
fs_pangle(char out[], double a)
{
	if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
	    fs_sexa (out, raddeg(a), 3, 60);
	else
	    fs_sexa (out, raddeg(a), 3, 3600);
}

/* print angle, a, in rads, as degrees into string out[] in form dddd:mm:ss */
void
fs_dms_angle(char out[], double a)
{
	fs_sexa (out, raddeg(a), 4, 3600);
}

/* fill buf() with given timezone name 
@param tzpref;     PREF_UTCTZ or PREF_LOCALTZ
*/
void
fs_tz (char buf[], int tzpref, Now * np)
{
	if (tzpref == PREF_UTCTZ)
	    (void) strcpy(buf, "UTC");
	else if (tznm[0] == '\0') {
	    if (tz == 0)
		(void) strcpy(buf, "UTC");
	    else
		(void) sprintf(buf, "UTC%c%g", tz<0?'+':'-', fabs(tz));
	} else
	    (void) strcpy (buf, tznm);
}

/* fill buf[] with time stamp from np */
void
fs_timestamp (Now * np, char stamp[])
{
	double lmjd;
	char d[32], t[32];
	char timezonename[32];
	int tzpref = pref_get (PREF_ZONE);

	lmjd = mjd;
	if (tzpref == PREF_LOCALTZ)
	    lmjd -= tz/24.0;

	fs_date (d, pref_get(PREF_DATE_FORMAT), mjd_day(lmjd));
	fs_time (t, mjd_hr(lmjd));

	fs_tz (timezonename, tzpref, np);
	(void) sprintf (stamp, "%s %s %s", d, t, timezonename);
}

/* the cell versions of GUI/xephem/formats.cpp's f_string, f_double, f_sexa, f_ra, f_prdec,
 * f_pangle, f_dm_angle, f_time and f_mtime: the same text, the same logged value.
 * [patched] 21: moved here from data/datatable.cpp for the main window, with f_date and f_dms_angle.
 */
void
dc_string (DtCell & o, const char *s)
{
	snprintf (o.s, sizeof(o.s), "%s", s);
	o.v = 0.0;
	o.num = 0;
}

void
dc_double (DtCell & o, const char * fmt, double f)
{
#ifdef __GNUC__		/* fmt is one of dt_format's own literals, as f_double's was */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
	(void) snprintf (o.s, sizeof(o.s), fmt, f);
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
	o.v = f;
	o.num = 1;
}

void
dc_sexa (DtCell & o, double a, int w, int fracbase)
{
	fs_sexa (o.s, a, w, fracbase);
	o.v = a;
	o.num = 1;
}

void
dc_ra (DtCell & o, double ra)
{
	if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
	    dc_sexa (o, radhr(ra), 2, 600);
	else
	    dc_sexa (o, radhr(ra), 2, 360000);
}

void
dc_prdec (DtCell & o, double a)
{
	if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
	    dc_sexa (o, raddeg(a), 3, 60);
	else
	    dc_sexa (o, raddeg(a), 3, 36000);
}

void
dc_time (DtCell & o, double t)
{
	range (&t, 24.0);
#ifdef AVOID_24H
	if (t >= 24.0 - 1./3600./2.)
	    t = 0;
#endif /* AVOID_24H */
	dc_sexa (o, t, 2, 3600);
}

void
dc_mtime (DtCell & o, double t)
{
	range (&t, 24.0);
#ifdef AVOID_24H
	if (t >= 24.0 - 1./60./2.)
	    t = 0;
#endif /* AVOID_24H */
	dc_sexa (o, t, 2, 60);
}

void
dc_dm_angle (DtCell & o, double a)
{
	dc_sexa (o, raddeg(a), 3, 60);
}

void
dc_pangle (DtCell & o, double a)
{
	if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
	    dc_sexa (o, raddeg(a), 3, 60);
	else
	    dc_sexa (o, raddeg(a), 3, 3600);
}

void
dc_dms_angle (DtCell & o, double a)
{
	dc_sexa (o, raddeg(a), 4, 3600);
}

void
dc_date (DtCell & o, double jd)
{
	char out[32];
	double tmp;

	fs_date (out, pref_get(PREF_DATE_FORMAT), jd);

	/* shadow to the plot subsystem as years. */
	mjd_year (jd, &tmp);
	snprintf (o.s, sizeof(o.s), "%s", out);
	o.v = tmp;
	o.num = 1;
}
