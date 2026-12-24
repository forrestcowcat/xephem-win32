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
/* pscap.cpp: what Print... writes below each view's picture, see pscap.h.  67: moved here from the
 * views in GUI/xephem (requested by Forrest Cowcat); what is written is unchanged.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <iterator>

#include "astro.h"
#include "xedata.h"
#include "preferences.h"
#include "earthview.h"
#include "moonview.h"
#include "pscap.h"

/* printing table row, up from bottom */
#define	JUP_ROW		16
#define	SAT_ROW		20
#define	URA_ROW		17
#define	MAM_ROW		20
#define	PRCW		7	/* printing char width */

/* label print with center lat/long */
static void
earth_ll (PSOut &out, const char *tag, double lt, double lg, int x, int y)
{
	char ltstr[32], lgstr[32];
	char buf[128];

	fs_sexa (ltstr, raddeg(fabs(lt)), 3, 3600);
	(void) strcat (ltstr, lt < 0 ? " S" : " N");

	fs_sexa (lgstr, raddeg(fabs(lg)), 4, 3600);
	(void) strcat (lgstr, lg < 0 ? " W" : " E");

	(void) sprintf (buf, "(%s:) %d %d rstr (%s  %s) %d %d lstr\n",
					    tag, x, y, ltstr, lgstr, x+10, y);
	out.direct (buf);
}

/* grs: longitude of the Great Red Spot */
void
pscap_jupiter (PSOut &out, Now *np, const char *site, double grs)
{
	const char *zone;
	int ctrx = (int)(8.5*72/2);
	Obj *eop = db_basic (SUN);
	Obj *jop = db_basic (JUPITER);
	MoonData md[J_NMOONS];
	double cmlI, cmlII;
	double tzmjd, jupsize;
	char *bp, buf[256], buf2[32], dir[512];
	double polera, poledec;	/* not used here */
	int n, x, y, i;

        /* compute all info */
	sprintf (buf, "%s/auxil", getShareDir());
	bp = expand_home (buf);
        jupiter_data (mjd, bp, eop, jop, &jupsize, &cmlI, &cmlII, &polera,
								&poledec, md);

	/* border */
	y = (int)AROWY(JUP_ROW+.5);
	sprintf (buf, "newpath 72 %d moveto 540 %d lineto stroke\n", y, y);
	out.direct (buf);

	/* title */
	y = AROWY(JUP_ROW-2);
	if (pref_get(PREF_ZONE) == PREF_UTCTZ) {
	    tzmjd = mjd;
	    zone = "UTC";
	} else {
	    tzmjd = mjd-tz/24;
	    zone = tznm;
	}
	fs_time (buf, mjd_hr(tzmjd));
	fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(tzmjd));
	snprintf(dir, std::size(dir),"(XEphem Jupiter View at %s %s %s, JD %13.5f) %d %d cstr\n",
					buf, buf2, zone, mjd+MJD0, ctrx, y);
	out.direct (dir);

	/* GRS and CML */
	sprintf (buf,
	    "GRS in Sys II = %7.3f; CML in Sys I = %7.3f, in Sys II = %7.3f",
					    grs, raddeg(cmlI), raddeg(cmlII));
	y = AROWY(JUP_ROW-3);
	snprintf (dir, std::size(dir), "(%s) %d %d cstr\n", buf, ctrx, y);
	out.direct (dir);

	/* location if topocentric */
	if (pref_get(PREF_EQUATORIAL) == PREF_TOPO) {
	    char s;

	    bp = buf;
	    bp += sprintf (bp, "From ");

	    if (site)
		bp += sprintf (bp, "%s at ", PSOut::clean(site).c_str());

	    /* N.B. without the s= business the sign is printed wrong!! */

	    fs_sexa (buf2, raddeg(fabs(lat)), 3, 3600);
	    bp += sprintf (bp, "Latitude %s %c ", buf2, s=(lat<0 ? 'S' : 'N'));

	    fs_sexa (buf2, raddeg(fabs(lng)), 4, 3600);
	    bp += sprintf (bp, "Longitude %s %c", buf2, s=(lng<0 ? 'W' : 'E'));

	    snprintf (dir, std::size(dir), "(%s) %d %d cstr\n", buf, ctrx, AROWY(JUP_ROW-4));
	    out.direct (dir);
	}

	/* table heading */
	bp = buf;
	bp += sprintf (bp, "%s ", pref_get(PREF_EQUATORIAL) == PREF_TOPO ?
						"Topocentric" : "Geocentric");
	if (epoch == EOD)
	    bp += sprintf (bp, "Apparent EOD");
	else {
	    double tmp;
	    mjd_year (epoch, &tmp);
	    bp += sprintf (bp, "Astrometric %.2f", tmp);
	}
	y = AROWY(JUP_ROW-5);
	snprintf (dir, std::size(dir), "(%s Moon Positions, XYZ in Jupiter radii) %d %d cstr\n",
								buf, ctrx,y);
	out.direct (dir);


	/* stats for each row */
	for (i = 0; i < J_NMOONS; i++) {
	    y = AROWY(JUP_ROW-7-i);
	    x = 75;

	    if (i == 0) {
		sprintf (dir, "(Tag) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    if (md[i].tag) {
		n = sprintf (buf, "%-3s", md[i].tag);
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    } else
		n = 3;
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Name) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%-8s", md[i].full);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(E) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].evis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(S) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].svis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(P) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].pshad);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(T) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].trans);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( X +E) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].x);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Y +S) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].y);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Z +front) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].z);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   RA) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, radhr(md[i].ra), 2, 360000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   Dec) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, raddeg(md[i].dec), 3, 36000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Mag) %d %d lstr\n", x, AROWY(JUP_ROW-6-i));
		out.direct (dir);
	    }
	    sprintf (buf, "%4.1f ", md[i].mag);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	}
}

