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
/* objinfo.cpp: see objinfo.h.  64, requested by Forrest Cowcat. */

#include "strfill.h"

#include <fnmatch.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "objinfo.h"
#include "xedata.h"

static int datefmt;		/* fs_date's: oi_info's argument */

static int fpFld (char *buf, int nc, double f, const char *title, const char *units);
static int sizeFld (char *buf, int nc, double f, const char *title);
static int dateFld (char *buf, int nc, double Mjd, const char *title);
static int yearFld (char *buf, int nc, double Mjd, const char *title);
static int magFld (char *buf, int nc, double m1, double m2, const char *title);
static int sexaFld (char *buf, int nc, double a, const char *title, const char *units,
    int w, int p);
static int strFld (char *buf, int nc, char *str, const char *title, const char *units);
static int strcenterFld (char *buf, int nc, const char *str);

/* obj_setinfo's text: lines of nc characters */
std::string
oi_info (Now *np, Obj *op, int nc, int date_format)
{
	DupName *dnp;
	int ndn = db_dups (&dnp);
	char buf[8192];
	DBCat *dbcp;
	int i, nn, l;
	int pm;

	datefmt = date_format;

	/* format, depending on class */

	l = 0;
	l += strcenterFld (buf+l, nc, op->o_name);
	l += strcenterFld (buf+l, nc, obj_description(op));

	switch (op->o_type) {
	case BINARYSTAR:	/* FALLTHRU part way */
	case FIXED:
	    pm = op->f_pmRA || op->f_pmdec;
	    l += sexaFld (buf+l, nc, radhr(op->f_RA), "RA", " H:M:S", 4,360000);
	    if (pm)
		l += fpFld (buf+l, nc, cos((double)op->f_dec)*op->f_pmRA/1.327e-11,
							    "RA PM"," mas/yr on sky");
	    l += sexaFld (buf+l, nc, raddeg(op->f_dec), "Dec"," D:M:S",3,36000);
	    if (pm)
		l += fpFld (buf+l, nc,op->f_pmdec/1.327e-11,"Dec PM"," mas/yr");
	    l += yearFld (buf+l, nc, op->f_epoch, "Equinox");
	    l += fpFld (buf+l, nc, get_mag(op), "Magnitude", NULL);
	    if (op->f_size > 0) {
		double r = get_ratio(op);
		if (r < .99) {
		    l += sizeFld (buf+l, nc, op->f_size, "Major axis");
		    l += sizeFld (buf+l, nc, op->f_size*get_ratio(op),
								"Minor axis");
		} else {
		    l += sizeFld (buf+l, nc, op->f_size, "Size");
		}
	    }
	    if (op->f_spect[0]) {
                const char *label = "Spectral class";
		char tbuf[sizeof(op->f_spect)+1];
		str_fill (tbuf, op->f_spect, sizeof(tbuf)-1);
		tbuf[sizeof(op->f_spect)] = '\0';
                if (op->o_type == FIXED) {
                    switch (op->f_class) {
                    case 'S': case 'B': case 'D': case 'M': case 'V': case 'T':
                        break;
                    default:
                        label = "Category";
                        break;
                    }
		}
                l += strFld (buf+l, nc, tbuf, label, NULL);
	    }
	    if (op->o_type == FIXED && op->f_pa > 0)
		l += fpFld (buf+l, nc, raddeg(get_pa(op)), "Position angle",
								"\260 E of N");
	    
	    /* stop here if FIXED */
	    if (op->o_type == FIXED)
		break;

	    l += fpFld (buf+l, nc, op->b_2mag/MAGSCALE, "2 Magnitude", NULL);
	    if (op->b_2spect[0]) {
		char tbuf[sizeof(op->b_2spect)+1];
		str_fill (tbuf, op->b_2spect, sizeof(tbuf)-1);
		tbuf[sizeof(op->b_2spect)] = '\0';
		l += strFld (buf+l, nc, tbuf, "2 Spectral class", NULL);
	    }

	    for (i = 0; i < op->b_nbp; i++) {
		char name[64];
		sprintf (name, "Epoch %d", i+1);
		l += fpFld (buf+l, nc, op->b_bp[i].bp_ep, name, NULL);
		sprintf (name, "Separation %d", i+1);
		l += fpFld (buf+l, nc, op->b_bp[i].bp_sep, name, "\"");
		sprintf (name, "Position angle %d", i+1);
		l += fpFld (buf+l,nc,raddeg(op->b_bp[i].bp_pa),name,"\260 E of N");
	    }
	    if (op->b_nbp == 0) {
		l += fpFld(buf+l,nc,op->b_bo.bo_P,"Period", " years");
		l += fpFld(buf+l,nc,op->b_bo.bo_T,"Epoch of periastron", 0);
		l += fpFld(buf+l,nc,op->b_bo.bo_e,"Eccentricity", NULL);
		l += fpFld(buf+l,nc,op->b_bo.bo_o,"Argument of periastron","\260");
		l += fpFld(buf+l,nc,op->b_bo.bo_O,"Longitude of node", "\260");
		l += fpFld(buf+l,nc,op->b_bo.bo_i,"Inclination to sky","\260");
		l += fpFld(buf+l,nc,op->b_bo.bo_a,"Semi major axis", "\"");
	    }

	    /* finished with BINARY */
	    break;

	case ELLIPTICAL:
	    l += fpFld (buf+l, nc, op->e_inc, "Inclination", "\260");
	    l += fpFld (buf+l, nc, op->e_Om, "Long of Asc node", "\260");
	    l += fpFld (buf+l, nc, op->e_om, "Arg of Peri", "\260");
	    l += fpFld (buf+l, nc, op->e_e, "Eccentricity", NULL);
	    l += fpFld (buf+l, nc, op->e_a, "Semi-major axis", " AU");
	    l += fpFld (buf+l, nc, op->e_M, "Mean anomaly", "\260");
	    if (op->e_size > 0)
		l += sizeFld (buf+l, nc, op->e_size, "Size @ 1AU");
	    l += dateFld (buf+l, nc, op->e_cepoch, "Epoch");
	    l += yearFld (buf+l, nc, op->e_epoch, "Equinox");
	    if (op->e_startok)
		l += dateFld (buf+l, nc, op->e_startok, "Valid from");
	    if (op->e_endok)
		l += dateFld (buf+l, nc, op->e_endok, "Valid to");
	    if (op->e_mag.whichm == MAG_gk)
		l += magFld (buf+l, nc, op->e_mag.m1, op->e_mag.m2, "Mag, g k");
	    else
		l += magFld (buf+l, nc, op->e_mag.m1, op->e_mag.m2, "Mag, H G");
	    break;

	case HYPERBOLIC:
	    l += fpFld (buf+l, nc, op->h_inc, "Inclination", "\260");
	    l += fpFld (buf+l, nc, op->h_Om, "Long of Asc node", "\260");
	    l += fpFld (buf+l, nc, op->h_om, "Arg of Peri", "\260");
	    l += fpFld (buf+l, nc, op->h_e, "Eccentricity", NULL);
	    l += fpFld (buf+l, nc, op->h_qp, "Peri distance", " AU");
	    if (op->h_size > 0)
		l += sizeFld (buf+l, nc, op->h_size, "Size @ 1AU");
	    l += dateFld (buf+l, nc, op->h_ep, "Epoch of Peri");
	    l += yearFld (buf+l, nc, op->h_epoch, "Equinox");
	    if (op->h_startok)
		l += dateFld (buf+l, nc, op->h_startok, "Valid from");
	    if (op->h_endok)
		l += dateFld (buf+l, nc, op->h_endok, "Valid to");
	    l += magFld (buf+l, nc, op->h_g, op->h_k, "Mag, g k");
	    break;

	case PARABOLIC:
	    l += fpFld (buf+l, nc, op->p_inc, "Inclination", "\260");
	    l += fpFld (buf+l, nc, op->p_Om, "Long of Asc node", "\260");
	    l += fpFld (buf+l, nc, op->p_om, "Arg of Peri", "\260");
	    l += fpFld (buf+l, nc, op->p_qp, "Peri distance", " AU");
	    if (op->p_size > 0)
		l += sizeFld (buf+l, nc, op->p_size, "Size @ 1AU");
	    l += dateFld (buf+l, nc, op->p_ep, "Epoch of Peri");
	    l += yearFld (buf+l, nc, op->p_epoch, "Equinox");
	    if (op->p_startok)
		l += dateFld (buf+l, nc, op->p_startok, "Valid from");
	    if (op->p_endok)
		l += dateFld (buf+l, nc, op->p_endok, "Valid to");
	    l += magFld (buf+l, nc, op->p_g, op->p_k, "Mag, g k");
	    break;

	case EARTHSAT:
	    l += fpFld (buf+l, nc, op->es_inc, "Inclination", "\260");
	    l += fpFld (buf+l, nc, op->es_raan, "RA of Asc node", "\260");
	    l += fpFld (buf+l, nc, op->es_ap, "Arg of Peri", "\260");
	    l += fpFld (buf+l, nc, op->es_e, "Eccentricity", NULL);
	    l += fpFld (buf+l, nc, op->es_M, "Mean anomaly", "\260");
	    l += fpFld (buf+l, nc, op->es_n, "Mean motion", " Rev/Day");
	    l += dateFld (buf+l, nc, op->es_epoch, "Epoch");
	    l += fpFld (buf+l, nc, mjd - op->es_epoch, "Age", " days");
	    if (op->es_startok)
		l += dateFld (buf+l, nc, op->es_startok, "Valid from");
	    if (op->es_endok)
		l += dateFld (buf+l, nc, op->es_endok, "Valid to");
	    l += fpFld (buf+l, nc, op->es_decay, "Orbit decay", " Rev/Day^2");
	    l += fpFld (buf+l, nc, op->es_drag,"Drag coefficient"," ERad^-1");
	    l += fpFld (buf+l, nc, (double)op->es_orbit, "Orbit number", NULL);
	    break;

	case PLANET:
	    /* fields not from catalog */
	    break;
	}

	/* alternate names */
	for (nn = i = 0; i < ndn; i++) {
	    if (dnp[i].op == op) {
		nn++;
		if (strcmp (dnp[i].nm, op->o_name))
		    l += strFld (buf+l, nc, dnp[i].nm, "Alternate name", NULL);
	    }
	}
	if (!nn) {
	    printf ("%s not in dupnames\n", op->o_name);
	    abort();
	}

	/* catalog name */
	dbcp = db_opfindcat (op);
	if (!dbcp) {
	    printf ("Object %s disappeared from its catalog\n", op->o_name);
	    abort();
	}
	if (nn > 1)
	    l += strFld (buf+l, nc, dbcp->name, "Defining catalog", NULL);
	else
	    l += strFld (buf+l, nc, dbcp->name, "Catalog", NULL);

	return (buf);
}

