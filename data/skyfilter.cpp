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
/* skyfilter.cpp: see skyfilter.h.  [patched] 39, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/skyfiltmenu.cpp line for line; its statics are fields of F.
 */
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "xedata.h"
#include "host.h"
#include "skyfilter.h"

#define	type_table	F.type_table
#define	fclass_table	F.fclass_table
#define	stmag		F.stmag
#define	ssmag		F.ssmag
#define	dsmag		F.dsmag
#define	xe_msg		host_msg
#define	svf_bright_ok(op)	svf_bright_ok_d (F, op)
typedef SVAutoMag AutoMag;

/* return 1 if p satisfies the stuff in the filter dialog, else 0.
 * N.B. because svf_apply() has to have already been called we do not need
 *   to range check the type and class.
 */
int
svf_filter_ok_d (const SVFilter &F, Obj * op)
{
	int tok;

	if (is_type(op,FIXEDM))
	    tok = fclass_table[((int)op->f_class) & (NCLASSES-1)];
	else
	    tok = type_table[op->o_type];

	if (tok)
	    return (svf_bright_ok (op));

	return (0);
}

/* return 1 if db object is ever possibly brighter than allowed range; else 0.
 * don't worry too much, this is just a first-stage culling. real mag cutoff
 * is done later.
 */
int
svf_bright_ok_d (const SVFilter &F, Obj * op)
{
	switch (op->o_type) {
	case PLANET:
	    /* always just go for the planets */
	    return (1);
	    /* break; */
	case HYPERBOLIC: return (1);	/* and interlopers */
	case PARABOLIC:	 return (1);
	case ELLIPTICAL: {
	    double mag;		/* magnitude */
	    double per, aph;	/* perihelion and aphelion distance */

	    per = op->e_a*(1.0 - op->e_e);
	    aph = op->e_a*(1.0 + op->e_e);
	    if (per <= 1.1 && aph >= 0.9)
		return (1); /* might be blazing in the back yard some day */
	    if (op->e_mag.whichm == MAG_HG)
		 mag = op->e_mag.m1 + 5*log10(per*fabs(per-1.0));
	    else
		 gk_mag(op->e_mag.m1, op->e_mag.m2,
						per, fabs(per-1.0), &mag);
	    return (mag <= ssmag);
	    /* break; */
	    }
	case FIXED:		/* FALLTHRU */
	case BINARYSTAR:
	    return (get_mag(op) <= (is_deepsky(op) ? dsmag : stmag));
	    /* break; */
	case EARTHSAT:
	    /* TODO: work on satellite magnitudes someday */
	    return (1);
	default: 
	    printf ("sv_bright_ok(): bad type: %d\n", op->o_type);
	    abort();
	    return (0);	/* for lint */
	}
}

/* given two pointers to MagAuto, return how they sort by r in qsort-style.
 */
static int
am_cf (const void * v1, const void * v2)
{
	AutoMag *am1 = (AutoMag *)v1;
	AutoMag *am2 = (AutoMag *)v2;
	double r1 = am1->r;
	double r2 = am2->r;

	if (r1 < r2)
	    return (-1);
	if (r1 > r2)
	    return (1);
	return (0);
}

/* digest the AutoMag resource.
 * the format is five values in each group, groups separated by commas.
 * each group is max fov, star mag, sol sys mag, deep sky mag, step-size.
 * return number of entries and put into *ampp.
 * array will be sorted into ascending order of fov radius.
 * N.B. don't set *ampp unless we return > 0.
 */
int
svf_initautomag_d (const char *am_in, AutoMag **ampp)
{
	static char AMResource[] = "AutoMag";
	double r;
	int st, ss, ds, s;
	AutoMag *amp;
	int sam;
	int namp;
	const char *am;
	int i;

	/* get the automag resource */
	am = am_in;	/* [patched] 39: the GUI's getXRes (AMResource, NULL) */
	if (!am) {
	    xe_msg (0, "No %s resource found", AMResource);
	    return (0);
	}

	/* scan for the quads -- build up amp as we go.
	 * stop at first sign of trouble.
	 */
	sam = sizeof(AutoMag);
	amp = (AutoMag *)0;
	namp = 0;
	while (sscanf (am, "%lf %d %d %d %d", &r, &st, &ss, &ds, &s) == 5) {
	    char *new_ = static_cast<char *>(amp ? realloc ((void *)amp, (namp+1)*sam) : malloc(sam));
	    AutoMag *tamp;

	    if (!new_) {
		xe_msg (0, "Insufficient memory for AutoMag table");
		break;
	    }
	    amp = (AutoMag *)new_;
	    tamp = &amp[namp++];
	    tamp->r = degrad(r);
	    tamp->st = st;
	    tamp->ss = ss;
	    tamp->ds = ds;
	    tamp->s = s;

	    /* skip past next comma */
	    while (*am != ',' && *am != '\0')
	    	am++;
	    if (*am == '\0')
		break;
	    am++;
	}

	if (namp == 0) {
	    xe_msg (0, "No valid entries in AutoMag resource");
	    return (0);
	}

	/* sort into ascending order of fov radius */
	std::stable_sort (amp, amp + namp, [] (const AutoMag &a, const AutoMag &b) { return (am_cf (&a, &b) < 0); });	/* 71: BUGFIXES 64 */

	/* report results to message log because the format is a bit obscure */
	xe_msg(0, "Sky View found %d AutoMag table entries as follows:", namp);
	xe_msg(0, "     FOV  Stars    SolSys   DeepSky   DotSiz");
	for (i = 0; i < namp; i++) {
	    xe_msg (0, "  %6.2f    %3d      %3d    %3d       %3d",
		raddeg(amp[i].r), amp[i].st, amp[i].ss, amp[i].ds, amp[i].s);
	}

	*ampp = amp;
	return (namp);
}

/* svf_automag's search for the entry it uses, line for line */
int
svf_automag_pick (const SVAutoMag *amp, int namp, double fov)
{
	int i;

	/* search for largest entry <= current fov */
	for (i = 0; i < namp && fov > amp[i].r; i++)
	    continue;
	i %= namp;
	return (i);
}