void
pscap_saturn (PSOut &out, Now *np, const char *site)
{
	const char *zone;
	int ctrx = (int)(8.5*72/2);
	Obj *eop = db_basic (SUN);
	Obj *sop = db_basic (SATURN);
	MoonData md[S_NMOONS];
	double etilt, stilt;
	double tzmjd, satsize;
	char *bp, buf[1024], buf2[32], dir[2048];
	double polera, poledec;	/* not used here */
	int n, x, y, i;

	/* compute all info */
	sprintf (buf, "%s/auxil", getShareDir());
	bp = expand_home (buf);
        saturn_data (mjd, bp, eop, sop, &satsize, &etilt, &stilt, &polera,
								&poledec, md);

	/* border */
	y = (int)AROWY(SAT_ROW+.5);
	sprintf (buf, "newpath 72 %d moveto 540 %d lineto stroke\n", y, y);
	out.direct (buf);

	/* title */
	y = AROWY(SAT_ROW-2);
	if (pref_get(PREF_ZONE) == PREF_UTCTZ) {
	    tzmjd = mjd;
	    zone = "UTC";
	} else {
	    tzmjd = mjd-tz/24;
	    zone = tznm;
	}
	fs_time (buf, mjd_hr(tzmjd));
	fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(tzmjd));
	snprintf (dir, std::size(dir),"(XEphem Saturn View at %s %s %s, JD %13.5f) %d %d cstr\n",
					buf, buf2, zone, mjd+MJD0, ctrx, y);
	out.direct (dir);

	/* ring tilts */
	sprintf (buf,
	   "Ring tilt, degrees, front +S: From Earth = %7.3f, From Sun = %7.3f",
						raddeg(etilt), raddeg(stilt));
	y = AROWY(SAT_ROW-3);
	snprintf (dir, std::size(dir), "(%s) %d %d cstr\n", buf, ctrx, y);
	out.direct (dir);

	/* location if topocentric */
	if (pref_get(PREF_EQUATORIAL) == PREF_TOPO) {
	    char s;

	    bp = buf;
	    bp += sprintf (bp, "From ");

	    if (site)
		bp += sprintf (bp, "%s at ", PSOut::clean(site).c_str());

	    /* N.B. without the s= business the sign is printed wrong!! */

	    fs_sexa (buf2, raddeg(fabs(lat)), 3, 3600);
	    bp += sprintf (bp, "Latitude %s %c ", buf2, s=(lat<0 ? 'S' : 'N'));

	    fs_sexa (buf2, raddeg(fabs(lng)), 4, 3600);
	    bp += sprintf (bp, "Longitude %s %c", buf2, s=(lng<0 ? 'W' : 'E'));

	    snprintf (dir, std::size(dir), "(%s) %d %d cstr\n", buf, ctrx, AROWY(SAT_ROW-4));
	    out.direct (dir);
	}

	/* table heading */
	bp = buf;
	bp += sprintf (bp, "%s ", pref_get(PREF_EQUATORIAL) == PREF_TOPO ?
						"Topocentric" : "Geocentric");
	if (epoch == EOD)
	    bp += sprintf (bp, "Apparent EOD");
	else {
	    double tmp;
	    mjd_year (epoch, &tmp);
	    bp += sprintf (bp, "Astrometric %.2f", tmp);
	}
	y = AROWY(SAT_ROW-5);
	snprintf (dir, std::size(dir), "(%s Moon Positions, XYZ in Saturn radii) %d %d cstr\n",
								buf, ctrx,y);
	out.direct (dir);

	/* stats for each row */
	for (i = 0; i < S_NMOONS; i++) {
	    y = AROWY(SAT_ROW-7-i);
	    x = 65;

	    if (i == 0) {
		sprintf (dir, "(Tag) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    if (md[i].tag) {
		n = sprintf (buf, "%-4s", md[i].tag);
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    } else
		n = 4;
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Name) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%-9s", md[i].full);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(E) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].evis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(S) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].svis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(P) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].pshad);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(T) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].trans);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( X +E) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].x);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Y +S) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].y);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Z +front) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].z);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   RA) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, radhr(md[i].ra), 2, 360000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   Dec) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, raddeg(md[i].dec), 3, 36000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Mag) %d %d lstr\n", x, AROWY(SAT_ROW-6-i));
		out.direct (dir);
	    }
	    sprintf (buf, "%4.1f ", md[i].mag);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	}
}

