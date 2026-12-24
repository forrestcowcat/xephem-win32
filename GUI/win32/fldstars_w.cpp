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
/* fldstars_w.cpp: see fldstars_w.h.  56, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>

#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "fldstars_w.h"
#include "viewres_w.h"

#define	FOVLIM		degrad(30.0)	/* max fov we'll fetch */

namespace {

/* the resources of each catalog's toggle and text, and where it is when that is empty (defaultTextFN) */
struct CatRes { const char *on, *where, *def; } catres[FSSetup::NCAT] = {
    {"GSCCD", "GSCCDDirectory", "/mnt/cdrom"},
    {"GSCCache", "GSCCacheDirectory", "@catalogs/gsc"},
    {"GSC23Net", "GSC23URL", "http://gsss.stsci.edu/webservices/vo/ConeSearch.aspx"},
    {"GSC22", "GSC22Dir", "@catalogs/GSC2201"},
    {"USNO", "USNODirectory", "@catalogs/usno"},
    {"PPM", "PPMFilename", "@catalogs/ppm.xe2"},
    {"Tycho", "TychoFilename", "@catalogs/hiptyc2.xe2"},
    {"UCAC", "UCACDirectory", "@catalogs/UCAC"},
};

/* the settings in use: from the resources and tested when first asked for (fs_create) */
FSSetup &
setup (void)
{
	static FSSetup s;
	static bool first = true;

	if (first) {
	    first = false;		/* testing may show a message, and draw */
	    for (int i = 0; i < FSSetup::NCAT; i++) {
		s.on[i] = vr_flag ({"FieldStars", catres[i].on, "set"});
		s.where[i] = vr_res ({"FieldStars", catres[i].where, "value"});
		if (s.where[i].empty()) {
		    const char *d = catres[i].def;
		    s.where[i] = d[0] == '@' ? std::string (getShareDir()) + "/" + (d + 1) : std::string (d);
		}
	    }
	    s.nodup = vr_flag ({"FieldStars", "NoDups", "set"});
	    s.sep = vr_res ({"FieldStars", "DupSep", "value"});
	    s.mag = vr_res ({"FieldStars", "DupMag", "value"});
	    /* enforce and tie together as 1-of-3 pair */
	    if (s.on[FSSetup::PPM] + s.on[FSSetup::TYCHO] + s.on[FSSetup::UCAC] > 1) {
		host_msg (0, "Only one PM catalog -- using Tycho");
		s.on[FSSetup::PPM] = s.on[FSSetup::UCAC] = false;
		s.on[FSSetup::TYCHO] = true;
	    }
	    FSSetup want = s;
	    (void) fs_apply_w (want);
	}
	return (s);
}

} // namespace

const FSSetup &
fs_setup_w ()
{
	return (setup());
}

/* gsctb_cb, pmtb_cb: catalog c was just turned on: others that go off with that */
void
fs_exclude_w (FSSetup &s, int c)
{
	typedef FSSetup F;

	switch (c) {
	case F::GSCCD: case F::GSCCACHE:
	    s.on[F::GSC23] = s.on[F::GSC22] = false;
	    break;
	case F::GSC23: case F::GSC22:
	    s.on[F::GSCCD] = s.on[F::GSCCACHE] = false;
	    s.on[c == F::GSC23 ? F::GSC22 : F::GSC23] = false;
	    /* turn on at least one PM catalog */
	    if (!s.on[F::PPM] && !s.on[F::TYCHO] && !s.on[F::UCAC])
		s.on[F::TYCHO] = true;
	    break;
	case F::PPM: case F::TYCHO: case F::UCAC:
	    for (int i : {F::PPM, F::TYCHO, F::UCAC})
		s.on[i] = i == c;
	    break;
	}
}

