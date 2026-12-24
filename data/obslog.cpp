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
/* obslog.cpp: see obslog.h.  67: moved here from GUI/xephem/obslog.cpp.
 */
#include <errno.h>
#include <fnmatch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <algorithm>
#include <iterator>

#include "datatable.h"
#include "host.h"
#include "patchlevel.h"
#include "preferences.h"
#include "xedata.h"
#include "obslog.h"

const LogField logfields[] = {
    {1, "Automatically defined fields:", NULL},
    {0, "Object", NULL},
    {0, "Location", NULL},
    {0, "Local Date", "Date"},
    {0, "Local Time", "Time"},
    {0, "UTC Date", "UTCDate"},
    {0, "UTC Time", "UTCTime"},
    {0, "JD", "JD"},
    {0, "H JD", "HJD"},
    {0, "Constel", NULL},
    {0, "Latitude", NULL},
    {0, "Longitude", NULL},
    {0, "RA 2000", "RA2000"},
    {0, "Dec 2000", "Dec2000"},
    {0, "Altitude", NULL},
    {0, "Azimuth", NULL},
    {0, "Airmass", NULL},
    {0, "Moon sep", "MoonSep"},
    {0, "Moon alt", "MoonAlt"},
    {0, "Moon phase", "MoonPhase"},
    {0, "Sun alt", "SunAlt"},
    {0, "Elongation", NULL},
    {1, "User defined fields:", NULL},
    {0, "Telescope", NULL},
    {0, "Camera", NULL},
    {0, "Eyepiece", NULL},
    {0, "Filter", NULL},
    {0, "Seeing", NULL},
    {0, "Transparency", NULL},
    {0, "User 1", "User1"},
    {0, "User 2", "User2"},
};
static_assert (std::size(logfields) == LOG_NFLDS, "logfields");

namespace {

const char lbfn[] = "xelogbook.xml";	/* logbook file name */
const char lbtag[] = "xelogbook";	/* outter xml tag for logbook */
const char lbetag[] = "logentry";	/* tag for each entry */
const char ntag[] = "Notes";		/* tag for notes */
const double lbver = 1.1;		/* logbook version attr */
const int NHEAD = 4;			/* lines that headings() makes */

/* in XML, & and < are not themselves (BUGFIXES 55) */
std::string
xml (const std::string &s)
{
	return (entityXML (const_cast<char *>(s.c_str())));
}

/* the XML text of the element of ep with this tag, or NULL */
const char *
child (XMLEle *ep, const char *tag)
{
	for (XMLEle *e = nextXMLEle (ep, 1); e != NULL; e = nextXMLEle (ep, 0))
	    if (!strcmp (tag, tagXMLEle (e)))
		return (pcdataXMLEle (e));
	return (NULL);
}

/* return str as a double, noting especially dates and sexagesimal angles
 */
double
numeric (const char *str)
{
	const char *lslash = strchr (str, '/');
	const char *rslash = strrchr (str, '/');

	if (lslash && rslash && lslash != rslash) {
	    /* 2 distinct /'s so figure it's a date in user's preferred format*/
	    double d = 0; int m = 0, y = 0;
	    f_sscandate (str, pref_get(PREF_DATE_FORMAT), &m, &d, &y);
	    return (y + (m*32 + d)/416);	/* ordinal */
	} else {
	    double v = 0;
	    f_scansexa (str, &v);
	    return (v);
	}
}

/* a wildcard match */
bool
glob (const char *pattern, const char *str)
{
	int flags = 0;
#if defined(FNM_CASEFOLD)	/* GNU extension only */
	flags |= FNM_CASEFOLD;
#endif
	return (!fnmatch (pattern, str, flags));
}

/* return whether str matches pattern.
 * if pattern starts with < or > treat things numerically, else treat as
 * a wildcard match.
 */
bool
matches1 (const char *pattern, const char *str)
{
	if (pattern[0] == '<')
	    return (numeric (str) < numeric (pattern+1));
	if (pattern[0] == '>')
	    return (numeric (str) > numeric (pattern+1));
	return (glob (pattern, str));
}

/* s in a column w wide */
std::string
column (const char *s, int w)
{
	std::string r (s);

	r.resize ((size_t)w, ' ');
	return (r + " ");
}

} // namespace

