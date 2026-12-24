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
/* eyeps_w.cpp: see eyeps_w.h.  56, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "astro.h"
#include "host.h"
#include "lilxml.h"
#include "preferences.h"
#include "xedata.h"
#include "eyeps_w.h"
#include "viewres_w.h"

#define	MXSCALE degrad(90)	/* max angle to show */
#define	LOSCALE	degrad(1./60)	/* rads/step at low end */
#define	HISCALE	degrad(10./60)	/* rads/step at hi end */
#define	CHSCALE degrad(10.)	/* where they switch */
#define	SCALEMAX	((int)(CHSCALE/LOSCALE + (MXSCALE-CHSCALE)/HISCALE))

/* telrad circle diameters, degrees */
static const double telrad_sz[] = {.5, 2., 4.};

const char Eyepieces::defsuffix[] = ".epd";
const char Eyepieces::possuffix[] = ".epp";

Eyepieces &
eyepieces ()
{
	static Eyepieces e;

	return (e);
}

static bool
confirm ()
{
	return (pref_get (PREF_CONFIRM) == PREF_CONFIRMON);
}

bool
Eyepieces::start ()
{
	if (up)
	    return (false);
	up = true;
	vr_bint ({"SkyEyep", "EyepW", "value"}, 50, wscale);
	vr_bint ({"SkyEyep", "EyepH", "value"}, 50, hscale);
	vr_bint ({"SkyEyep", "EyepA", "value"}, 0, pa);
	vr_bflag ({"SkyEyep", "Lock", "set"}, lock);
	vr_bflag ({"SkyEyep", "Telrad", "set"}, telrad);
	vr_bflag ({"SkyEyep", "Elliptical", "set"}, round);
	vr_bflag ({"SkyEyep", "Solid", "set"}, solid);
	vr_bres ({"SkyEyep", "EyePDefFile", "value"}, "", deffile);
	if (deffile.empty())
	    deffile = "eyepieces.epd";
	vr_bres ({"SkyEyep", "EyePPosFile", "value"}, "", posfile);
	if (posfile.empty())
	    posfile = "eyepieces.epp";
	(void) loadDefs (deffile);
	return (loadPos (posfile));
}

/* add one eyepiece with the current definition for the given location, 3 if telrad */
void
Eyepieces::add (int aamode, double azra, double altdec)
{
	int nnew = telrad ? 3 : 1;

	while (--nnew >= 0) {
	    SVEyePiece n;
	    n.azra = azra;
	    n.altdec = altdec;
	    n.aamode = aamode;
	    if (telrad) {
		n.eyepw = degrad(telrad_sz[nnew]);
		n.eyeph = degrad(telrad_sz[nnew]);
		n.eyepa = 0;
		n.round = 1;
		n.solid = 0;
	    } else {
		n.eyepw = angle (wscale);
		n.eyeph = angle (hscale);
		n.eyepa = degrad(pa);
		n.round = round;
		n.solid = solid;
	    }
	    placed.push_back (n);
	}
}

/* cos of how far ep's center is from the given location */
static double
csepTo (const SVEyePiece &ep, int aamode, double azra, double altdec)
{
	double L, l, csep;

	if (aamode == ep.aamode) {
	    L = ep.azra;
	    l = ep.altdec;
	} else
	    svv_other (xehost().now(), ep.altdec, ep.azra, ep.aamode, &l, &L);
	solve_sphere (azra-L, PI/2-l, sin(altdec), cos(altdec), &csep, NULL);
	return (csep);
}

static double
minrad (const SVEyePiece &ep)
{
	return ((ep.eyepw < ep.eyeph ? ep.eyepw : ep.eyeph)/2);
}

bool
Eyepieces::isOneHere (int aamode, double azra, double altdec) const
{
	for (const SVEyePiece &ep : placed)
	    if (acos(csepTo (ep, aamode, azra, altdec)) < minrad (ep))
		return (true);
	return (false);
}

