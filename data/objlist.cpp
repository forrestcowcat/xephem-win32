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
/* objlist.cpp: see objlist.h.  67: moved here from GUI/xephem/skylist.cpp.
 */
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <iterator>

#include "strfill.h"
#include "astro.h"
#include "preferences.h"
#include "patchlevel.h"
#include "xedata.h"
#include "skydraw.h"
#include "objlist.h"

#define	ATLASLEN	30	/* room for atlas info */

namespace {

/* all info about one object, including some things not in an Obj */
struct ObjInfo {
    Obj *op;			/* Obj */
    RiseSet rs;			/* rise/set info */
    double glat, glng;		/* galactic lat/long */
    double eclat, eclng;	/* ecliptic lat/long */
    double ha;			/* hour angle */
    double Z;			/* airmass */
    double sep;			/* from the Data Table's separation object */
    const char *cns;		/* constellation name */
    const char *desc;		/* description */
    char ura[ATLASLEN];		/* Uranometria page number */
    char u2k[ATLASLEN];		/* Uranometria 200 page number */
    char msa[ATLASLEN];		/* Millennium Star Atlas page number */
};

/* handy "no rise/set" test */
#define NORS (RS_ERROR|RS_CIRCUMPOLAR|RS_NEVERUP)

typedef const ObjInfo &I;

int
spaceship (double diff)
{
	return (diff < 0 ? -1 : diff > 0 ? 1 : 0);
}

/* those without the information go to the end of the list */
template<class F> int
known (bool has1, bool has2, F f)
{
	if (has1)
	    return (has2 ? f() : -1);
	return (has2 ? 1 : 0);
}

int
rise (I a, I b, double x, double y)
{
	return (known (!(a.rs.rs_flags & (RS_NORISE|NORS)), !(b.rs.rs_flags & (RS_NORISE|NORS)), [&] { return (spaceship (x - y)); }));
}

int
setting (I a, I b, double x, double y)
{
	return (known (!(a.rs.rs_flags & (RS_NOSET|NORS)), !(b.rs.rs_flags & (RS_NOSET|NORS)), [&] { return (spaceship (x - y)); }));
}

int
transit (I a, I b, double x, double y)
{
	const int no = RS_ERROR|RS_NEVERUP|RS_NOTRANS;

	return (known (!(a.rs.rs_flags & no), !(b.rs.rs_flags & no), [&] { return (spaceship (x - y)); }));
}

int
solsys (I a, I b, double x, double y)
{
	return (known (is_ssobj (a.op), is_ssobj (b.op), [&] { return (spaceship (x - y)); }));
}

bool
spect (const Obj *op)
{
	return (is_type (op, FIXEDM) && op->f_class != 'G' && op->f_spect[0]);
}

/* compare by objlist_keys[k], as qsort() wants */
int
compare (int k, I a, I b)
{
	const Obj *p = a.op, *q = b.op;

	switch (k) {
	case 0: return (strnncmp (a.op->o_name, b.op->o_name));
	case 1: return (strcmp (a.desc, b.desc));
	case 2: return (strcmp (a.cns, b.cns));
	case 3: return (spaceship (p->s_ra - q->s_ra));
	case 4: return (spaceship (a.ha - b.ha));
	case 5: return (spaceship (p->s_dec - q->s_dec));
	case 6: return (spaceship (p->s_az - q->s_az));
	case 7: return (spaceship (q->s_alt - p->s_alt));
	case 8: return (-spaceship (q->s_alt - p->s_alt));
	case 9: return (spaceship (a.Z - b.Z));
	case 10: return (known (spect (p), spect (q), [&] { return (strncmp (p->f_spect, q->f_spect, sizeof(p->f_spect))); }));
	case 11: return (spaceship (q->s_size - p->s_size));
	case 12: return (spaceship (get_mag (p) - get_mag (q)));
	case 13: return (spaceship (q->s_elong - p->s_elong));
	case 14: return (solsys (a, b, p->s_hlat, q->s_hlat));
	case 15: return (solsys (a, b, p->s_hlong, q->s_hlong));
	case 16: return (spaceship (a.glat - b.glat));
	case 17: return (spaceship (a.glng - b.glng));
	case 18: return (spaceship (a.eclat - b.eclat));
	case 19: return (spaceship (a.eclng - b.eclng));
	case 20: return (solsys (a, b, p->s_edist, q->s_edist));
	case 21: return (solsys (a, b, p->s_sdist, q->s_sdist));
	case 22: return (strcmp (a.ura, b.ura));
	case 23: return (strcmp (a.u2k, b.u2k));
	case 24: return (strcmp (a.msa, b.msa));
	case 25: return (rise (a, b, a.rs.rs_risetm, b.rs.rs_risetm));
	case 26: return (rise (a, b, a.rs.rs_riseaz, b.rs.rs_riseaz));
	case 27: return (transit (a, b, a.rs.rs_trantm, b.rs.rs_trantm));
	case 28: return (transit (a, b, a.rs.rs_tranalt, b.rs.rs_tranalt));
	case 29: return (setting (a, b, a.rs.rs_settm, b.rs.rs_settm));
	case 30: return (setting (a, b, a.rs.rs_setaz, b.rs.rs_setaz));
	case 31: return (spaceship (a.sep - b.sep));
	default: return (0);
	}
}

/* ".edb" format: just each db object */
void
edbfmt (const std::vector<ObjInfo> &info, std::string &txt)
{
	char lbuf[256];

	for (I i : info) {
	    db_write_line (i.op, lbuf);
	    txt += lbuf;
	    txt += '\n';
	}
}

/* ".txt" format: circumstances, column headings, dashes and a line for each: name, Data Table columns, description */
void
txtfmt (Now *np, std::vector<ObjInfo> &info, const ObjListTable &t, std::string &txt)
{
	static const char dashes[] = "--------------------------";
	char tsbuf[64], buf[256];
	double tmp;

	/* summarize the current circumstances */
	mjd_year (epoch == EOD ? mjd : epoch, &tmp);
	fs_timestamp (np, tsbuf);
	snprintf (buf, std::size(buf), "XEphem %s Sky List: %s %s place, Epoch %7.2f, %s\n", PATCHLEVEL,
	    pref_get (PREF_EQUATORIAL) == PREF_TOPO ? "Topocentric" : "Geocentric", epoch == EOD ? "Apparent" : "Mean", tmp, tsbuf);
	txt = buf;

	/* column heading spacing based on size of data: that of the first object */
	for (int lineno = -2; lineno < (int)info.size(); lineno++) {
	    ObjInfo *lp = &info[lineno < 0 ? 0 : (size_t)lineno];

	    if (lineno == -2)
		snprintf (buf, std::size(buf), "%-*s", MAXNM-1, "Name");
	    else if (lineno == -1)
		snprintf (buf, std::size(buf), "%.*s", MAXNM-1, dashes);
	    else
		snprintf (buf, std::size(buf), "%-*.*s", MAXNM-1, MAXNM-1, lp->op->o_name);
	    txt += buf;

	    for (int c = 0; c < t.ncols; c++) {
		char dbbuf[64];
		if (t.format (np, lp->op, &lp->rs, c, dbbuf))
		    continue;
		int f = (int)strlen (dbbuf), h;		/* width of field, of heading */
		if (lineno == -2) {
		    t.header (c, dbbuf);
		    h = (int)strlen (dbbuf);
		    snprintf (buf, std::size(buf), " %*s%-*s", (f-h)/2, "", f-(f-h)/2, dbbuf);
		} else if (lineno == -1)
		    snprintf (buf, std::size(buf), " %.*s", f, dashes);
		else
		    snprintf (buf, std::size(buf), " %s", dbbuf);
		txt += buf;
	    }

	    if (lineno == -2)
		txt += " Type\n";
	    else if (lineno == -1)
		txt += std::string (" ") + std::string (dashes, 4) + "\n";
	    else
		txt += std::string (" ") + lp->desc + "\n";
	}
}

} // namespace