static int
fpFld (char *buf, int nc, double f, const char *title, const char *units)
{
	char fbuf[32];
	int tl, fl, ul, gl;

	tl = (int)strlen (title);
	fl = sprintf (fbuf, "%g", f);
	if (!units)
	    units = "";
	ul = (int)strlen (units);
	gl = nc - (tl+fl+ul);
	return (sprintf (buf, "%s%*s%s%s\n", title, gl, "", fbuf, units));
}

static int
sizeFld (char *buf, int nc, double f, const char *title)
{
	char fbuf[32];
	int tl, fl, gl;

	tl = (int)strlen (title);
	if (f < 60)
	    fl = sprintf (fbuf, "%g\"", f);
	else if (f < 3600)
	    fl = sprintf (fbuf, "%.1f'", f/60);
	else
	    fl = sprintf (fbuf, "%.1f\260", f/3600);
	gl = nc - (tl+fl);
	return (sprintf (buf, "%s%*s%s\n", title, gl, "", fbuf));
}

static int
sexaFld (char *buf, int nc, double a, const char *title, const char *units, int w, int p)
{
	char sbuf[32];
	int tl, sl, ul, gl;

	tl = (int)strlen (title);
	fs_sexa (sbuf, a, w, p);
	sl = (int)strlen (sbuf);
	if (!units)
	    units = "";
	ul = (int)strlen (units);
	gl = nc - (tl+sl+ul);
	return (sprintf (buf, "%s%*s%s%s\n", title, gl, "", sbuf, units));
}