/* delete eyepiece that most closely covers the given location */
void
Eyepieces::del (int aamode, double azra, double altdec)
{
	double maxcsep = 0;
	size_t mini = placed.size();

	for (size_t i = 0; i < placed.size(); i++) {
	    double csep = csepTo (placed[i], aamode, azra, altdec);
	    if (csep > maxcsep) {
		maxcsep = csep;
		mini = i;
	    }
	}
	/* if actually under eyepiece, remove it */
	if (mini < placed.size() && maxcsep > cos(minrad (placed[mini])))
	    placed.erase (placed.begin() + (std::ptrdiff_t)mini);
}

int
Eyepieces::scaleMax ()
{
	return (SCALEMAX);
}

double
Eyepieces::angle (int v)
{
	double a = v*LOSCALE;

	if (a > CHSCALE)
	    a = CHSCALE + (a - CHSCALE)/LOSCALE*HISCALE;
	return (a);
}

bool
Eyepieces::scaleFor (double a, int &v)
{
	if (a > CHSCALE)
	    a = (a - CHSCALE)*LOSCALE/HISCALE + CHSCALE;
	int n = (int)(a/LOSCALE+.5);
	if (n > SCALEMAX) {
	    host_msg (1, "Sorry, scale only goes to %g", raddeg(MXSCALE));
	    return (false);
	}
	v = n < 1 ? 1 : n;
	return (true);
}

/* one m only: metres; " or i: inches; else millimetres */
static bool
metres (const std::string &s)
{
	size_t m = s.find ('m');

	return (m != std::string::npos && s.rfind ('m') == m);
}

static bool
inches (const std::string &s)
{
	return (s.find ('"') != std::string::npos || s.find ('i') != std::string::npos);
}

std::string
Eyepieces::calc1 (const std::string &fls, const std::string &fps)
{
	double fl = atof (fls.c_str()), fp = atof (fps.c_str());
	size_t m = fps.find ('m');
	char buf[32];

	if (fl == 0)
	    return ("");
	if (metres (fls))
	    fl *= 1e3;		/* m to mm */
	else if (inches (fls))
	    fl *= 25.4;		/* inches to mm */
	if (m != std::string::npos && fps.rfind ('m') != m)
	    fp *= 1e3;		/* mm to um */
	else if (inches (fps))
	    fp *= 25.4e3;	/* inches to um */
	fs_sexa (buf, 206*fp/fl/3600., 3, 36000);
	return (buf);
}

std::string
Eyepieces::calc2 (const std::string &afovs, const std::string &efls, const std::string &mfls)
{
	double afov = atof (afovs.c_str()), efl = atof (efls.c_str()), mfl = atof (mfls.c_str());
	char buf[32];

	if (efl <= 0)
	    return ("");
	if (metres (mfls))
	    mfl *= 1e3;
	else if (inches (mfls))
	    mfl *= 25.4;
	fs_sexa (buf, afov*efl/mfl, 3, 36000);
	return (buf);
}

/* fopend's name argument may not be const */
static FILE *
opend (const std::string &fn, const char *sub, const char *how)
{
	std::string n = fn;

	return (fopend (&n[0], sub, how));
}

/* the XML file's root element if it is what; NULL: it has said why */
static XMLEle *
readRoot (const std::string &fn, const char *what, const char *kind)
{
	char msg[1024];
	FILE *fp = opend (fn, "auxil", "r");

	if (!fp)
	    return (NULL);			/* already informed user */
	msg[0] = '\0';
	LilXML *xp = newLilXML ();
	XMLEle *root = readXMLFile (fp, xp, msg);
	fclose (fp);
	delLilXML (xp);
	if (!root) {
	    host_msg (1, "%s: %s", fn.c_str(), msg[0] ? msg : "bad format");
	    return (NULL);
	}
	if (strcmp (tagXMLEle(root), what)) {
	    host_msg (1, "%s: not an %s file", fn.c_str(), kind);
	    delXMLEle (root);
	    return (NULL);
	}
	return (root);
}

