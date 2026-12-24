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
/* closepairs.cpp: see closepairs.h.  [patched] 40, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/closemenu.cpp line for line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "xedata.h"
#include "host.h"
#include "preferences.h"
#include "closepairs.h"

#define	xe_msg			host_msg
#define	pm_set(p)		(pm_set ? (*pm_set) (p) : (void)0)
#define	Band			CPBand
#define	Pair			CPPair
#define	free_band		cp_free_band
#define	add_obj			cp_add_obj
#define	add_pair		cp_add_pair
#define	racmp_f			cp_racmp_f
#define	pair_cmpf		cp_pair_cmpf

static int cp_add_obj (Band *bp, Obj *op);
static int cp_add_pair (Obj *op1, Obj *op2, double sep, Pair **ppp, int *mp, int *np);

/* given two pointers to Obj *, return how they sort by dec in qsort-style.
 */
static int
racmp_f (const void *v1, const void *v2)
{
	Obj *op1 = *((Obj **)v1);
	Obj *op2 = *((Obj **)v2);
	double ra1 = op1->s_ra;
	double ra2 = op2->s_ra;

	if (ra1 < ra2)
	    return (-1);
	if (ra1 > ra2)
	    return (1);
	return (0);
}

/* free a list of nb Bands, including their opp.
 * allow for NULL pointers at any step.
 */
void
free_band (Band bp[], int nb)
{
	Band *bpsav = bp;

	if (!bp)
	    return;

	for (bp += nb; --bp >= bpsav; )
	    if (bp->opp)
		free ((char *)bp->opp);

	free ((char *)bpsav);
}

/* given separation and other factors, build up the array of bands:
 *   find the number of bands and malloc array of bands at *bpp;
 *   deal each qualified object into its own and adjacent-up band;
 *   sort each band according to increasing ra (or az).
 * if all ok return number of bands created at *bpp, else -1.
 * N.B. caller must free_band(*bpp) if we return >= 0.
 */
int
cp_init_bands (double sep, double mag, Band **bpp, CPProgress pm_set)
{
#define	BAND(x)		((int)floor(((x)+PI/2)/bandsiz))
	int topo = pref_get (PREF_EQUATORIAL) == PREF_TOPO;
	double bandsiz;
	Band *bp;
	DBScan dbs;
	int nobj;
	int nb;
	Obj *op;
	int n, i;

	/* compute number of bands and band size */
	nb = (int)ceil(PI/sep);
	if (nb < 1) {
	    xe_msg (1, "Please decrease max separation to < 180 degrees.");
	    return (-1);
	}
	bandsiz = PI/nb;

	/* malloc list of zero'd Bands */
	bp = (Band *) calloc (nb, sizeof(Band));
	if (!bp) {
	    xe_msg (1,
	    	"Could not malloc %d bands -- try increasing max separation.",
									nb);
	    return(-1);
	}

	/* scan db and fill in bands.
	 * each object goes in its own band and the one adjacent.
	 * we do not include undefined user objects nor those too dim or low.
	 * we also check for entries with bogus bands but should never be any.
	 */
	nobj = db_n();
	n = 0;
	for (db_scaninit(&dbs, ALLM, NULL, 0); (op = db_scan(&dbs)) != NULL; ) {
	    int b;

	    pm_set (33 * n++ / nobj);	/* about 0-33% of time here */

	    /* update object */
	    db_update (op);
	    if (get_mag(op) > mag)
		continue;
	    if (topo && op->s_alt < 0.0)
		continue;

	    /* find which band op fits into */
	    b = BAND(op->s_dec);
	    if (b < 0 || b > nb) {
		xe_msg (0, "%s is out of band: %d.", op->o_name, b);
		continue;
	    }

	    /* add op to its band */
	    if (add_obj (&bp[b], op) < 0) {
		free_band (bp, nb);
		return (-1);
	    }

	    /* unless we are at the top (N pole) add op to next band up too */
	    if (b < nb-1 && add_obj (&bp[b+1], op) < 0) {
		free_band (bp, nb);
		return (-1);
	    }
	}

	/* sort each band by ra (az)
	 */
	for (i = 0; i < nb; i++)
	    if (bp[i].nuse > 0)
		qsort ((void *)bp[i].opp, bp[i].nuse, sizeof (Obj *), racmp_f);

	/* report answers and return */
	*bpp = bp;
	return (nb);
}

/* add one more op to Band bp, growing opp as necessary.
 * return 0 if ok, else xe_msg() and -1.
 */
