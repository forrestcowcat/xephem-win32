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
/* telescope.cpp: see telescope.h.  [patched] 68, requested by Forrest Cowcat.  From
 * GUI/xephem/scope.cpp and skyfifos.cpp; the functions' names are given.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "telescope.h"		/* net.h before astro.h */

#include "host.h"
#include "skyview.h"
#include "xedata.h"

using std::string;

/* getINDIprop: Device.Property.Element */
static bool
split (const string &s, string &dev, string &prop, string &ele)
{
	size_t a = s.find ('.'), b = a == string::npos ? a : s.find ('.', a+1);
	if (b != string::npos) {
	    size_t e = s.find_first_not_of (" \t", b+1);
	    dev = s.substr (0, a);
	    prop = s.substr (a+1, b-a-1);
	    ele = e == string::npos ? "" : s.substr (e, s.find_first_of (" \t", e) - e);
	}
	if (b == string::npos || dev.empty() || prop.empty() || ele.empty()) {
	    host_msg (1, "%s:\nINDI format must be dev.prop.element", s.c_str());
	    return (false);
	}
	return (true);
}

/* getINDIele: of one or two rows; false when host_msg told why */
bool
Telescope::names (const char *row1, const char *row2, string &dev, string &prop, std::vector<string> &ele)
{
	string e, d2, p2, e2;

	if (!split (field (row1).value, dev, prop, e) || (row2 && !split (field (row2).value, d2, p2, e2)))
	    return (false);
	ele = {e};
	if (row2) {
	    /* if two then must be the same */
	    if (dev != d2 || prop != p2) {
		host_msg (1, "Properties %s.%s and %s.%s must match to be atomic", dev.c_str(), prop.c_str(),
									d2.c_str(), p2.c_str());
		return (false);
	    }
	    ele.push_back (e2);
	}
	return (true);
}

/* toINDIValue */
double
Telescope::toINDI (double v, const char *row) const
{
	TelField f = field (row);
	return ((v - atod (f.offset.c_str()))/atod (f.slope.c_str()));
}

/* fromINDIValue */
double
Telescope::fromINDI (double v, const char *row) const
{
	TelField f = field (row);
	return (v*atod (f.slope.c_str()) + atod (f.offset.c_str()));
}

/* jd_cb */
void
Telescope::sendJD ()
{
	string dev, prop, why;
	std::vector<string> ele;
	Now now;

	if (!names ("JD", NULL, dev, prop, ele))
	    return;
	time_fromsys (&now);
	if (indi.setN (dev, prop, ele, {toINDI (now.n_mjd, "JD")}, why) < 0)
	    host_msg (1, "%s", why.c_str());
}

/* posixtm_cb */
void
Telescope::sendPosix ()
{
	string dev, prop, why;
	std::vector<string> ele;
	char buf[64];
	int mm, yy, d, h, m;
	double dd, dh, dm, ds;
	Now now;

	if (!names ("POSIXTM", NULL, dev, prop, ele))
	    return;
	time_fromsys (&now);
	for (int i = 0; i < 2; i++) {
	    mjd_cal (now.n_mjd, &mm, &dd, &yy);
	    d = (int)dd;
	    dh = (dd - d)*24.;
	    h = (int)dh;
	    dm = (dh - h)*60.;
	    m = (int)dm;
	    ds = (dm - m)*60.;
	    if (ds < 59.5)
		break;
	    now.n_mjd += .6/86400.;	/* round up ([patched] BUGFIXES 60: h went to 24, date stayed) */
	}
	snprintf (buf, sizeof(buf), "%4d-%02d-%02dT%02d:%02d:%02d", yy, mm, d, h, m, (int)ds);
	if (indi.setT (dev, prop, ele, {buf}, why) < 0)
	    host_msg (1, "%s", why.c_str());
}

/* ll_cb */
void
Telescope::sendPlace (const Now *np)
{
	string dev, prop, why;
	std::vector<string> ele;

	if (names ("Latitude", "Longitude", dev, prop, ele) && indi.setN (dev, prop, ele,
			{toINDI (np->n_lat, "Latitude"), toINDI (np->n_lng, "Longitude")}, why) < 0)
	    host_msg (1, "%s", why.c_str());
}

/* wx_cb */
bool
Telescope::getWeather (Now *np)
{
	string dev, prop;
	std::vector<string> ele;

	if (!names ("Temperature", "Pressure", dev, prop, ele))
	    return (false);
	INumberVectorProperty *p = indi.getN (dev, prop);
	if (!p)
	    return (false);
	INumber *n[2];
	for (int i = 0; i < 2; i++) {
	    n[i] = indi_find (p, ele[(size_t)i]);
	    if (!n[i]) {
		host_msg (1, "INDI: %s.%s.%s not found", dev.c_str(), prop.c_str(), ele[(size_t)i].c_str());
		return (false);
	    }
	}
	np->n_temp = fromINDI (n[0]->value, "Temperature");
	np->n_pressure = fromINDI (n[1]->value, "Pressure");
	return (true);
}