bool
Eyepieces::loadDefs (const std::string &fn)
{
	XMLEle *root = readRoot (fn, "EyepieceDefinitions", "Eyepieces");

	if (!root)
	    return (false);
	favs.clear();
	for (XMLEle *ep = nextXMLEle(root,1); ep != NULL; ep = nextXMLEle(root,0)) {
	    if (strcmp (tagXMLEle(ep), "eyepiece"))
		continue;
	    FavEyeP f;
	    f.name = std::string (pcdataXMLEle(ep)).substr (0, MAXNAME - 1);
	    f.isE = atoi(findXMLAttValu(ep,"isElliptical"));
	    f.isS = atoi(findXMLAttValu(ep,"isSolid"));
	    f.w = degrad(atof(findXMLAttValu(ep,"width")));
	    f.h = degrad(atof(findXMLAttValu(ep,"height")));
	    favs.push_back (f);
	}
	if (confirm())
	    host_msg (1, "Read %d definitions from %s", (int)favs.size(), fn.c_str());
	delXMLEle (root);
	return (true);
}

void
Eyepieces::saveDefs (const std::string &fn)
{
	FILE *fp = opend (fn, NULL, "w");

	if (!fp)
	    return;			/* already informed user */
	fprintf (fp, "<EyepieceDefinitions>\n");
	for (const FavEyeP &f : favs)
	    fprintf (fp, "  <eyepiece width='%g' height='%g' isElliptical='%d' isSolid='%d'>%s</eyepiece>\n",
		    raddeg(f.w), raddeg(f.h), f.isE, f.isS, f.name.c_str());
	fprintf (fp, "</EyepieceDefinitions>\n");
	fclose (fp);
	if (confirm())
	    host_msg (1, "Wrote %d definitions to %s", (int)favs.size(), fn.c_str());
}

bool
Eyepieces::loadPos (const std::string &fn)
{
	XMLEle *root = readRoot (fn, "EyepiecePlacements", "Eyepiece Placements");

	if (!root)
	    return (false);
	placed.clear();
	for (XMLEle *ep = nextXMLEle(root,1); ep != NULL; ep = nextXMLEle(root,0)) {
	    if (strcmp (tagXMLEle(ep), "placement"))
		continue;
	    SVEyePiece n;
	    n.altdec = atof(findXMLAttValu(ep,"altdec"));
	    n.azra   = atof(findXMLAttValu(ep,"azra"));
	    n.aamode = (int)atof(findXMLAttValu(ep,"aamode"));
	    n.eyepw  = atof(findXMLAttValu(ep,"width"));
	    n.eyeph  = atof(findXMLAttValu(ep,"height"));
	    n.eyepa  = atof(findXMLAttValu(ep,"angle"));
	    n.round  = atoi(findXMLAttValu(ep,"isRound"));
	    n.solid  = atoi(findXMLAttValu(ep,"isSolid"));
	    placed.push_back (n);
	}
	if (confirm())
	    host_msg (1, "Read %d eyepiece placements from %s", (int)placed.size(), fn.c_str());
	delXMLEle (root);
	return (true);
}

void
Eyepieces::savePos (const std::string &fn)
{
	FILE *fp = opend (fn, NULL, "w");

	if (!fp)
	    return;			/* already informed user */
	fprintf (fp, "<EyepiecePlacements>\n");
	for (const SVEyePiece &e : placed) {
	    fprintf (fp, "  <placement altdec='%g' azra='%g' aamode='%d'", e.altdec, e.azra, e.aamode);
	    fprintf (fp, " width='%g' height='%g' angle='%g'", e.eyepw, e.eyeph, e.eyepa);
	    fprintf (fp, " isRound='%d' isSolid='%d' />\n", e.round, e.solid);
	}
	fprintf (fp, "</EyepiecePlacements>\n");
	fclose (fp);
	if (confirm())
	    host_msg (1, "Wrote %d eyepiece placements to %s", (int)placed.size(), fn.c_str());
}