void
pscap_uranus (PSOut &out, Now *np, const char *site)
{
	const char *zone;
	int ctrx = (int)(8.5*72/2);
	Obj *eop = db_basic (SUN);
	Obj *uop = db_basic (URANUS);
	MoonData md[U_NMOONS];
	double tzmjd, usize;
	char *bp, buf[256], buf2[32], dir[512];
	double polera, poledec;	/* not used here */
	int n, x, y, i;

        /* compute md[0].x/y/z/mag/ra/dec and md[1..NM-1].x/y/z/mag info */
	sprintf (buf, "%s/auxil", getShareDir());
	bp = expand_home (buf);
        uranus_data(mjd, bp, eop, uop, &usize, &polera, &poledec, md);

	/* border */
	y = (int)AROWY(URA_ROW+.5);
	sprintf (buf, "newpath 72 %d moveto 540 %d lineto stroke\n", y, y);
	out.direct (buf);

	/* title */
	y = AROWY(URA_ROW-2);
	if (pref_get(PREF_ZONE) == PREF_UTCTZ) {
	    tzmjd = mjd;
	    zone = "UTC";
	} else {
	    tzmjd = mjd-tz/24;
	    zone = tznm;
	}
	fs_time (buf, mjd_hr(tzmjd));
	fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(tzmjd));
	snprintf(dir, std::size(dir),"(XEphem Uranus View at %s %s %s, JD %13.5f) %d %d cstr\n",
					buf, buf2, zone, mjd+MJD0, ctrx, y);
	out.direct (dir);

	/* location if topocentric */
	if (pref_get(PREF_EQUATORIAL) == PREF_TOPO) {
	    char s;

	    bp = buf;
	    bp += sprintf (bp, "From ");

	    if (site)
		bp += sprintf (bp, "%s at ", PSOut::clean(site).c_str());

	    /* N.B. without the s= business the sign is printed wrong!! */

	    fs_sexa (buf2, raddeg(fabs(lat)), 3, 3600);
	    bp += sprintf (bp, "Latitude %s %c ", buf2, s=(lat<0 ? 'S' : 'N'));

	    fs_sexa (buf2, raddeg(fabs(lng)), 4, 3600);
	    bp += sprintf (bp, "Longitude %s %c", buf2, s=(lng<0 ? 'W' : 'E'));

	    snprintf (dir, std::size(dir), "(%s) %d %d cstr\n", buf, ctrx, AROWY(URA_ROW-4));
	    out.direct (dir);
	}

	/* table heading */
	bp = buf;
	bp += sprintf (bp, "%s ", pref_get(PREF_EQUATORIAL) == PREF_TOPO ?
						"Topocentric" : "Geocentric");
	if (epoch == EOD)
	    bp += sprintf (bp, "Apparent EOD");
	else {
	    double tmp;
	    mjd_year (epoch, &tmp);
	    bp += sprintf (bp, "Astrometric %.2f", tmp);
	}
	y = AROWY(URA_ROW-5);
	snprintf (dir, std::size(dir), "(%s Moon Positions, XYZ in Uranus radii) %d %d cstr\n",
								buf, ctrx,y);
	out.direct (dir);

	/* stats for each row */
	for (i = 0; i < U_NMOONS; i++) {
	    y = AROWY(URA_ROW-7-i);
	    x = 75;

	    if (i == 0) {
		sprintf (dir, "(Tag) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    if (md[i].tag) {
		n = sprintf (buf, "%-3s", md[i].tag);
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    } else
		n = 3;
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Name) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%-8s", md[i].full);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(E) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].evis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(S) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].svis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(P) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].pshad);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(T) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].trans);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( X +E) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].x);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Y +S) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].y);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Z +front) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].z);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   RA) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, radhr(md[i].ra), 2, 360000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   Dec) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, raddeg(md[i].dec), 3, 36000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Mag) %d %d lstr\n", x, AROWY(URA_ROW-6-i));
		out.direct (dir);
	    }
	    sprintf (buf, "%4.1f ", md[i].mag);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	}
}