static int
magFld (char *buf, int nc, double m1, double m2, const char *title)
{
	char mbuf[64];
	int ml, tl, gl;

	ml = sprintf (mbuf, "%g %g", m1, m2);
	tl = (int)strlen (title);
	gl = nc - (tl+ml);
	return (sprintf (buf, "%s%*s%s\n", title, gl, "", mbuf));
}

static int
yearFld (char *buf, int nc, double Mjd, const char *title)
{
	char ybuf[32];
	int tl, yl, gl;
	double y;

	tl = (int)strlen (title);
	mjd_year (Mjd, &y);
	yl = sprintf (ybuf, "%g", y);
	gl = nc - (tl+yl);
	return (sprintf (buf, "%s%*s%s\n", title, gl, "", ybuf));
}

static int
dateFld (char *buf, int nc, double Mjd, const char *title)
{
	char dbuf[64];
	int tl, dl, gl;

	tl = (int)strlen (title);
	fs_date (dbuf, datefmt, Mjd);
	dl = (int)strlen (dbuf);
	gl = nc - (tl+dl);
	return (sprintf (buf, "%s%*s%s\n", title, gl, "", dbuf));
}

static int
strFld (char *buf, int nc, char *str, const char *title, const char *units)
{
	int tl, sl, ul, gl;

	tl = (int)strlen (title);
	sl = (int)strlen (str);
	if (!units)
	    units = "";
	ul = (int)strlen (units);
	gl = nc - (tl+sl+ul);
	return (sprintf (buf, "%s%*s%s%s\n", title, gl, "", str, units));
}