ObsLog::~ObsLog ()
{
	if (root)
	    delXMLEle (root);
}

/* find the value of a field given its xml tag */
std::string &
ObsLog::fld (const char *tag)
{
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (strcmp (tag, logfields[i].tag()) == 0)
		return (value[i]);
	printf ("Obslog bug: no such tag: %s\n", tag);
	abort();
}

void
ObsLog::setObj (Now *np, Obj *op, const char *site)
{
	/* set tags from Now */
	double lmjd = mjd - tz/24.0;
	char buf[64];

	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(lmjd));
	fld ("Date") = buf;
	fs_time (buf, mjd_hr(lmjd));
	fld ("Time") = buf;
	fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd));
	fld ("UTCDate") = buf;
	fs_time (buf, mjd_hr(mjd));
	fld ("UTCTime") = buf;
	snprintf (buf, sizeof(buf), "%13.5f", mjd+MJD0);
	fld ("JD") = buf;
	fs_dms_angle (buf, lat);
	fld ("Latitude") = buf;
	fs_dms_angle (buf, -lng);       /* + west */
	fld ("Longitude") = buf;

	/* set tags from Obj op */
	double e = epoch == EOD ? mjd : epoch;
	double ra, dec, sep;
	double hdiff, am;
	Obj *fop;

	fld ("Object") = op->o_name;
	if (site)
	    fld ("Location") = site;

	/* skip the abbreviation; the original put the site here (BUGFIXES 54) */
	fld ("Constel") = cns_name (cns_pick (op->s_ra, op->s_dec, e)) + 5;

	ra = op->s_ra;
	dec = op->s_dec;
	if (epoch == EOD)
	    ap_as (np, e, &ra, &dec);
	precess (e, J2000, &ra, &dec);
	fs_sexa (buf, radhr(ra), 4, 36000);
	fld ("RA2000") = buf;
	fs_sexa (buf, raddeg(dec), 4, 3600);
	fld ("Dec2000") = buf;

	fs_sexa (buf, raddeg(op->s_alt), 4, 3600);
	fld ("Altitude") = buf;
	fs_sexa (buf, raddeg(op->s_az), 4, 3600);
	fld ("Azimuth") = buf;

	heliocorr (mjd+MJD0, ra, dec, &hdiff);
	snprintf (buf, sizeof(buf), "%13.5f", mjd+MJD0 - hdiff);
	fld ("HJD") = buf;

	airmass (op->s_alt, &am);
	snprintf (buf, sizeof(buf), "%.4f", am);
	fld ("Airmass") = buf;

	fop = db_basic (MOON);
	dm_separation (op, fop, &sep);
	fs_sexa (buf, raddeg(sep), 4, 3600);
	fld ("MoonSep") = buf;
	fs_sexa (buf, raddeg(fop->s_alt), 4, 3600);
	fld ("MoonAlt") = buf;
	snprintf (buf, sizeof(buf), "%10.1f", fop->s_phase);
	fld ("MoonPhase") = buf;

	fop = db_basic (SUN);
	fs_sexa (buf, raddeg(fop->s_alt), 4, 3600);
	fld ("SunAlt") = buf;

	if (op->o_type != EARTHSAT) {
	    snprintf (buf, sizeof(buf), "%10.1f", op->s_elong);
	    fld ("Elongation") = buf;
	} else
	    fld ("Elongation") = " ";
}