static int
add_obj (Band * bp, Obj *op)
{
#define	BCHUNKS	32	/* grow the Obj * list at opp this much at a time */

	/* init the list if this is the first time. */
	if (!bp->opp) {
	    char *newmem;

	    newmem = static_cast<char *>(malloc (BCHUNKS * sizeof(Obj *)));
	    if (!newmem) {
		xe_msg (1, "Can not malloc temp Objects.");
		return (-1);
	    }

	    bp->opp = (Obj **) newmem;
	    bp->nmem = BCHUNKS;
	    bp->nuse = 0;
	}

	/* grow the list if necessary */
	if (bp->nuse == bp->nmem) {
	    char *newmem;

	    newmem = static_cast<char *>(realloc((char *)bp->opp, (bp->nmem+BCHUNKS)*sizeof(Obj *)));
	    if (!newmem) {
		xe_msg (1, "Can not realloc more temp Objects.");
		return (-1);
	    }

	    bp->opp = (Obj **) newmem;
	    bp->nmem += BCHUNKS;
	}

	bp->opp[bp->nuse++] = op;

	return (0);
}

/* malloc and fill *ppp with the close pairs in the sorted bands.
 * return count of new items in *ppp if ok else -1.
 * N.B. caller must free *ppp if it is != NULL no matter what we return.
@param bp[];      list of bands to scan
@param nb;                 number of bands
@param maxsep;  max sep we are looking for, rads
@param wander;     1 if limit to pairs with at least one wanderer (ss object)
@param ownmoons;   1 if limit planets with their own moons
@param **ppp;     return list of pairs we malloc
 */
int
cp_find_close (Band bp[], int nb, double maxsep, int wander, int ownmoons, Pair **ppp,
								CPProgress pm_set)
{
	double stopsep = maxsep*2.3; /* stop scan at maxsep*sqrt(1**2 + 2**2) */
	int m = 0;		/* n pairs there are room for in *ppp */
	int n = 0;		/* n pairs in use in *ppp */
	int b;


	/* be sure everyone knows nothing has been malloced yet */
	*ppp = NULL;

	/* scan each band */
	for (b = 0; b < nb; b++, bp++) {
	    int nuse = bp->nuse;
	    int i;

	    pm_set (33 + 33 * b / nb);	/* about 33-66% more of time here */

	    /* compare against each object in this band */
	    for (i = 0; i < nuse; i++) {
		Obj *opi = bp->opp[i];
		int j;

		/* set up for finding sep -- see solve_sphere() -- i is c */
		double cc = sin((double)opi->s_dec);
		double sc = cos((double)opi->s_dec);

		/* scan forward for close objects in the same band.
		 * wrap, but not so far as to reach self again.
		 * since bands are sorted we can cut off when find one too far.
		 * but this _can_ lead to dups for very short band lists.
		 */
		for (j = (i+1)%nuse; j != i; j = (j+1)%nuse) {
		    Obj *opj = bp->opp[j];
		    double cb, sb;
		    double A, cA;
		    double sep, csep;

		    /* omit if both are fixed and want at least one wanderer */
		    if (wander && is_type(opi,FIXEDM) && is_type(opj,FIXEDM))
			continue;

		    /* omit if both are in the same planet system */
		    if (ownmoons && is_type(opi,PLANETM) && is_type(opj,PLANETM)
					&& opi->pl_code == opj->pl_code)
			continue;

		    /* find the exact separation */
		    cb = sin((double)opj->s_dec); /* j is b */
		    sb = cos((double)opj->s_dec);
		    A = opi->s_ra - opj->s_ra;
		    cA = cos(A);
		    csep = cb*cc + sb*sc*cA;
		    if (csep >  1.0) csep =  1.0;	/* just paranoid */
		    if (csep < -1.0) csep = -1.0;
		    sep = acos(csep);

		    /* stop when we're so far from opi there can be no more */
		    if (sep > stopsep)
			break;

		    if (sep <= maxsep)
			if (add_pair (opi, opj, sep, ppp, &m, &n) < 0)
			    return (-1);
		}
	    }
	}

	return (n);
}

/* add the two objects to the list of pairs.
 * we malloc/realloc as needed to grow *ppp, updating {m,n}p.
 * put the smaller of op1/2 in slot op1 for later dup checking.
 * return 0 if ok, else -1.
 * N.B. the caller must free *ppp if it is not NULL no matter what we return.
@param *op1, *op2;	the two objects to report 
@param sep;	separation, rads 
@param **ppp;	pointer to malloced list of lines 
@param *mp;	pointer to number of Pairs already in *ppp 
@param *np;	pointer to number of *ppp actually in use
 */
