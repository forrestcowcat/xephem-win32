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
/* datatable.cpp: see datatable.h.  [patched] 19, requested by Forrest Cowcat. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "xedata.h"
#include "datatable.h"

static void dt_showtim (Now *np, DtCell &o, double t);
static void dt_rs_hrsup (Now *np, Obj *op, DtCell &o, RiseSet *rp);
static void dt_constellation (Now *np, Obj *op, DtCell &o);

void
dt_format (Now * np, Obj * op, RiseSet * rp, int c, Obj * sepop, DtCell & o)
{
	static char me[] = "dt_format()";
	double tmp;

	if (op->o_flags & NOCIRCUM) {
	    dc_string (o, "no circ");
	    return;
	}

	switch (c) {
	case CONSTEL_ID:
	    dt_constellation (np, op, o);
	    break;
	case RA_ID:
	    dc_ra (o, op->s_ra);
	    break;
	case HA_ID:
	    radec2ha (np, op->s_ra, op->s_dec, &tmp);
	    tmp = radhr (tmp);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		dc_sexa (o, tmp, 3, 600);
	    else
		dc_sexa (o, tmp, 3, 360000);
	    break;
	case GHA_ID: {
	    gha (np, op, &tmp);
	    tmp = radhr (tmp);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		dc_sexa (o, tmp, 3, 600);
	    else
		dc_sexa (o, tmp, 3, 360000);
	    }
	    break;
	case DEC_ID:
	    dc_prdec (o, op->s_dec);
	    break;
	case AZ_ID:
	    dc_pangle (o, op->s_az);
	    break;
	case ALT_ID:
	    dc_pangle (o, op->s_alt);
	    break;
	case ZEN_ID:
	    dc_pangle (o, PI/2 - op->s_alt);
	    break;
	case Z_ID: /* airmass */
	    airmass (op->s_alt, &tmp);
	    dc_double (o, "%7.4f", tmp);
	    break;
	case PA_ID: /* parallactic angle */
	    radec2ha (np, op->s_ra, op->s_dec, &tmp);
	    dc_double (o, "%7.2f", raddeg(parallacticLHD (lat, tmp, op->s_dec)));
	    break;
	case JD_ID: /* julian date */
	    dc_double (o, "%13.5f", mjd+MJD0);
	    break;
	case HJD_ID: /* heliocentric julian date */
	    if (epoch != J2000) {
		double ra = op->s_ra;
		double dec = op->s_dec;
		if (epoch == EOD)
		    ap_as (np, J2000, &ra, &dec);
		else
		    precess (epoch, J2000, &ra, &dec);
		heliocorr (mjd+MJD0, ra, dec, &tmp);
	    } else
		heliocorr (mjd+MJD0, op->s_ra, op->s_dec, &tmp);
	    dc_double (o, "%13.5f", mjd+MJD0 - tmp);
	    break;
	case PMRA_ID: {	/* proper motion in RA on sky */
	    /* solsys as/hr, esat deg/min, else mas/yr */
	    int isss = is_ssobj(op);
	    int ises = is_type(op,EARTHSATM);
	    if (isss || ises) {
		Now n2 = *np;
		Obj o2 = *op;
		n2.n_mjd += isss ? 1./24. : 1./14400.;
		obj_cir (&n2, &o2);
		dc_double (o, "%8.4g", cos((double)op->s_dec) * raddeg(o2.s_ra - op->s_ra) *
						(isss ? 3600.0 : 10.0));
	    } else {
		dc_double (o, "%8.4g", cos((double)op->s_dec) * raddeg(op->f_pmRA)*3600000.*365.25);
	    }
	    }
	    break;
	case PMDEC_ID: { /* proper motion in Dec */
	    /* solsys as/hr, esat deg/min, else mas/yr */
	    int isss = is_ssobj(op);
	    int ises = is_type(op,EARTHSATM);
	    if (isss || ises) {
		Now n2 = *np;
		Obj o2 = *op;
		n2.n_mjd += isss ? 1./24. : 1./14400.;
		obj_cir (&n2, &o2);
		dc_double (o, "%8.4g", raddeg(o2.s_dec - op->s_dec) *
						(isss ? 3600.0 : 10.0));
	    } else {
		dc_double (o, "%8.4g", raddeg(op->f_pmdec)*3600000.*365.25);
	    }
	    }
	    break;
	case SPECT_ID:
	    if (is_type (op,FIXEDM) && op->f_class != 'G' && op->f_spect[0]) {
		char buf[10];
		sprintf (buf, " %2.2s  ", op->f_spect);
		dc_string (o, buf);
	    } else {
		char buf[10];
		sprintf (buf, "     ");
		dc_string (o, buf);
	    }
	    break;
	case HLONG_ID:
	    if (is_ssobj(op))
		dc_pangle (o, op->s_hlong);
	    else {
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_string (o, "      ");
		else
		    dc_string (o, "         ");
	    }
	    break;
	case HLAT_ID:
	    if (is_ssobj(op))
		dc_pangle (o, op->s_hlat);
	    else {
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_string (o, "      ");
		else
		    dc_string (o, "         ");
	    }
	    break;
	case GLONG_ID: {
	    double glat, glng, asra = op->s_ra, asdec = op->s_dec;
	    double e = epoch == EOD ? mjd : epoch;
	    if (epoch == EOD)
		ap_as (np, mjd, &asra, &asdec);
	    eq_gal (e, asra, asdec, &glat, &glng);
	    dc_pangle (o, glng);
	    }
	    break;
	case GLAT_ID: {
	    double glat, glng, asra = op->s_ra, asdec = op->s_dec;
	    double e = epoch == EOD ? mjd : epoch;
	    if (epoch == EOD)
		ap_as (np, mjd, &asra, &asdec);
	    eq_gal (e, asra, asdec, &glat, &glng);
	    dc_pangle (o, glat);
	    }
	    break;
	case ECLONG_ID: {
	    double eclat, eclng, asra = op->s_ra, asdec = op->s_dec;
	    double e = epoch == EOD ? mjd : epoch;
	    eq_ecl (e, asra, asdec, &eclat, &eclng);
	    dc_pangle (o, eclng);
	    }
	    break;
	case ECLAT_ID: {
	    double eclat, eclng, asra = op->s_ra, asdec = op->s_dec;
	    double e = epoch == EOD ? mjd : epoch;
	    eq_ecl (e, asra, asdec, &eclat, &eclng);
	    dc_pangle (o, eclat);
	    }
	    break;
	case EDST_ID:
	    if (is_planet(op, MOON)) {
		tmp = op->s_edist;
		if (pref_get(PREF_UNITS) == PREF_ENGLISH) {
		    /* s_edist is stored in au, want miles */
		    tmp *= MAU*FTPM/5280.0;
		} else {
		    /* s_edist is stored in au, want km */
		    tmp *= MAU/1000.0;
		}
		dc_double (o, "%6.0f", tmp);
	    } else if (is_ssobj(op)) {
		/* show distance in au */
		dc_double (o, op->s_edist >= 9.99995 ? "%6.3f" : "%6.4f",
								op->s_edist);
	    } else
		dc_string (o, "      ");
	    break;
	case ELGHT_ID:
	    if (is_planet(op,MOON)) {
	        double m = op->s_edist*LTAU;	/* seconds */
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_double (o, "%5.3f", m);
		else
		    dc_double (o, "%8.5f", m);	/* 8.6 is ridiculous */
	    } else if (is_ssobj(op)) {
	        double m = (op->s_edist*LTAU)/3600.0;	/* hours */
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_mtime (o, m);	/* hh:mm */
		else
		    dc_time (o, m);	/* hh:mm:ss */
	    } else {
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_string (o, "     ");
		else
		    dc_string (o, "        ");
	    }
	    break;
	case SDST_ID:
	    if (is_ssobj(op) && !is_planet(op, SUN))
		dc_double (o, op->s_sdist >= 9.99995 ? "%6.3f" : "%6.4f",
								op->s_sdist);
	    else
		dc_string (o, "      ");
	    break;
	case SLGHT_ID:
	    if (is_ssobj(op) && !is_planet(op, SUN)) {
	        double m = (op->s_sdist*LTAU)/3600.0;	/* hours */
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_mtime (o, m);	/* hh:mm */
		else
		    dc_time (o, m);	/* hh:mm:ss */
	    } else {
		if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		    dc_string (o, "     ");
		else
		    dc_string (o, "        ");
	    }
	    break;
	case ELONG_ID:
	    if (op->o_type != EARTHSAT)
		dc_double (o, "%6.1f", op->s_elong);
	    else
		dc_string (o, "      ");
	    break;
	case URANOM_ID:
	    dc_string (o, um_atlas(op->s_ra, op->s_dec));
	    break;
	case URAN2K_ID:
	    dc_string (o, u2k_atlas(op->s_ra, op->s_dec));
	    break;
	case MILLSA_ID:
	    dc_string (o, msa_atlas(op->s_ra, op->s_dec));
	    break;
	case SIZE_ID:
	    if (op->o_type != EARTHSAT) {
		if (op->s_size < 999.5)
		    dc_double (o, "%5.1f", op->s_size);
		else
		    dc_double (o, "%5.0f", op->s_size);
	    } else
		dc_string (o, "     ");
	    break;
	case VMAG_ID:
	    if (op->o_type != EARTHSAT) {
	        double m = get_mag(op);
	        dc_double (o, m <= -9.95 ? "%4.0f" : "%4.1f", m);
	    } else
		dc_string (o, "    ");
	    break;
	case PHS_ID:
	    if (is_ssobj(op))
		dc_double (o, " %3.0f ", op->s_phase);
	    else
		dc_string (o, "     ");
	    break;

	case RSTIME_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, "Error");
	    else if (rp->rs_flags & RS_CIRCUMPOLAR)
		dc_string (o, "CirPl");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, "NvrUp");
	    else if (rp->rs_flags & RS_NORISE)
		dc_string (o, "NoRis");
	    else
		dt_showtim (np, o, rp->rs_risetm);	/* 5 chars wide */
	    break;

	case RSAZ_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, " Error");
	    else if (rp->rs_flags & RS_CIRCUMPOLAR)
		dc_string (o, "CirPol");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, " NvrUp");
	    else if (rp->rs_flags & RS_NORISE)
		dc_string (o, "NoRise");
	    else
		dc_dm_angle (o, rp->rs_riseaz);	/* 6 chars wide */
	    break;

	case SETTIME_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, "Error");
	    else if (rp->rs_flags & RS_CIRCUMPOLAR)
		dc_string (o, "CirPl");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, "NvrUp");
	    else if (rp->rs_flags & RS_NOSET)
		dc_string (o, "NoSet");
	    else
		dt_showtim (np, o, rp->rs_settm);	/* 5 chars wide */
	    break;

	case SETAZ_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, " Error");
	    else if (rp->rs_flags & RS_CIRCUMPOLAR)
		dc_string (o, "CirPol");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, " NvrUp");
	    else if (rp->rs_flags & RS_NOSET)
		dc_string (o, " NoSet");
	    else
		dc_dm_angle (o, rp->rs_setaz);	/* 6 chars wide */
	    break;

	case TRTIME_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, "Error");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, "NvrUp");
	    else if (rp->rs_flags & RS_NOTRANS)
		dc_string (o, "NoTrn");
	    else
		dt_showtim (np, o, rp->rs_trantm);	/* 5 chars wide */
	    break;

	case TRALT_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, " Error");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, " NvrUp");
	    else if (rp->rs_flags & RS_NOTRANS)
		dc_string (o, "NoTran");
	    else {
		dc_dm_angle (o, rp->rs_tranalt);	/* 6 chars wide */
	    }
	    break;

	case TRAZ_ID:
	    if (rp->rs_flags & RS_ERROR)
		dc_string (o, " Error");
	    else if (rp->rs_flags & RS_NEVERUP)
		dc_string (o, " NvrUp");
	    else if (rp->rs_flags & RS_NOTRANS)
		dc_string (o, "NoTran");
	    else {
		dc_dm_angle (o, rp->rs_tranaz);	/* 6 chars wide */
	    }
	    break;

	case HRSUP_ID:
	    dt_rs_hrsup (np, op, o, rp);
	    break;

	case SEP_ID:
	    db_update(sepop);
	    dm_separation (op, sepop, &tmp);
	    dc_pangle (o, tmp);
	    break;

	default:
	    printf ("Bug! %s: bogus column id %d\n", me, c);
	    abort();
	}
}