void
pscap_marsmoons (PSOut &out, Now *np, const char *site)
{
	const char *zone;
	int ctrx = (int)(8.5*72/2);
	Obj *eop = db_basic (SUN);
	Obj *mop = db_basic (MARS);
	MoonData md[M_NMOONS];
	double msize;
	double tzmjd;
	char *bp, buf[256], buf2[32], dir[512];
	double polera, poledec;	/* not used here */
	int n, x, y, i;

	/* compute all info */
	sprintf (buf, "%s/auxil", getShareDir());
	bp = expand_home (buf);
        marsm_data (mjd, dir, eop, mop, &msize, &polera, &poledec, md);

	/* border */
	y = (int)AROWY(MAM_ROW+.5);
	sprintf (buf, "newpath 72 %d moveto 540 %d lineto stroke\n", y, y);
	out.direct (buf);

	/* title */
	y = AROWY(MAM_ROW-2);
	if (pref_get(PREF_ZONE) == PREF_UTCTZ) {
	    tzmjd = mjd;
	    zone = "UTC";
	} else {
	    tzmjd = mjd-tz/24;
	    zone = tznm;
	}
	fs_time (buf, mjd_hr(tzmjd));
	fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(tzmjd));
	snprintf (dir, std::size(dir),"(XEphem Mars View at %s %s %s, JD %13.5f) %d %d cstr\n",
					buf, buf2, zone, mjd+MJD0, ctrx, y);
	out.direct (dir);

	/* location if topocentric */
	if (pref_get(PREF_EQUATORIAL) == PREF_TOPO) {
	    char s;

	    bp = buf;
	    bp += sprintf (bp, "From ");

	    if (site)
		bp += sprintf (bp, "%s at ", PSOut::clean(site).c_str());

	    /* N.B. without the s= business the sign is printed wrong!! */

	    fs_sexa (buf2, raddeg(fabs(lat)), 3, 3600);
	    bp += sprintf (bp, "Latitude %s %c ", buf2, s=(lat<0 ? 'S' : 'N'));

	    fs_sexa (buf2, raddeg(fabs(lng)), 4, 3600);
	    bp += sprintf (bp, "Longitude %s %c", buf2, s=(lng<0 ? 'W' : 'E'));

	    snprintf (dir, std::size(dir), "(%s) %d %d cstr\n", buf, ctrx, AROWY(MAM_ROW-4));
	    out.direct (dir);
	}

	/* table heading */
	bp = buf;
	bp += sprintf (bp, "%s ", pref_get(PREF_EQUATORIAL) == PREF_TOPO ?
						"Topocentric" : "Geocentric");
	if (epoch == EOD)
	    bp += sprintf (bp, "Apparent EOD");
	else {
	    double tmp;
	    mjd_year (epoch, &tmp);
	    bp += sprintf (bp, "Astrometric %.2f", tmp);
	}
	y = AROWY(MAM_ROW-5);
	snprintf (dir, std::size(dir), "(%s Moon Positions, XYZ in Martian radii) %d %d cstr\n",
								buf, ctrx,y);
	out.direct (dir);

	/* stats for each row */
	for (i = 0; i < M_NMOONS; i++) {
	    y = AROWY(MAM_ROW-7-i);
	    x = 65;

	    if (i == 0) {
		sprintf (dir, "(Tag) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    if (md[i].tag) {
		n = sprintf (buf, "%-4s", md[i].tag);
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    } else
		n = 4;
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Name) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%-9s", md[i].full);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(E) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].evis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(S) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].svis);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(P) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].pshad);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(T) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%1.0f ", (double)md[i].trans);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( X +E) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].x);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Y +S) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].y);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "( Z +front) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    n = sprintf (buf, "%7.3f ", md[i].z);
	    if (i > 0) {
		snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
		out.direct (dir);
	    }
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   RA) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, radhr(md[i].ra), 2, 360000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(   Dec) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    fs_sexa (buf, raddeg(md[i].dec), 3, 36000);
	    n = 11;
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	    x += n*PRCW;

	    if (i == 0) {
		sprintf (dir, "(Mag) %d %d lstr\n", x, AROWY(MAM_ROW-6-i));
		out.direct (dir);
	    }
	    sprintf (buf, "%4.1f ", md[i].mag);
	    snprintf (dir, std::size(dir), "(%s) %d %d lstr\n", buf, x, y);
	    out.direct (dir);
	}
}