static int
add_pair (Obj * op1, Obj * op2, double sep, Pair **ppp, int * mp, int * np)
{
#define	PCHUNKS	32	/* grow the report list this many at a time */
	Pair *newp;

	/* init the list if this is the first time. */
	if (!*ppp) {
	    char *newmem;

	    newmem = static_cast<char *>(malloc (PCHUNKS * sizeof(Pair)));
	    if (!newmem) {
		xe_msg (1, "Can not malloc any Pairs.");
		return (-1);
	    }

	    *ppp = (Pair *) newmem;
	    *mp = PCHUNKS;
	    *np = 0;
	}

	/* grow the list if necessary */
	if (*np == *mp) {
	    char *newmem;

	    newmem = static_cast<char *>(realloc((char *)*ppp, (*mp+PCHUNKS) * sizeof(Pair)));
	    if (!newmem) {
		xe_msg (1, "Can not realloc more Pairs.");
		return (-1);
	    }

	    *ppp = (Pair *) newmem;
	    *mp += PCHUNKS;
	}

	newp = &(*ppp)[*np];
	*np += 1;

	/* this lets us sort pairs of objects when their sep matches for
	 * later elimination of dups.
	 */
	if (op1 < op2) {
	    newp->op1 = op1;
	    newp->op2 = op2;
	} else {
	    newp->op1 = op2;
	    newp->op2 = op1;
	}
	newp->sep = (float)sep;

	return (0);
}

/* sort the two Pairs according to increasing separation in qsort() fashion
 * then by memory location of op1 then op2 -- this way two pairs of the same
 *   objects will sort adjacent, and is used later to elminate dups.
 */
static int
pair_cmpf (const void *v1, const void *v2)
{
	Pair *p1 = (Pair *)v1;
	Pair *p2 = (Pair *)v2;
	double s1 = (double)p1->sep;
	double s2 = (double)p2->sep;

	if (s1 < s2)
	    return (-1);
	else if (s1 > s2)
	    return (1);
	else {
	    Obj *opa, *opb;

	    opa = p1->op1;
	    opb = p2->op1;
	    if (opa < opb)
		return (-1);
	    else if (opa > opb)
		return (1);

	    opa = p1->op2;
	    opb = p2->op2;
	    if (opa < opb)
		return (-1);
	    else if (opa > opb)
		return (1);
	    else
		return (0);
	}
}

/* the lines of dspl_pairs: sort pairs by separation, drop duplicates, format each.
 */
void
cp_lines (Pair pp[], int np, std::vector<std::string> &lines, CPProgress pm_set)
{
	char buf[128];
	char sepstr[64];
	int ns;
	int i;

	/* sort pairs by increasing separation then by object pointers */
	qsort ((void *)pp, np, sizeof(Pair), pair_cmpf);

	/* put into the list in one big push for best performance.
	 * beware of and remove any dups.
	 * ns ends up as the number of strings in xmstrtbl[].
	 */
	/* [patched] 40: lines, not XmStrings */
	for (ns = i = 0; i < np; i++) {
	    Pair *ppi = &pp[i];

	    pm_set (66 + 29 * i / np);	/* about 66-95% time here */

	    /* can eliminate dups this way because of sort */
	    if (i > 0) {
		Pair *lpp = &pp[i-1];

		if (ppi->op1 == lpp->op1 && ppi->op2 == lpp->op2)
		    continue;
	    }

	    /* N.B. if you change this format, rework sky_point's extraction */

	    fs_pangle (sepstr, (double)ppi->sep);
	    (void) sprintf (buf, "%6.2f %-*.*s   %6.2f %-*.*s   %s",
					    get_mag(ppi->op1),
					    MAXNM-1, MAXNM-1, ppi->op1->o_name,
					    get_mag(ppi->op2),
					    MAXNM-1, MAXNM-1, ppi->op2->o_name,
					    sepstr);
	    lines.push_back (buf);
	    ns++;
	}
}

/* dspl_pairs' count message */
void
cp_count_msg (char buf[128], int ns, double sep)
{
	/* update the messages */
	char sepstr[64];

	fs_pangle (sepstr, sep);
	(void) sprintf (buf, "Found %d %s Pair%s <=%s", ns,
	    pref_get(PREF_EQUATORIAL)==PREF_TOPO ? "Topocentric" : "Geocentric",
	    					ns==1 ? "" : "s", sepstr);
}