const ObjListKey objlist_keys[] = {
    {"Name",   "Name"},		{"Type",   "Type"},		{"Cns",    "Constellation"},	{"RA",     "Right Asc"},
    {"HA",     "Hour angle"},	{"Dec",    "Declination"},	{"Az",     "Azimuth"},		{"Alt",    "Altitude"},
    {"Zenith", "Zenith"},	{"Air",    "Air mass"},		{"Spect",  "Spect class"},	{"Size",   "Size"},
    {"Mag",    "Magnitude"},	{"Elong",  "Elongation"},	{"HLat",   "Helio lat"},	{"HLong",  "Helio long"},
    {"GLat",   "Galactic lat"},	{"GLong",  "Galactic long"},	{"EcLat",  "Ecliptic lat"},	{"EcLong", "Ecliptic long"},
    {"EaDst",  "Earth dist"},	{"SnDst",  "Sun dist"},		{"Urano",  "Uranometria"},	{"Uran2k", "Uranom 2000"},
    {"MillSA", "Millennium"},	{"RisTm",  "Rise time"},	{"RisAz",  "Rise azimuth"},	{"TrnTm",  "Transit time"},
    {"TrnAlt", "Transit alt"},	{"SetTm",  "Set time"},		{"SetAz",  "Set azimuth"},	{"Sep",    "Separation"},
};
const int objlist_nkeys = (int)std::size(objlist_keys);