void
pscap_mars (PSOut &out, Now *np, const char *site, const MarsView &mv)
{
        char dir[128];
	char buf[128];
	int ctr = 306;  /* = 8.5*72/2 */
	int lx = 145, rx = 460;
	int y;

	/* caption */
	y = AROWY(13);
	(void) strcpy (buf, "XEphem Mars View");
	(void) sprintf (dir, "(%s) %d %d cstr", buf, ctr, y);
	out.direct (dir);

	y = AROWY(9);
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	(void) sprintf (dir, "(UTC Date:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	fs_dm_angle (buf, mv.slt);
	(void) sprintf (dir,"(%s Latitude:) %d %d rstr (%s) %d %d lstr\n",
			mv.fakepos ? "Center" : "Sub Earth", rx, y, buf, rx+10, y);
	out.direct (dir);

	y = AROWY(8);
	fs_time (buf, mjd_hr(mjd));
	(void) sprintf (dir, "(UTC Time:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	fs_dm_angle (buf, mv.cml);
	(void) sprintf (dir,"(%s Longitude:) %d %d rstr (%s) %d %d lstr\n",
			mv.fakepos ? "Center" : "Sub Earth", rx, y, buf, rx+10, y);
	out.direct (dir);

	/* add site/lat/long if topocentric */
	if (pref_get(PREF_EQUATORIAL) == PREF_TOPO) {

	    /* put site name under caption */
	    if (site) {
		y = AROWY(12);
		(void) sprintf (dir, "(%s) %d %d cstr\n",
	    				PSOut::clean(site).c_str(), ctr, y);
		out.direct (dir);
	    }

	    /* then add lat/long */
	    y = AROWY(10);

	    fs_sexa (buf, raddeg(fabs(lat)), 3, 3600);
	    (void) sprintf (dir, "(Latitude:) %d %d rstr (%s %c) %d %d lstr\n",
				    lx, y, buf, lat < 0 ? 'S' : 'N', lx+10, y);
	    out.direct (dir);

	    fs_sexa (buf, raddeg(fabs(lng)), 4, 3600);
	    (void) sprintf (dir,"(Longitude:) %d %d rstr (%s %c) %d %d lstr\n",
				    rx, y, buf, lng < 0 ? 'W' : 'E', rx+10, y);
	    out.direct (dir);
	}

	/* add seeing if > 0 */
	if (mv.seeing) {
	    y = AROWY(6);
	    (void) sprintf(dir,"(Simulated %.1f Arcsecond Seeing) %d %d cstr\n",
							mv.seeing/10.0, ctr, y);
	    out.direct (dir);
	}
}

/* sky: the sky background is on */
void
pscap_moon (PSOut &out, Now *np, const char *site, const MoonInfo &minfo, bool sky)
{
        char dir[128];
	char buf[128];
	int ctr = 306;  /* = 8.5*72/2 */
	int lx = 180, rx = 460;
	int y;

	/* caption */
	y = AROWY(13);
	if (sky)
	    (void) sprintf (buf, "XEphem %s Moon View",
		    pref_get(PREF_EQUATORIAL)==PREF_GEO ? "Geocentric"
							: "Topocentric");
	else
	    (void) strcpy (buf, "XEphem Moon View");
	(void) sprintf (dir, "(%s) %d %d cstr\n", buf, ctr, y);
	out.direct (dir);

	y = AROWY(9);
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	(void) sprintf (dir, "(UTC Date:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	fs_time (buf, mjd_hr(mjd));
	(void) sprintf (dir, "(UTC Time:) %d %d rstr (%s) %d %d lstr\n",
							rx, y, buf, rx+10, y);
	out.direct (dir);

	(void) sprintf (dir, "(%6.3f days old) %d %d cstr\n", minfo.age, ctr,y);
	out.direct (dir);

	y = AROWY(8);
	fs_dm_angle (buf, minfo.srlng);
	(void) sprintf (dir,"(Sunrise Longitude:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	fs_dm_angle (buf, minfo.sslat);
	(void) sprintf (dir,"(Subsolar Latitude:) %d %d rstr (%s) %d %d lstr\n",
							rx, y, buf, rx+10, y);
	out.direct (dir);

	y = AROWY(7);
	fs_dm_angle (buf, minfo.llat);
	(void) sprintf (dir,
			"(Libration in Latitude:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	fs_dm_angle (buf, minfo.llong);
	(void) sprintf (dir,
		    "(Libration in Longitude:) %d %d rstr (%s) %d %d lstr\n",
							rx, y, buf, rx+10, y);
	out.direct (dir);

	y = AROWY(6);
	fs_dm_angle (buf, minfo.limb);
	(void) sprintf (dir,
		    "(Limb Angle:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	fs_dm_angle (buf, minfo.limb);
	(void) sprintf (dir,
		    "(Limb Tilt Angle:) %d %d rstr (%6.3f) %d %d lstr\n",
						rx, y, minfo.tilt, rx+10, y);
	out.direct (dir);

	/* add site/lat/long if showing real stars and topocentric */
	if (sky && pref_get(PREF_EQUATORIAL) == PREF_TOPO) {

	    /* put site name under caption */
	    if (site) {
		y = AROWY(12);
		(void) sprintf (dir, "(%s) %d %d cstr\n",
	    				PSOut::clean(site).c_str(), ctr, y);
		out.direct (dir);
	    }

	    /* then add lat/long */
	    y = AROWY(10);

	    fs_sexa (buf, raddeg(fabs(lat)), 3, 3600);
	    (void) sprintf (dir, "(Latitude:) %d %d rstr (%s %c) %d %d lstr\n",
				    lx, y, buf, lat < 0 ? 'S' : 'N', lx+10, y);
	    out.direct (dir);

	    fs_sexa (buf, raddeg(fabs(lng)), 4, 3600);
	    (void) sprintf (dir,"(Longitude:) %d %d rstr (%s %c) %d %d lstr\n",
				    rx, y, buf, lng < 0 ? 'W' : 'E', rx+10, y);
	    out.direct (dir);
	}
}

void
pscap_night (PSOut &out, Now *np, const char *site)
{
        char dir[128];
	char buf[128];
	int ctr = 306;  /* = 8.5*72/2 */
	int lx = 145, rx = 460;
	int y;

	/* caption */
	y = AROWY(10);
	(void) strcpy (buf, "XEphem Night-at-a-Glance");
	(void) sprintf (dir, "(%s) %d %d cstr", buf, ctr, y);
	out.direct (dir);

	/* put site name under caption */
	if (site) {
	    y = AROWY(9);
	    (void) sprintf (dir, "(%s) %d %d cstr\n",
	    				PSOut::clean(site).c_str(), ctr, y);
	    out.direct (dir);
	}

	/* date and time on the left */
	y = AROWY(9);
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	(void) sprintf (dir, "(UTC Date:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	y = AROWY(8);
	fs_time (buf, mjd_hr(mjd));
	(void) sprintf (dir, "(UTC Time:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	/* lat/long on the right */
	y = AROWY(9);

	fs_sexa (buf, raddeg(fabs(lat)), 3, 3600);
	(void) sprintf (dir, "(Latitude:) %d %d rstr (%s %c) %d %d lstr\n",
				    rx, y, buf, lat < 0 ? 'S' : 'N', rx+10, y);
	out.direct (dir);

	y = AROWY(8);
	fs_sexa (buf, raddeg(fabs(lng)), 4, 3600);
	(void) sprintf (dir,"(Longitude:) %d %d rstr (%s %c) %d %d lstr\n",
				    rx, y, buf, lng < 0 ? 'W' : 'E', rx+10, y);
	out.direct (dir);
}

/* crn: Carrington number */
void
pscap_sun (PSOut &out, Now *np, double crn)
{
        char dir[128];
	char buf[128];
	int ctr = 306;  /* = 8.5*72/2 */
	int lx = ctr-5;
	int y;

	/* caption */
	y = AROWY(13);
	(void) strcpy (buf, "XEphem Solar View");
	(void) sprintf (dir, "(%s) %d %d cstr", buf, ctr, y);
	out.direct (dir);

	y = AROWY(9);
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	(void) sprintf (dir, "(UTC Date:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	y = AROWY(8);
	fs_time (buf, mjd_hr(mjd));
	(void) sprintf (dir, "(UTC Time:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);

	y = AROWY(7);
	sprintf (buf, "%.6f", crn);
	(void) sprintf (dir,"(Carrington number:) %d %d rstr (%s) %d %d lstr\n",
							lx, y, buf, lx+10, y);
	out.direct (dir);
}

/* elt, elng: the eye; trail: what the trails are, NULL none */
void
pscap_solsys (PSOut &out, Now *np, double elt, double elng, const TrState *trail)
{
	char dir[128];
	char buf[128];
	char *bp;
	int y;

	/* title, of sorts */

	y = AROWY(9);
	(void) sprintf (dir, "(XEphem Solar System View) 306 %d cstr\n", y);
	out.direct (dir);

	/* label trail interval, if any */
	if (trail) {
	    switch (trail->i) {
	    case TRI_5MIN: (void) strcpy (buf, "5 Minutes"); break;
	    case TRI_HOUR: (void) strcpy (buf, "1 Hour"); break;
	    case TRI_DAY:  (void) strcpy (buf, "1 Day"); break;
	    case TRI_WEEK: (void) strcpy (buf, "1 Week"); break;
	    case TRI_MONTH:(void) strcpy (buf, "1 Month"); break;
	    case TRI_YEAR: (void) strcpy (buf, "1 Year"); break;
	    case TRI_CUSTOM: (void) sprintf (buf, "%g Days", trail->customi);
	    								break;
	    default: printf ("Solsys trail->i = %d\n", trail->i); abort();
	    }

	    y = AROWY(8);
	    (void) sprintf (dir, "(Trail Interval is %s) 306 %d cstr\n", buf,y);
	    out.direct (dir);
	}

	/* left column */
	y = AROWY(7);
	fs_sexa (buf, raddeg(elt), 3, 60);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir,
		"(Heliocentric Latitude:) 204 %d rstr (%s) 214 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	y = AROWY(6);
	fs_sexa (buf, raddeg(elng), 4, 60);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir,
		"(Heliocentric Longtude:) 204 %d rstr (%s) 214 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	/* right column */
	y = AROWY(7);
	fs_time (buf, mjd_hr(mjd));
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(UTC Time:) 450 %d rstr (%s) 460 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	y = AROWY(6);
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(UTC Date:) 450 %d rstr (%s) 460 %d lstr\n",
								    y, bp, y);
	out.direct (dir);
}

void
pscap_sky (PSOut &out, Now *np, const char *site, const PSSky &sky)
{
	double alt = sky.alt, az = sky.az, ra = sky.ra, dec = sky.dec, fov = sky.fov;
	char dir[2048];
	char buf[256];
	char *bp;
	double tmp;
	int ctr = 306;	/* = 8.5*72/2 */
	int y;

 	/* separator */
 	y = (int)AROWY(14.5);
 	sprintf (buf, "newpath 108 %d moveto 504 %d lineto stroke\n", y, y);
 	out.direct (buf);
 
	/* if displaying an image, start with filename and object name */
	if (sky.image) {
	    if (!sky.imgfile.empty() || !sky.imgobj.empty()) {
		y = AROWY(15);
		(void) snprintf (dir, std::size(dir), "(%s %s) %d %d cstr", sky.imgfile.c_str(),
						sky.imgobj.c_str(), ctr, y);
		out.direct (dir);
	    }
	}


	/* caption */
	out.direct ("\n% Circumstances\n");
	y = AROWY(13);
	if (sky.aa) {
	    (void) strcpy (dir, "(XEphem Alt/Az Sky View");
	} else {
	    (void) sprintf (dir, "(XEphem %s %s RA/Dec Sky View",
		    pref_get (PREF_EQUATORIAL) == PREF_TOPO ? "Topocentric"
		    					    : "Geocentric",
					epoch == EOD ? "Apparent" : "Mean");
	}
	if (sky.trails) {
	    const char *wtz= pref_get(PREF_ZONE)==PREF_LOCALTZ ? "Local time" : "UTC";
	    (void) sprintf (dir+strlen(dir), " -- Trail Times are in %s", wtz);
	}
	(void) sprintf (dir+strlen(dir), ") %d %d cstr", ctr, y);
	out.direct (dir);

	if (site) {
	    y = AROWY(12);
	    (void) sprintf (dir, "(%s) %d %d cstr\n",
	    				PSOut::clean(site).c_str(), ctr, y);
	    out.direct (dir);
	}

	/* left column */

	y = AROWY(11);
	fs_sexa (buf, radhr(ra), 2, 36000);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) snprintf (dir, std::size(dir), "(Center RA:) 124 %d rstr (%s) 134 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	y = AROWY(10);
	fs_sexa (buf, raddeg(dec), 3, 3600);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) snprintf (dir, std::size(dir), "(Declination:) 124 %d rstr (%s) 134 %d lstr\n",
								y, bp, y);
	out.direct (dir);

	y = AROWY(9);
	if (epoch == EOD)
	    (void) strcpy (buf, "EOD");
	else {
	    mjd_year (epoch, &tmp);
	    (void) sprintf (buf, "%.2f", tmp);
	}
	(void) sprintf (dir, "(Epoch:) 124 %d rstr (%s) 134 %d lstr\n",y,buf,y);
	out.direct (dir);

	y = AROWY(8);
	fs_sexa (buf, raddeg(alt), 3, 3600);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(Altitude:) 124 %d rstr (%s) 134 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	y = AROWY(7);
	fs_sexa (buf, raddeg(az), 4, 3600);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(Azimuth:) 124 %d rstr (%s) 134 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	y = AROWY(6);
	fs_sexa (buf, raddeg(fov), 3, 60);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir,"(Field Width:) 124 %d rstr (%s) 134 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	/* right column */

	y = AROWY(11);
	(void) sprintf (dir,"(Julian Date:) 460 %d rstr (%13.5f) 470 %d lstr\n",
							    y, mjd+MJD0, y);
	out.direct (dir);

	y = AROWY(10);
	now_lst (np, &tmp);
	fs_time (buf, tmp);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void)sprintf(dir,"(Sidereal Time:) 460 %d rstr (%s) 470 %d lstr\n",
								    y, bp, y);
	out.direct (dir);

	y = AROWY(9);
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(UTC Date:) 460 %d rstr (%s) 470 %d lstr\n",
								    y, bp,y);
	out.direct (dir);

	y = AROWY(8);
	fs_time (buf, mjd_hr(mjd));
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(UTC Time:) 460 %d rstr (%s) 470 %d lstr\n",
								    y, bp,y);
	out.direct (dir);

	y = AROWY(7);
	fs_sexa (buf, raddeg(fabs(lat)), 3, 3600);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir, "(Latitude:) 460 %d rstr (%s %c) 470 %d lstr\n",
						y, bp, lat < 0 ? 'S' : 'N', y);
	out.direct (dir);

	y = AROWY(6);
	fs_sexa (buf, raddeg(fabs(lng)), 4, 3600);
	for (bp = buf; *bp == ' '; bp++) continue;
	(void) sprintf (dir,"(Longitude:) 460 %d rstr (%s %c) 470 %d lstr\n",
						y, bp, lng < 0 ? 'W' : 'E', y);
	out.direct (dir);

	/* center column */

	/* show basic directions unless compass on or pole is visible */
	if (!sky.compass && sky.altdec - sky.vfov/2 > -PI/2
					    && sky.altdec + sky.vfov/2 < PI/2) {
	    y = AROWY(10);
	    if (sky.aa)
		(void) sprintf (dir, "(Zenith is %s - CW is %s) %d %d cstr\n",
						sky.fliptb ? "down" : "up",
						sky.fliplr ? "left" : "right",
									ctr, y);
	    else
		(void) sprintf (dir, "(North is %s - West is %s) %d %d cstr\n",
						sky.fliptb ? "down" : "up",
						sky.fliplr ? "left" : "right",
									ctr, y);
	    out.direct (dir);
	}

	if (sky.grid) {
	    const char *hval = sky.hgrid.c_str(), *vval = sky.vgrid.c_str();
	    const char *nam1, *val1;
	    const char *nam2, *val2;


	    if (sky.aagrid) {
		nam1 = "Alt";
		nam2 = "Az";
		val1 = vval;
		val2 = hval;
	    } else {
		nam1 = "RA";
		nam2 = "Dec";
		val1 = hval;
		val2 = vval;
	    }

	    y = AROWY(9);
	    (void) sprintf (dir, "(Grid Steps:) %d %d cstr\n", ctr, y);
	    out.direct (dir);

	    y = AROWY(8);
	    (void) sprintf (dir,"(%s: %s) %d %d cstr\n", nam1, val1, ctr, y);
	    out.direct (dir);

	    y = AROWY(7);
	    (void) sprintf (dir,"(%s: %s) %d %d cstr\n", nam2, val2, ctr, y);
	    out.direct (dir);

	}

	if (sky.neyep > 0) {
	    char wbuf[32], *wbp, hbuf[32], *hbp;
	    const char *sz;

	    fs_sexa (wbuf, raddeg(sky.eyepw), 3, 60);
	    for (wbp = wbuf; *wbp == ' '; wbp++) continue;
	    fs_sexa (hbuf, raddeg(sky.eyeph), 3, 60);
	    for (hbp = hbuf; *hbp == ' '; hbp++) continue;

	    y = AROWY(6);
	    sz = sky.neyep > 1 ? "Largest " : "";
	    if (sky.eyepw == sky.eyeph)
		(void) sprintf (dir, "(%sEyepiece: %s) %d %d cstr\n", sz,
								wbp, ctr, y);
	    else
		(void) sprintf (dir, "(%sEyepiece: %s x %s) %d %d cstr\n",
							sz, wbp, hbp, ctr, y);
	    out.direct (dir);
	}
}

void
pscap_earth (PSOut &out, Now *np, const char *site, const PSEarth &earth)
{
	int unitspref = pref_get (PREF_UNITS);
	char buf[32], buf2[32];
	char dir[128];
	int hdr;
	int r, y;

	/* scroll up by number of favs to show */
	r = 11 + (int)earth.objs.size();

	/* title */
	y = AROWY(r);
	(void) sprintf (dir, "(XEphem %s Earth View) 306 %d cstr\n",
		earth.view, y);
	out.direct (dir);

	/* date, time, jd */
	y = AROWY(r -= 2);
	fs_time (buf, mjd_hr(mjd));
	fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	(void) sprintf (dir, "(UTC:) 144 %d rstr (%s  %s) 154 %d lstr\n",
							    y, buf, buf2, y);
	out.direct (dir);
	(void) sprintf (dir,"(JD:) 410 %d rstr (%13.5f) 420 %d lstr\n", y,
								mjd+MJD0, y);
	out.direct (dir);

	/* map center, subsolar loc */
	y = AROWY(--r);
	earth_ll (out, "Map Center", earth.lt, earth.lg, 144, y);
	earth_ll (out, "SubSolar", earth.sslat, earth.sslong, 410, y);

	/* marker, if on */
	if (earth.marker) {
	    
	    y = AROWY(--r);
	    earth_ll (out, "Reference", lat, lng, 144, y);
	    if (site) {
		sprintf (dir,"(, %s) show\n", PSOut::clean(site).c_str());
		out.direct (dir);
	    }
	}

	/* info about Targets that are shown */
	hdr = 0;
	r--;
	for (const PSEarthObj &o : earth.objs) {
	    {
		const Obj *op = o.op;

		y = AROWY(--r);

		if (!hdr) {
		    int yup = AROWY(r+1);

		    sprintf (dir, "(SubLat/Long) 200 %d cstr\n", y);
		    out.direct (dir);
		    sprintf (dir, "(Sun) 285 %d cstr\n", y);
		    out.direct (dir);
		    sprintf (dir, "(Ref Alt/Az) 360 %d cstr\n", y);
		    out.direct (dir);

		    sprintf (dir, "(Alt) 418 %d cstr (%s) 418 %d cstr\n", yup,
				unitspref == PREF_ENGLISH ? "mi" : "km", y);
		    out.direct (dir);
		    sprintf (dir, "(Range) 450 %d cstr (%s) 450 %d cstr\n", yup,
				unitspref == PREF_ENGLISH ? "mi" : "km", y);
		    out.direct (dir);
		    sprintf (dir, "(Range') 488 %d cstr (%s) 488 %d cstr\n",yup,
				unitspref == PREF_ENGLISH ? "f/s" : "m/s", y);
		    out.direct (dir);
		    sprintf (dir, "(Age) 525 %d cstr (days) 525 %d cstr\n",
									yup, y);
		    out.direct (dir);
		    hdr = 1;

		    y = AROWY(--r);
		}

		earth_ll (out, op->o_name, o.sublat, o.sublng, 144, y);

		sprintf (dir, "(%s) 280 %d lstr\n", op->o_type == EARTHSAT
			    ? (op->s_eclipsed ? " N" : " Y")
			    : "", y);
		out.direct (dir);

		fs_sexa (buf, raddeg(op->s_alt), 3, 3600);
		fs_sexa (buf2, raddeg(op->s_az), 4, 3600);
		sprintf (dir, "(%s %s) 395 %d rstr\n", buf, buf2, y);
		out.direct (dir);

		if (op->o_type == EARTHSAT) {
		    double tmp;

		    if (unitspref == PREF_ENGLISH)
			tmp = op->s_elev*FTPM/5280.0;
		    else
			tmp = op->s_elev/1000.0;
		    sprintf (dir, "( %5.0f) 425 %d rstr\n", tmp, y);
		    out.direct (dir);

		    if (unitspref == PREF_ENGLISH)
			tmp = op->s_range*FTPM/5280.0;
		    else
			tmp = op->s_range/1000.0;
		    sprintf (dir, "( %5.0f) 462 %d rstr\n", tmp, y);
		    out.direct (dir);

		    if (unitspref == PREF_ENGLISH)
			tmp = op->s_rangev*FTPM;
		    else
			tmp = op->s_rangev;
		    sprintf (dir, "( %5.0f) 500 %d rstr\n", tmp, y);
		    out.direct (dir);

		    tmp = mjd - op->es_epoch;
		    sprintf (dir, "( %5.2f) 535 %d rstr\n", tmp, y);
		    out.direct (dir);
		}
	    }
	}
}

void
pscap_binary (PSOut &out, const char *text)
{
	char buf[1024];
	const char *nlp, *t0;
	int r = 70;

	out.direct ("/Courier findfont 8 scalefont setfont\n");
	for (t0 = text; (nlp = strchr (t0, '\n')) != NULL; t0 = nlp+1) {
	    snprintf (buf, sizeof(buf), "(%.*s) 350 %d lstr\n", (int)(nlp - t0), t0, AROWY(r--));
	    out.direct (buf);
	}
	out.direct ("/Helvetica findfont 8 scalefont setfont\n");
}