/* sc_goto */
void
Telescope::point (Now *np, const Obj *op)
{
	string dev, prop, why;
	std::vector<string> ele;

	/* send as edb if on */
	if (on ("EnableEDB")) {
	    char buf[1024];
	    Obj o = *op;
	    db_write_line (&o, buf);
	    if (names ("EDB", NULL, dev, prop, ele) && indi.setT (dev, prop, ele, {buf}, why) < 0) {
		host_msg (1, "%s", why.c_str());
		off ("EnableEDB");
	    }
	}

	/* send as INDI if on */
	if (on ("EnableRADec")) {
	    bool eod = on ("TelEOD");
	    double ra, dec;

	    if (op->o_type == FIXED && (np->n_epoch != EOD || op->f_epoch == (float)np->n_mjd)) {
		/* convert op to desired telescope's coords */
		ra = op->f_RA;
		dec = op->f_dec;
		if (eod) {
		    /* telescope wants apparent @ EOD */
		    if (np->n_epoch != EOD)
			as_ap (np, op->f_epoch, &ra, &dec);
		    /* else op is already apparent */
		} else {
		    /* telescope wants astrometric @ 2000 */
		    if (np->n_epoch == EOD)
			ap_as (np, J2000, &ra, &dec);
		    else
			precess (op->f_epoch, J2000, &ra, &dec);
		}
	    } else {
		/* [patched] BUGFIXES 60: f_RA and f_dec are of FIXED objects only and of their own epoch */
		Now n = *np;
		Obj o = *op;
		n.n_epoch = eod ? EOD : J2000;
		(void) obj_cir (&n, &o);
		ra = o.s_ra;
		dec = o.s_dec;
	    }

	    /* send INDI ra/dec elements, scaled to INDI coords */
	    if (!names ("GotoRA", "GotoDec", dev, prop, ele)) {
		off ("EnableRADec");
		return;
	    }
	    if (indi.setN (dev, prop, ele, {toINDI (ra, "GotoRA"), toINDI (dec, "GotoDec")}, why) < 0) {
		host_msg (1, "%s", why.c_str());
		off ("EnableRADec");		/* [patched] BUGFIXES 60: turned EnableEDB off */
	    }
	}
}

/* find the sky fields of an astrometric place */
static void
place (Now *np, double ra, double dec, double epoch_, Obj *op)
{
	memset (static_cast<void *>(op), 0, sizeof(*op));
	op->o_type = FIXED;
	op->f_RA = (float)ra;
	op->f_dec = (float)dec;
	op->f_epoch = (float)epoch_;
	(void) obj_cir (np, op);
}

/* marker_tcb */
int
Telescope::marker (Now *np, Obj *op)
{
	string dev, prop;
	std::vector<string> ele;

	/* if connected, get names of ra/dec properties */
	if (!indi.connected())
	    return (0);
	if (!names ("SkyRA", "SkyDec", dev, prop, ele))
	    return (-1);

	/* get the live vector, ok if not available yet */
	INumberVectorProperty *p = indi.getN (dev, prop);
	if (!p)
	    return (0);
	INumber *n[2];
	for (int i = 0; i < 2; i++) {
	    n[i] = indi_find (p, ele[(size_t)i]);
	    if (!n[i]) {
		host_msg (1, "INDI: %s.%s.%s not found", dev.c_str(), prop.c_str(), ele[(size_t)i].c_str());
		return (-1);
	    }
	}

	/* get telescope's coords, convert to astrometric J2000 */
	double ra = fromINDI (n[0]->value, "SkyRA"), dec = fromINDI (n[1]->value, "SkyDec");
	if (on ("TelEOD"))
	    ap_as (np, J2000, &ra, &dec);
	place (np, ra, dec, J2000, op);
	return (1);
}

/* ififo_cb */
bool
tel_fifo_in (Now *np, const char *line, Obj *op)
{
	double ra, dec, a, z;

	if (sscanf (line, "RA:%lf Dec:%lf", &ra, &dec) == 2) {
	    place (np, ra, dec, J2000, op);
	    return (true);
	}
	if (sscanf (line, "Alt:%lf Az:%lf", &a, &z) == 2) {
	    svv_other (np, a, z, 1, &dec, &ra);
	    place (np, ra, dec, np->n_epoch == EOD ? np->n_mjd : np->n_epoch, op);
	    return (true);
	}
	return (false);
}

/* sfifo_sendout */
string
tel_fifo_out (Obj *op)
{
	char buf[1024];
	db_write_line (op, buf);
	return (string (buf) + "\n");
}