void
objlist_make (Now *np, ObjF *fs, int nfs, const std::vector<int> &order, bool edb, const ObjListTable &t, ObjListOut &o)
{
	std::vector<ObjInfo> info;
	double e = epoch == EOD ? mjd : epoch;
	DBScan dbs;
	Obj *op;

	/* scan db for all objects on Sky screen, add to list */
	for (db_scaninit (&dbs, ALLM, fs, nfs); (op = db_scan (&dbs)) != NULL; ) {
	    if (!(op->o_flags & OBJF_ONSCREEN))
		continue;

	    ObjInfo i;
	    i.op = op;

	    /* add supporting info for sorts */
	    t.riset (np, op, &i.rs);
	    i.cns = cns_name (cns_pick (op->s_ra, op->s_dec, e));
	    eq_gal (e, op->s_ra, op->s_dec, &i.glat, &i.glng);
	    eq_ecl (e, op->s_gaera, op->s_gaedec, &i.eclat, &i.eclng);
	    airmass (op->s_alt, &i.Z);
	    i.desc = obj_description (op);
	    radec2ha (np, op->s_ra, op->s_dec, &i.ha);
	    i.sep = t.sep (op);
	    str_fill (i.ura, um_atlas (op->s_ra, op->s_dec), sizeof(i.ura));
	    str_fill (i.u2k, u2k_atlas (op->s_ra, op->s_dec), sizeof(i.u2k));
	    str_fill (i.msa, msa_atlas (op->s_ra, op->s_dec), sizeof(i.msa));
	    info.push_back (i);
	}

	/* sort as desired; equal ones stay as they were, as with glibc's qsort (Windows' would mix them) */
	std::stable_sort (info.begin(), info.end(), [&] (I a, I b) {
	    for (int k : order)
		if (int c = compare (k, a, b))
		    return (c < 0);
	    return (false);
	});

	o.n = (int)info.size();
	o.text.clear();
	o.header.clear();
	if (info.empty())
	    return;
	if (edb)
	    edbfmt (info, o.text);
	else {
	    txtfmt (np, info, t, o.text);
	    size_t nl = o.text.find ('\n') + 1;
	    o.header = o.text.substr (nl, o.text.find ('\n', nl) - nl);
	}
}

Obj *
objlist_at (const std::string &text, int pos, bool edb, ObjF *fs, int nfs, int *bol, std::string &name)
{
	DBScan dbs;
	Obj *op;

	/* find name at beginning of this line */
	if (pos < 0 || (size_t)pos > text.size())
	    return (NULL);
	for (; pos > 0; --pos)
	    if (text[(size_t)pos] == '\n') {
		pos++;
		break;
	    }
	*bol = pos;

	/* dig out pure object name */
	name = text.substr ((size_t)pos, MAXNM-1);
	if (edb)
	    name = name.substr (0, name.find (','));
	else {
	    name.erase (name.find_last_not_of (' ') + 1);
	    if (name.empty())
		return (NULL);
	}

	/* find object with name matching that at start of this line */
	for (db_scaninit (&dbs, ALLM, fs, nfs); (op = db_scan (&dbs)) != NULL; )
	    if (name == op->o_name)
		break;
	return (op);
}

int
objlist_line (const std::string &text, int bol)
{
	size_t nl = text.find ('\n', (size_t)bol);

	return ((int)(nl == std::string::npos ? text.size() : nl + 1) - bol);
}