/* fs_save: test each that is on, use what is left; false: some had to be turned off (it has said why) */
bool
fs_apply_w (FSSetup &s)
{
	typedef FSSetup F;
	char msg[1024] = "";
	bool ok = true;
	auto bad = [&] (const char *what, int c) {
	    if (what[0])
		host_msg (1, "%s: %s", what, msg);
	    else
		host_msg (1, "%s", msg);
	    s.on[c] = false;
	    ok = false;
	};
	auto dn = [&] (int c) { return (&s.where[c][0]); };

	if ((s.on[F::GSCCD] || s.on[F::GSCCACHE]) &&
		    GSCSetup (s.on[F::GSCCD] ? dn (F::GSCCD) : NULL, s.on[F::GSCCACHE] ? dn (F::GSCCACHE) : NULL, msg) < 0) {
	    bad ("Cache", F::GSCCD);
	    s.on[F::GSCCACHE] = false;
	}

	/* GSC 2.3 network connection: test by actually fetching a small patch */
	if (s.on[F::GSC23]) {
	    ObjF *op = NULL;
	    int nop = gsc23fetch (dn (F::GSC23), xehost().now(), 1.0, 1.0, degrad(.01), 20.0, &op, 0, msg);
	    if (nop < 0)
		bad ("GSC 2.3 fetch", F::GSC23);
	    else if (nop == 0) {
		(void) snprintf (msg, sizeof(msg), "GSC 2.3 connected but returned no objects");
		bad ("", F::GSC23);
	    } else
		free ((void *)op);
	}
	if (s.on[F::GSC22] && xe3chkdir (dn (F::GSC22), msg) < 0)
	    bad ("", F::GSC22);
	if (s.on[F::USNO] && USNOSetup (dn (F::USNO), 1, msg) < 0)
	    bad ("USNO", F::USNO);
	if (s.on[F::PPM] && xe2chkfile (dn (F::PPM), msg) < 0)
	    bad ("PPM", F::PPM);
	if (s.on[F::TYCHO] && xe2chkfile (dn (F::TYCHO), msg) < 0)
	    bad ("Tycho", F::TYCHO);
	if (s.on[F::UCAC] && UCACSetup (dn (F::UCAC), msg) < 0)
	    bad ("UCAC", F::UCAC);

	setup() = s;
	/* for Preferences > Save */
	for (int i = 0; i < F::NCAT; i++) {
	    vr_setres ({"FieldStars", catres[i].on, "set"}, s.on[i] ? "True" : "False");
	    vr_setres ({"FieldStars", catres[i].where, "value"}, s.where[i]);
	}
	vr_setres ({"FieldStars", "NoDups", "set"}, s.nodup ? "True" : "False");
	vr_setres ({"FieldStars", "DupSep", "value"}, s.sep);
	vr_setres ({"FieldStars", "DupMag", "value"}, s.mag);
	return (ok);
}

int
fs_setnodups_w (int on)
{
	int old = setup().nodup;

	setup().nodup = on != 0;
	return (old);
}

/* if mop is further than dupsep from op in dec, return -1.
 * then if mop is within dupsep in ra and within dupmag in mag too set FLDSTAR in mop->o_flags. */
static int
scanchk (Obj *mop, double dupsep, double dupmag, Obj *op, double cdec)
{
	if (fabs((double)(mop->s_dec - op->s_dec)) >= dupsep)
	    return (-1);
	if (cdec*delra(mop->s_ra - op->s_ra) < dupsep && fabs(get_mag(mop) - get_mag(op)) < dupmag)
	    mop->o_flags |= FLDSTAR;
	return (0);
}

/* squeeze out all entries in fop[] which are located within dupsep and have a magnitude within dupmag
 * of any FIXED object in the database, and GSC or USNO stars the same way close to any PM star.
 * those that remain are at the front, each with FLDSTAR set in o_flag; return how many */
static int
nodbdups (const FSSetup &s, ObjF *fop, int nfop, double ra, double dec, double fov)
{
	const double rov = fov/2, dupsep = degrad(atod (s.sep.c_str())/3600.), dupmag = atod (s.mag.c_str());
	Obj *op;
	DBScan dbs;
	int l, u;

	/* sort fop by increasing dec */
	std::stable_sort (fop, fop + nfop, [] (const ObjF &a, const ObjF &b) {
	    return (((const Obj *)&a)->s_dec < ((const Obj *)&b)->s_dec);
	});

	/* mark all GSC stars with FLDSTAR flag which are close to any PM.
	 * don't compare GSC and PM stars with themselves. */
	for (int m = 0; m < nfop; m++) {
	    Obj *mop = (Obj *)&fop[m];
	    double cdec = cos((double)mop->s_dec);

	    /* only check for GSC stars close to PM stars, not v.v. */
	    if (mop->o_name[0] == 'G')
		continue;
	    auto near_ = [&] (int i) {
		op = (Obj *)&fop[i];
		if (fabs((double)(mop->s_dec - op->s_dec)) >= dupsep)
		    return (false);
		if (op->o_name[0] == 'G' && cdec*delra(mop->s_ra - op->s_ra) < dupsep
						    && fabs(get_mag(mop) - get_mag(op)) < dupmag)
		    op->o_flags |= FLDSTAR;
		return (true);
	    };
	    for (u = m+1; u < nfop && near_ (u); u++)
		continue;
	    for (l = m-1; l >= 0 && near_ (l); l--)
		continue;
	}

	/* scan all FIXED objects and mark all field stars with FLDSTAR which appear to be the same */
	for (db_scaninit(&dbs, FIXEDM, NULL, 0); (op = db_scan(&dbs)) != 0; ) {
	    db_update (op);

	    /* skip ops outside the given field */
	    double cdec = cos((double)op->s_dec);
	    if (fabs(op->s_dec - dec) > rov || cdec*delra(op->s_ra - ra) > rov)
		continue;

	    /* binary search to find the fop closest to op */
	    l = 0;
	    u = nfop - 1;
	    while (l <= u) {
		int m = (l+u)/2;
		if (((Obj *)&fop[m])->s_dec - op->s_dec < 0.0)
		    l = m+1;
		else
		    u = m-1;
	    }

	    /* scan each way and mark all that are dups.  u and l have crossed each other by now. */
	    for (; l < nfop; l++)
		if (scanchk ((Obj *)&fop[l], dupsep, dupmag, op, cdec) < 0)
		    break;
	    for (; u >= 0; --u)
		if (scanchk ((Obj *)&fop[u], dupsep, dupmag, op, cdec) < 0)
		    break;
	}

	/* the unmarked ones to the front, and now the mark means a *keeper* */
	for (u = l = 0; u < nfop; u++) {
	    Obj *mop = (Obj *)&fop[u];
	    if (!(mop->o_flags & FLDSTAR)) {
		mop->o_flags |= FLDSTAR;
		if (u > l)
		    memcpy ((void *)&fop[l], (void *)mop, sizeof(ObjF));
		l++;
	    }
	}
	return (l);
}