/* add the current logbook settings to logbook in the private dir */
bool
ObsLog::add (std::string &msg)
{
	std::string fn = std::string (xehost().privateDir()) + "/" + lbfn;
	std::string cltag = std::string ("</") + lbtag + ">\n";	/* need closing tag */
	FILE *fp;

	/* open or create */
	fp = fopenh (fn.c_str(), "r+");
	if (fp) {
	    /* found existing log, skip to just before closing tag */
	    char buf[1024];
	    long offset = ftell (fp);
	    while (fgets (buf, sizeof(buf), fp)) {
		if (cltag == buf)
		    break;
		offset = ftell (fp);
	    }
	    if (feof(fp) || ferror(fp)) {
		msg = "Can not find " + cltag;
		fclose (fp);
		return (false);
	    }
	    fseek (fp, offset, SEEK_SET);
	} else {
	    /* no log, create */
	    if (errno != ENOENT || !(fp = fopenh (fn.c_str(), "w"))) {
		msg = fn + ":\n " + syserrstr();
		return (false);
	    }
	    fprintf (fp, "<?xml version='1.0'?>\n");
	    fprintf (fp, "<%s version='%g'>\n", lbtag, lbver);
	}

	/* write new entry, notes are special */
	fprintf (fp, "    <%s>\n", lbetag);
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (!logfields[i].justlabel)
		fprintf (fp, "        <%s>%s</%s>\n", logfields[i].tag(), xml (value[i]).c_str(), logfields[i].tag());
	fprintf (fp, "        <%s>\n%s\n        </%s>\n", ntag, xml (notes).c_str(), ntag);
	fprintf (fp, "    </%s>\n", lbetag);

	/* finished */
	fprintf (fp, "%s", cltag.c_str());
	bool ok = !ferror (fp);
	ok = fclose (fp) == 0 && ok;
	msg = ok ? "Added new log entry" : fn + ":\n" + syserrstr();
	return (ok);
}

/* read the existing log book and list all entries matching the selected fields.
 */
bool
ObsLog::list (std::string &txt, std::string &msg)
{
	std::string fn = std::string (xehost().privateDir()) + "/" + lbfn;
	char buf[2048];

	/* open and read in the xml log */
	FILE *fp = fopenh (fn.c_str(), "r");
	if (!fp) {
	    msg = fn + ":\n" + syserrstr();
	    return (false);
	}
	LilXML *lp = newLilXML();
	XMLEle *r = readXMLFile (fp, lp, buf);
	fclose (fp);
	delLilXML (lp);
	if (!r) {
	    msg = fn + ":\n" + buf;
	    return (false);
	}
	if (strcmp (tagXMLEle (r), lbtag)) {
	    delXMLEle (r);
	    msg = fn + ":\nNot an XEphem log file";
	    return (false);
	}

	/* scan each entry to create new matches list */
	if (root)
	    delXMLEle (root);
	root = r;
	matches.clear();
	for (XMLEle *ep = nextXMLEle (root, 1); ep != NULL; ep = nextXMLEle (root, 0))
	    if (match (ep))
		matches.push_back (ep);

	/* sort by the key, use Object if none set; those without it first */
	const char *srchtag = "Object";
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (!logfields[i].justlabel && key[i]) {
		srchtag = logfields[i].tag();
		break;
	    }
	std::stable_sort (matches.begin(), matches.end(), [srchtag] (XMLEle *e1, XMLEle *e2) {
	    const char *s1 = child (e1, srchtag), *s2 = child (e2, srchtag);
	    if (!s1 || !s2)
		return (!s1 && s2);
	    return (strnncmp (const_cast<char *>(s1), const_cast<char *>(s2)) < 0);
	});

	/* print headings and figure column widths, then each entry */
	int colw[LOG_NFLDS];
	txt.clear();
	headings (txt, colw);
	for (XMLEle *ep : matches)
	    entry (ep, txt, colw);
	return (true);
}

/* print list header.
 * N.B. number of lines added here is NHEAD
 */