/* display the rise/set/transit mjd time t as hours in widget w.
 * convert tm to local time if tzpref && PREF_ZONE == PREF_LOCALTZ.
 */
static void
dt_showtim (Now * np, DtCell & o, double t)
{
	if (pref_get(PREF_ZONE) == PREF_LOCALTZ)
	    t -= tz/24.0;

	dc_mtime (o, mjd_hr(t));			/* 5 chars: "hh:mm" */
}

/* display the total hours this object has been up.
 * N.B. insure string length is always 5 chars wide.
 * N.B. Earth satellites are up from rise to set, period, and either or both
 *   of these may be tomorrow if they are later than the current time because
 *   we scan for earth sat rise/set events up to 24 hours in the future
 *   regardless of whether it crosses over into tomorrow. Also, since we can't
 *   assume a nominal diurnal period who's to say how much it's up if all we
 *   have is a rise time that is later than a set time,
 */
/* ARGSUSED */
static void
dt_rs_hrsup (Now * np, Obj * op, DtCell & o, RiseSet * rp)
{
	double r, s, up;

	/* first some special cases */
	if (rp->rs_flags & RS_ERROR) {
	    dc_string (o, "Error ");
	    return;
	}
	if (rp->rs_flags & RS_CIRCUMPOLAR) {
	    dc_double (o, "%3.0f:00", 24.0); /* f_mtime() changes to 00:00 */
	    return;
	}
	if (rp->rs_flags & RS_NEVERUP) {
	    dc_mtime (o, 0.0);
	    return;
	}
	if (rp->rs_flags & (RS_NORISE|RS_NOSET)) {
	    dc_string (o, "      ");
	    return;
	}

	r = rp->rs_risetm;
	s = rp->rs_settm;
	up = s - r;
	 
	if (up < 0) {
	    /* we assume diurnal motion except for fast satellites */
	    if (op->o_type == EARTHSAT && op->es_n > FAST_SAT_RPD) {
		dc_string (o, "      ");
		return;
	    }
	    up += 1.0;
	}

	dc_mtime (o, up*24.0);			/* 5 chars: "hh:mm" */
}

static void
dt_constellation (Now * np, Obj * op, DtCell & o)
{
	char nm[10];
	const char *name;
	int id;

        id = cns_pick (op->s_ra, op->s_dec, epoch == EOD ? mjd : epoch);
	name = cns_name (id);
	(void) sprintf (nm, "%.3s", name);
	dc_string (o, nm);
}

/* compute the separation between the two sky locations */
void
dm_separation (Obj * p, Obj * q, double * sp)
{
	double csep;

	solve_sphere (p->s_ra - q->s_ra, PI/2 - p->s_dec, sin((double)q->s_dec),
						    cos((double)q->s_dec), &csep, NULL);
	*sp = acos(csep);
}