static int
strcenterFld (char *buf, int nc, const char *str)
{
	int sl = (int)strlen (str);
	int lg = (nc - sl)/2;
	int rg = nc - (sl + lg);
	return (sprintf (buf, "%*s%s%*s\n", lg, "", str, rg, ""));
}

/* db_set_report's text */
std::string
oi_report (int *count)
{
	DBScan dbs;
	char report[1024];
	Obj *op;
	int nes=0, ne=0, np=0, nh=0, npm=0, nbs=0;
	int nc=0, ng=0, nj=0, nn=0, npn=0, nl=0, nq=0, nr=0, ns=0, no=0, ny=0;
	int n=0;

	for (db_scaninit(&dbs, ALLM, NULL, 0); (op=db_scan(&dbs)) != NULL; ){
	    switch (op->o_type) {
	    case FIXED:
		switch (op->f_class) {
		case 'C': case 'U': case 'O':
		    nc++;
		    break;
		case 'G': case 'H': case 'A':
		    ng++;
		    break;
		case 'N': case 'F': case 'K':
		    nn++;
		    break;
		case 'J':
		    nj++;
		    break;
		case 'P':
		    npn++;
		    break;
		case 'L':
		    nl++;
		    break;
		case 'Q':
		    nq++;
		    break;
		case 'R':
		    nr++;
		    break;
		case 'T': case 'B': case 'D': case 'M': case 'S': case 'V': 
		    ns++;
		    break;
		case 'Y':
		    ny++;
		    break;
		default: 
		    no++;
		    break;
		}
		break;
	    case BINARYSTAR: nbs++; break;
	    case PLANET:     npm++; break;
	    case ELLIPTICAL: ne++;  break;
	    case HYPERBOLIC: nh++;  break;
	    case PARABOLIC:  np++;  break;
	    case EARTHSAT:   nes++; break;
	    case UNDEFOBJ:          break;
	    default:
		printf ("Unknown object type: %d\n", op->o_type);
		abort();
	    }
	    n++;
	}

	(void) sprintf (report, "\
%6d Solar -- planets and moons\n\
%6d Solar -- elliptical\n\
%6d Solar -- hyperbolic\n\
%6d Solar -- parabolic\n\
%6d Earth satellites\n\
%6d Clusters (C,U,O)\n\
%6d Galaxies (G,H,A)\n\
%6d Nebulae (N,F,K)\n\
%6d Planetary Nebulae (P)\n\
%6d Pulsars (L)\n\
%6d Quasars (Q)\n\
%6d Radio sources (J)\n\
%6d Supernovae (Y)\n\
%6d Supernova Remnants (R)\n\
%6d Stars (S,V,D,B,M,T)\n\
%6d Binary systems\n\
%6d Undefined\
",
	npm, ne, nh, np, nes, nc, ng, nn, npn, nl, nq, nj, ny, nr, ns, nbs, no);

	*count = n;
	return (report);
}

bool
oi_cathdr (const char *fn, std::string &s)
{
	char buf[1024];
	FILE *fp = fopend (const_cast<char *>(fn), "catalogs", "r");

	s.clear();
	if (!fp)
	    return (false);
	while (fgets (buf, sizeof(buf), fp) != NULL)
	    if (dbline_candidate (buf) != 0)
		s += buf;
	fclose (fp);			/* BUGFIXES 41 */
	return (true);
}

/* whether op is of the type (ty_test, is_ss ...) */
static bool
is_a (Obj *op, OIType t)
{
	switch (t) {
	case OI_SOLSYS:   return (is_ssobj (op));
	case OI_DEEPSKY:  return (is_deepsky (op) != 0);
	case OI_EARTHSAT: return (is_type (op, EARTHSATM));
	case OI_STELLAR:  return (is_type (op, FIXEDM) && !is_deepsky (op));
	case OI_BINARIES: return (is_type (op, BINARYSTARM));
	case OI_ALL:	  break;
	}
	return (true);
}

void
ObjIndex::newlist (OIType t)
{
	DupName *dnp;
	int ndn = db_dups (&dnp);

	list.clear();
	for (int i = 0; i < ndn; i++)
	    if (is_a (dnp[i].op, t))
		list.push_back (dnp[i]);
}

int
ObjIndex::search (const std::string &glob)
{
	int flags = 0;

#if defined(FNM_CASEFOLD)       /* GNU extension only */
	flags |= FNM_CASEFOLD;
#endif
	/* start from top if new string, else resume from last */
	if (glob != last_str) {
	    last_idx = -1;
	    last_str = glob;
	}
	for (size_t i = 0; i < list.size(); i++) {
	    int idx = (int)((size_t)(last_idx + 1 + (int)i) % list.size());
	    if (!fnmatch (glob.c_str(), list[(size_t)idx].nm, flags))
		return (last_idx = idx);
	}
	return (-1);
}