void
ObsLog::headings (std::string &txt, int colw[]) const
{
	time_t t;

	/* find max col length, label length is a min width */
	for (int j = 0; j < LOG_NFLDS; j++) {
	    colw[j] = (int)strlen (logfields[j].label);
	    if (logfields[j].justlabel || !listed[j])
		continue;
	    for (XMLEle *e : matches)
		for (XMLEle *ep = nextXMLEle (e, 1); ep != NULL; ep = nextXMLEle (e, 0))
		    if (!strcmp (logfields[j].tag(), tagXMLEle (ep)))
			colw[j] = std::max (colw[j], (int)strlen (pcdataXMLEle (ep)));
	}

	/* print col heading; ctime has a \n too */
	time (&t);
	txt += std::string ("XEphem ") + PATCHLEVEL + " Observers Log Book printed " + ctime (&t) + "\n";
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (!logfields[i].justlabel && listed[i])
		txt += column (logfields[i].label, colw[i]);
	txt += "\n";
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (!logfields[i].justlabel && listed[i])
		txt += column (std::string ((size_t)std::min (colw[i], 46), '-').c_str(), colw[i]);
	txt += "\n";
}

/* add one entry from ep to txt */
void
ObsLog::entry (XMLEle *ep, std::string &txt, const int colw[]) const
{
	XMLEle *n = NULL;

	/* show each selected list field, but just find notes for later */
	for (XMLEle *e = nextXMLEle (ep, 1); e != NULL; e = nextXMLEle (ep, 0)) {
	    if (!strcmp (ntag, tagXMLEle (e))) {
		n = e;
		continue;
	    }
	    for (int i = 0; i < LOG_NFLDS; i++)
		if (!logfields[i].justlabel && listed[i] && !strcmp (logfields[i].tag(), tagXMLEle (e)))
		    txt += column (pcdataXMLEle (e), colw[i]);
	}
	txt += "\n";

	/* append notes if exists and wanted: preceed each line with indent and # */
	if (listnotes && n && pcdatalenXMLEle (n) > 0) {
	    std::string s (pcdataXMLEle (n));
	    txt += "  # ";
	    for (size_t i = 0; i < s.size(); i++) {
		txt += s[i];
		if (i + 1 < s.size() && s[i] == '\n')
		    txt += "  # ";
	    }
	    if (s.back() != '\n')
		txt += "\n";
	}
}

/* whether the given logentry satisfies all the search keys */
bool
ObsLog::match (XMLEle *ep) const
{
	for (XMLEle *e = nextXMLEle (ep, 1); e != NULL; e = nextXMLEle (ep, 0))
	    for (int i = 0; i < LOG_NFLDS; i++)
		if (!logfields[i].justlabel && search[i] && !strcmp (tagXMLEle (e), logfields[i].tag()) &&
					!matches1 (value[i].c_str(), pcdataXMLEle (e)))
		    return (false);

	/* all ok so far, now depends on notes if using it */
	if (searchnotes) {
	    XMLEle *n = findXMLEle (ep, ntag);
	    return (n && glob (notes.c_str(), pcdataXMLEle (n)));
	}
	return (true);
}

bool
ObsLog::at (int line, Now *np, Obj &o) const
{
	/* TODO accommodate notes */
	line -= NHEAD;
	if (listnotes || line < 0 || (size_t)line >= matches.size())
	    return (false);

	/* pull out ra/dec, build Obj for mark */
	XMLEle *r = findXMLEle (matches[(size_t)line], "RA2000"), *d = findXMLEle (matches[(size_t)line], "Dec2000");
	double ra = 0, dec = 0;
	if (!r || !d)
	    return (false);
	f_scansexa (pcdataXMLEle (r), &ra);
	memset (static_cast<void *>(&o), 0, sizeof(o));
	o.o_type = FIXED;
	o.f_RA = (float)hrrad(ra);
	f_scansexa (pcdataXMLEle (d), &dec);
	o.f_dec = (float)degrad(dec);
	o.f_epoch = J2000;
	obj_cir (np, &o);
	return (true);
}