int
fs_fetch_w (Now *np, double ra, double dec, double fov, double mag, ObjF **opp)
{
	typedef FSSetup F;
	FSSetup &s = setup();
	ObjF *op = NULL;
	int nop = 0, n;
	char msg[1024];

	/* a catalog that fails is turned off */
	auto got = [&] (const char *what, bool &on, bool adds) {
	    if (n < 0) {
		host_msg (1, "%s: %s", what, msg);
		on = false;
	    } else
		nop = adds ? nop + n : n;
	};

	/* clamp fov */
	if (fov > FOVLIM)
	    fov = FOVLIM;

	/* the fetch tools all want and return J2000 values */
	if (np->n_epoch == EOD)
	    ap_as (np, J2000, &ra, &dec);
	else
	    precess (np->n_epoch, J2000, &ra, &dec);

	/* get the PM catalogs, if desired */
	if (s.on[F::PPM]) {
	    n = xe2fetch (&s.where[F::PPM][0], np, ra, dec, fov, mag, &op, msg);
	    got ("PPM", s.on[F::PPM], true);
	}
	if (s.on[F::TYCHO]) {
	    n = xe2fetch (&s.where[F::TYCHO][0], np, ra, dec, fov, mag, &op, msg);
	    got ("Tycho", s.on[F::TYCHO], true);
	}
	if (s.on[F::UCAC]) {
	    n = UCACFetch (ra, dec, fov, mag, &op, nop, msg);
	    got ("UCAC", s.on[F::UCAC], false);
	}

	/* now add the GSC 2.3, 2.2 and 1, and USNO */
	if (s.on[F::GSC23]) {
	    n = gsc23fetch (&s.where[F::GSC23][0], np, ra, dec, fov, mag, &op, nop, msg);
	    got ("NET", s.on[F::GSC23], false);
	}
	if (s.on[F::GSC22]) {
	    n = xe3fetch (&s.where[F::GSC22][0], ra, dec, fov, mag, &op, nop, msg);
	    got ("GSC 2.2", s.on[F::GSC22], false);
	}
	if (s.on[F::GSCCD] || s.on[F::GSCCACHE]) {
	    n = GSCFetch (ra, dec, fov, mag, &op, nop, msg);
	    got ("GSC", s.on[F::GSCCD], false);
	}
	if (s.on[F::USNO]) {
	    n = USNOFetch (ra, dec, fov, mag, &op, nop, msg);
	    got ("USNO", s.on[F::USNO], false);
	}

	/* set the s_fields to np */
	for (int i = 0; i < nop; i++)
	    obj_cir (np, (Obj *)&op[i]);

	/* squeeze out stars which duplicate each other or the main database. */
	if (s.nodup && nop > 0) {
	    int newnop = nodbdups (s, op, nop, ra, dec, fov);
	    if (newnop < nop) {
		nop = newnop;
		if (nop == 0) {
		    free ((void *)op);	/* *all* are dups! */
		    op = NULL;
		}
	    }
	} else {
	    /* still set the FLDSTAR flag on all entries */
	    for (int i = 0; i < nop; i++)
		((Obj *)&op[i])->o_flags |= FLDSTAR;
	}

	if (nop > 0)
	    *opp = op;
	return (nop > 0 ? nop : 0);
}

int
fs_pmon_w ()
{
	typedef FSSetup F;
	const FSSetup &s = setup();

	return (s.on[F::PPM] || s.on[F::TYCHO] || s.on[F::UCAC]);
}

void
ViewStars::load (Now *np, double ra, double dec, double fov, double mag, double move)
{
	if (!stars.empty() && fabs (dec - sdec) < move && cos (dec)*delra (ra - sra) < move)
	    return;
	stars.clear();
	ObjF *op = NULL;
	int n = fs_fetch_w (np, ra, dec, fov, mag, &op);
	if (n > 0) {
	    stars.assign (op, op + n);
	    free ((void *)op);
	    host_msg (0, "%s added %d field stars", view, n);
	    sdec = dec;
	    sra = ra;
	}
}
