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
/* tools_w.cpp: see tools_w.h.  The functions keep their places and their order of doing things in
 * GUI/xephem; 63, requested by Forrest Cowcat.
 */
#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "favs_w.h"
#include "host.h"
#include "lilxml.h"
#include "mainmodel.h"
#include "tools_w.h"
#include "viewres_w.h"
#include "xedata.h"

#define MAXFLDNAM	32	/* longest allowed field name */
#define MAXLSTSTR	32	/* longest string we can list */
#define	COMMENT	'*'		/* comment character */

namespace {

/* a config file's top element, or none (the user knows why) */
class Config
{
    public:
	XMLEle *top = NULL;

	Config (const std::string &fn, const char *tag, const char *kind)
	{
	    FILE *fp = fopend (const_cast<char *>(fn.c_str()), NULL, "r");
	    char buf[1024];
	    if (!fp)
		return;
	    lp = newLilXML();
	    top = readXMLFile (fp, lp, buf);
	    fclose (fp);
	    if (!top)
		host_msg (1, "%s:\n%s", fn.c_str(), buf);
	    else if (strcmp (tagXMLEle (top), tag)) {
		host_msg (1, "Not a valid %s file", kind);
		delXMLEle (top);
		top = NULL;
	    }
	}
	~Config ()
	{
	    if (top)
		delXMLEle (top);
	    if (lp)
		delLilXML (lp);
	}
	Config (const Config &) = delete;
	Config &operator= (const Config &) = delete;
	/* the text of a sub element; false: there is none */
	bool
	text (const char *tag, std::string &s) const
	{
	    XMLEle *e = findXMLEle (top, tag);
	    s = e ? pcdataXMLEle (e) : "";
	    return (e != NULL);
	}
    private:
	LilXML *lp = NULL;
};

std::string
xml (const std::string &s)
{
	return (entityXML (const_cast<char *>(s.c_str())));	/* BUGFIXES 38 */
}

std::string
cut (const std::string &s, size_t n)
{
	return (s.substr (0, n - 1));
}

} // namespace

/* ---- broadcast.cpp ---- */

FieldHub &
fieldhub ()
{
	static FieldHub h;
	return (h);
}

void
FieldHub::selectionMode (bool on, bool solve)
{
	bool was = selecting(), wassolve = selectingSolve();

	nsel = std::max (nsel + (on ? 1 : -1), 0);
	if (!solve)
	    nsolve = std::max (nsolve + (on ? 1 : -1), 0);
	if (was != selecting() || wassolve != selectingSolve())
	    for (auto &f : modeChanged)
		f();
}

void
FieldHub::selected (const std::string &name)
{
	PlotTool &p = plottool();
	ListTool &l = listtool();
	SolveTool &s = solvetool();

	if (p.up && p.select)
	    p.selection (name);
	if (l.up && l.select)
	    l.selection (name);
	if (s.up && s.fields && s.insert)
	    s.insert ("\"" + name + "\"");
}

void
FieldHub::solveSelected ()
{
	static const char srchvname[] = "SolveValue";

	if (!selectingSolve())
	    return;
	if (!prog_isgood()) {
	    host_msg (0, "You must first successfully compile a search\nfunction before value may be selected.");
	    return;
	}
	if (plottool().up && plottool().select)
	    plottool().selection (srchvname);
	if (listtool().up && listtool().select)
	    listtool().selection (srchvname);
}

void
FieldHub::log (const std::string &name, const DtCell &c)
{
	if (!ison())
	    return;
	if (c.num) {
	    plottool().log (name, c.v);
	    solvetool().log (name, c.v);
	}
	listtool().log (name, c.s);
}

void
FieldHub::log (const std::string &name, const char *fmt, double v)
{
	DtCell c;

	if (!ison())
	    return;
	dc_double (c, fmt, v);
	log (name, c);
}

void
FieldHub::log (const std::string &name, double v, const char *s)
{
	DtCell c;

	dc_string (c, s);
	c.v = v;
	c.num = 1;
	log (name, c);
}

bool
FieldHub::ison () const
{
	return (solvetool().ison() || plottool().ison() || listtool().ison());
}

/* ---- plotmenu.cpp ---- */

PlotTool &
plottool ()
{
	static PlotTool t;
	return (t);
}

void
PlotTool::initRow ()
{
	char buf[32];

	next = Line();
	snprintf (buf, sizeof(buf), "P%02d", (int)lines.size() + 1);
	next.tag = buf;
	onY = false;
}

void
PlotTool::setSelect (bool on)
{
	if (on == select)
	    return;
	if (on) {
	    /* first turn off plotting, if on, while we change things */
	    turnOff();
	    lines.clear();
	    select = true;
	    fieldhub().selectionMode (true);
	    initRow();
	} else
	    stop();
	if (changed)
	    changed();
}

/* plt_stop_selecting */
void
PlotTool::stop ()
{
	next = Line();
	if (select) {
	    select = false;
	    fieldhub().selectionMode (false);
	}
}

void
PlotTool::add (const std::string &name)
{
	if (!onY) {
	    next.xn = cut (name, MAXFLDNAM);
	    onY = true;
	} else {
	    next.yn = cut (name, MAXFLDNAM);
	    lines.push_back (next);
	    if (lines.size() == TOOL_MAXPLT)
		stop();
	    else
		initRow();
	}
}

void
PlotTool::selection (const std::string &name)
{
	add (name);
	if (changed)
	    changed();
}

void
PlotTool::undo ()
{
	if (!select)
	    return;
	if (onY) {
	    /* clear x */
	    next.xn.clear();
	    onY = false;
	} else if (!lines.empty()) {
	    /* delete row and previous y */
	    next = lines.back();
	    next.yn.clear();
	    lines.pop_back();
	    onY = true;
	}
	if (changed)
	    changed();
}

void
PlotTool::log (const std::string &name, double v)
{
	if (!fp)
	    return;
	std::string n = cut (name, MAXFLDNAM);
	for (Line &l : lines) {
	    if (n == l.xn)
		l.xv = v;
	    if (n == l.yn)
		l.yv = v;
	}
}

void
PlotTool::record ()
{
	if (fp)
	    for (const Line &l : lines)
		(void) fprintf (fp, "%s,%.12g,%.12g\n", l.tag.c_str(), l.xv, l.yv);
}

std::string
PlotTool::fileName (std::string fn, const char *suffix)
{
	if (fn.find (suffix) == std::string::npos)
	    fn += suffix;
	return (fn);
}

bool
PlotTool::turnOn (const std::string &fn, const char *how)
{
	turnOff();
	fp = fopend (const_cast<char *>(fn.c_str()), NULL, how);
	if (fp && !title.empty())
	    (void) fprintf (fp, "* %s\n", title.c_str());
	return (fp != NULL);
}

void
PlotTool::turnOff ()
{
	if (fp) {
	    fclose (fp);
	    fp = NULL;
	}
}

bool
PlotTool::load (const std::string &fn)
{
	turnOff();
	setSelect (false);

	Config c (fn, "XEphemPlotConfig", "plot config");
	if (c.top) {
	    lines.clear();
	    initRow();
	    for (XMLEle *e = nextXMLEle (c.top, 1); e; e = nextXMLEle (c.top, 0))
		if (!strcmp (tagXMLEle (e), "plot") && lines.size() < TOOL_MAXPLT) {	/* BUGFIXES 39 */
		    next.tag = findXMLAttValu (e, "tag");
		    add (findXMLAttValu (e, "x"));
		    add (findXMLAttValu (e, "y"));
		}
	    (void) c.text ("title", title);
	    stop();
	}
	if (changed)
	    changed();
	return (c.top != NULL);
}

bool
PlotTool::save (const std::string &fn)
{
	setSelect (false);

	FILE *f = fopend (const_cast<char *>(fn.c_str()), NULL, "w");
	if (!f)
	    return (false);
	fprintf (f, "<XEphemPlotConfig>\n");
	fprintf (f, "  <title>%s</title>\n", xml (title).c_str());
	for (const Line &l : lines)
	    fprintf (f, "  <plot tag='%s' x='%s' y='%s' />\n", xml (l.tag).c_str(), xml (l.xn).c_str(), xml (l.yn).c_str());
	fprintf (f, "</XEphemPlotConfig>\n");
	fclose (f);
	return (true);
}

/* ---- listmenu.cpp ---- */

ListTool &
listtool ()
{
	static ListTool t;
	return (t);
}

ListTool::ListTool ()
{
	vr_bflag ({"List", "Headings", "set"}, headings);
	vr_bflag ({"List", "LaTex", "set"}, latex);
}

void
ListTool::setSelect (bool on)
{
	if (on == select)
	    return;
	if (on) {
	    turnOff();
	    fields.clear();
	    select = true;
	    fieldhub().selectionMode (true);
	} else
	    stop();
	if (changed)
	    changed();
}

void
ListTool::stop ()
{
	if (select) {
	    select = false;
	    fieldhub().selectionMode (false);
	}
}

void
ListTool::add (const std::string &name)
{
	Field f;

	f.name = cut (name, MAXFLDNAM);
	fields.push_back (f);
}

void
ListTool::selection (const std::string &name)
{
	add (name);
	if (changed)
	    changed();
}

void
ListTool::undo ()
{
	if (select && !fields.empty())
	    fields.pop_back();
	if (changed)
	    changed();
}

void
ListTool::log (const std::string &name, const char *s)
{
	if (!fp)
	    return;
	std::string n = cut (name, MAXFLDNAM);
	for (Field &f : fields)
	    if (n == f.name) {
		f.str = cut (s, MAXLSTSTR);
		break;
	    }
}

void
ListTool::record ()
{
	if (!fp)
	    return;
	/* print headings if this the first time */
	if (fresh) {
	    header();
	    fresh = false;
	}
	for (size_t i = 0; i < fields.size(); i++) {
	    (void) fprintf (fp, "  %-*s", fields[i].cw, fields[i].str.c_str());
	    if (latex && i + 1 < fields.size())
		(void) fprintf (fp, "&");
	}
	if (latex)
	    (void) fprintf (fp, "\\\\");
	(void) fprintf (fp, "\n");
	fflush (fp);	/* to allow monitoring */
}

/* lst_hdr: the title, the columns' widths, their headings: what is before and after the first '.' */
void
ListTool::header ()
{
	if (!title.empty())
	    (void) fprintf (fp, "%c %s\n", COMMENT, title.c_str());

	for (Field &f : fields) {
	    size_t l = f.str.size();
	    if (headings) {
		size_t dot = f.name.find ('.');
		if (dot != std::string::npos)
		    l = std::max (l, std::max (dot, f.name.size() - dot - 1));
		else
		    l = std::max (l, f.name.size());
	    }
	    f.cw = (int)l;
	}

	if (headings) {
	    bool any = false;
	    for (int row = 0; row < 2; row++) {
		for (size_t i = 0; i < fields.size(); i++) {
		    const std::string &n = fields[i].name;
		    size_t dot = n.find ('.');
		    std::string s = row == 0 ? n.substr (0, dot) : dot != std::string::npos ? n.substr (dot + 1) : "";
		    any = any || row == 0 || dot != std::string::npos;
		    fprintf (fp, "%c %-*s", i == 0 && !latex ? COMMENT : ' ', fields[i].cw, s.c_str());
		    if (latex && any && i + 1 < fields.size())
			fprintf (fp, "&");
		}
		if (latex && any)
		    fprintf (fp, "\\\\");
		fprintf (fp, "\n");
		any = false;
	    }
	}
	fflush (fp);	/* to allow monitoring */
}

bool
ListTool::turnOn (const std::string &fn, const char *how)
{
	turnOff();
	fp = fopenh ((std::string (xehost().privateDir()) + "/" + fn).c_str(), how);
	if (!fp)
	    host_msg (1, "%s:\n%s", fn.c_str(), syserrstr());
	fresh = true;	/* trigger fresh column headings */
	return (fp != NULL);
}

void
ListTool::turnOff ()
{
	if (fp) {
	    fclose (fp);
	    fp = NULL;
	}
}

bool
ListTool::load (const std::string &fn)
{
	turnOff();
	setSelect (false);

	Config c (fn, "XEphemListConfig", "list config");
	if (c.top) {
	    fields.clear();
	    for (XMLEle *e = nextXMLEle (c.top, 1); e; e = nextXMLEle (c.top, 0))
		if (!strcmp (tagXMLEle (e), "list"))
		    add (findXMLAttValu (e, "name"));
	    (void) c.text ("title", title);
	    headings = atoi (findXMLAttValu (c.top, "headings")) != 0;
	    latex = atoi (findXMLAttValu (c.top, "latex")) != 0;
	}
	if (changed)
	    changed();
	return (c.top != NULL);
}

bool
ListTool::save (const std::string &fn)
{
	setSelect (false);

	FILE *f = fopend (const_cast<char *>(fn.c_str()), NULL, "w");
	if (!f)
	    return (false);
	fprintf (f, "<XEphemListConfig headings='%d' latex='%d'>\n", headings, latex);
	fprintf (f, "  <title>%s</title>\n", xml (title).c_str());
	for (const Field &l : fields)
	    fprintf (f, "  <list name='%s'/>\n", xml (l.name).c_str());
	fprintf (f, "</XEphemListConfig>\n");
	fclose (f);
	return (true);
}

/* ---- srchmenu.cpp ---- */

const SolveTool::Goal SolveTool::goals[SolveTool::NGOALS] = {
    {"Find Maximum", "FindMax", "Solve for a time at which the Function experiences a local maxima"},
    {"Find Minimum", "FindMin", "Solve for a time at which the Function experiences a local minima"},
    {"Find 0", "Find0", "Solve for a time at which the Function evaluates to 0"},
    {"Binary", "Binary", "Step time along until the truth value of the Function changes"},
};

SolveTool &
solvetool ()
{
	static SolveTool t;
	return (t);
}

SolveTool::SolveTool ()
{
	memset (&S, 0, sizeof(S));
	vr_bres ({"Solve", "Function", "value"}, "", func);
	vr_bres ({"Solve", "Accuracy", "value"}, "0:00:30", acc);
	errs = " ";
	for (int i = 0; i < NGOALS; i++)
	    if (vr_flag ({"Solve", goals[i].name, "set"}))
		goal = i;
	for (int i = 0; i < NGOALS; i++)
	    vr_bpick ({"Solve", goals[i].name, "set"}, goal, i);
	getLimit();
}

/* get_tmlimit */
void
SolveTool::getLimit ()
{
	f_scansexa (acc.c_str(), &S.tmlimit);
}

void
SolveTool::setFields (bool on)
{
	if (on == fields)
	    return;
	fields = on;
	fieldhub().selectionMode (on, true);
	if (changed)
	    changed();
}

void
SolveTool::setGoal (int g)
{
	/* better turn off searching if changing the search function! */
	if (g != goal && active)
	    setActive (false);
	goal = g;
	if (changed)
	    changed();
}

void
SolveTool::setActive (bool on)
{
	active = false;
	if (on) {
	    /* insure there is a valid function and goal algorithm selected */
	    if (!prog_isgood() || goal < 0)
		host_msg (1, "You must first successfully compile a search Function and\n"
					" select a Goal algorithm before searching may be enabled.");
	    else {
		S.tmscalled = 0;
		/* as a courtesy turn off the field selection mechanism if it's on now.
		 * get fresh desired acc. */
		setFields (false);
		getLimit();
		active = true;
	    }
	}
	if (changed)
	    changed();
}

void
SolveTool::compile ()
{
	char errbuf[256];

	if (compile_expr (const_cast<char *>(func.c_str()), errbuf) < 0)
	    errs = errbuf;
	else
	    errs = "Function compiled successfully";
	/* as a courtesy, turn off searching if it's currently active */
	active = false;
	/* compute the new function.  must update everything else first because our function uses that
	 * stuff in all likelihood. */
	if (prog_isgood() && again)
	    again();
	if (changed)
	    changed();
}

int
SolveTool::eval (double Mjd, double *tminc)
{
	int s = 0;

	if (prog_isgood() && fieldhub().ison()) {
	    char errbuf[128];
	    double v;
	    s = execute_expr (&v, errbuf);
	    if (s == 0) {
		DtCell c;
		dc_double (c, "%g", v);
		fieldhub().log ("SolveValue", c);
		value = c.s;
		if (active) {
		    host_msg (0, "Solver step %3d @ %13.5f %g", S.tmscalled, Mjd+MJD0, v);
		    switch (goal) {
		    case MAXIMUM: s = slv_max (S, Mjd, v, tminc); break;
		    case MINIMUM: s = slv_min (S, Mjd, v, tminc); break;
		    case ZERO: s = slv_solve0 (S, Mjd, v, tminc); break;
		    default: s = slv_binary (S, Mjd, v, tminc); break;
		    }
		    S.tmscalled++;
		}
	    } else
		host_msg (0, "Solver evaluation error: %.200s", errbuf);
	}
	if (s < 0)
	    active = false;
	if (changed)
	    changed();
	return (s);
}

bool
SolveTool::ison () const
{
	return (prog_isgood() && (active || up));
}

/* we have to check if *anything* is on because we might be plotting/listing the srch function itself */
void
SolveTool::log (const std::string &name, double v)
{
	compiler_log (const_cast<char *>(name.c_str()), v);
}

bool
SolveTool::load (const std::string &fn)
{
	Config c (fn, "XEphemSolver", "solver");
	std::string g, f, a;
	int i;

	if (!c.top)
	    return (false);
	if (!c.text ("goal", g) || !c.text ("function", f) || !c.text ("accuracy", a)) {
	    host_msg (1, "Not a valid solver file");
	    return (false);
	}
	for (i = 0; i < NGOALS; i++)
	    if (g == goals[i].title)
		break;
	if (i == NGOALS) {
	    host_msg (1, "Unknown goal: %s", g.c_str());
	    return (false);
	}
	setGoal (i);
	func = f;
	acc = a;
	getLimit();
	compile();
	return (true);
}

bool
SolveTool::save (const std::string &fn)
{
	if (goal < 0) {
	    host_msg (1, "Goal must be selected before saving");
	    return (false);
	}
	FILE *f = fopend (const_cast<char *>(fn.c_str()), NULL, "w");
	if (!f)
	    return (false);
	fprintf (f, "<XEphemSolver>\n");
	fprintf (f, "  <function>%s</function>\n", xml (func).c_str());
	fprintf (f, "  <accuracy>%s</accuracy>\n", acc.c_str());
	fprintf (f, "  <goal>%s</goal>\n", goals[goal].title);
	fprintf (f, "</XEphemSolver>\n");
	fclose (f);
	return (true);
}

/* ---- datamenu.cpp ---- */

const DataTable::Col DataTable::cols[NDMCol] = {
    {MISC, "Cns", "Constellation"},
    {MISC, "RA", "Right Ascension (to Main's settings)"},
    {MISC, "HA", "Hour Angle"},
    {MISC, "GHA", "Greenwich Hour Angle"},
    {MISC, "Dec", "Declination (to Main's settings)"},
    {MISC, "Az", "Azimuth, E of N"},
    {MISC, "Alt", "Angle above horizon"},
    {MISC, "Zenith", "Angle down from zenith"},
    {MISC, "PA", "Parallactic angle, +W"},
    {MISC, "JD", "Julian date"},
    {MISC, "HJD", "Heliocentric Julian date"},
    {MISC, "Air", "Air mass"},
    {MISC, "VMag", "Apparent magnitude"},
    {MISC, "PMRA", "Proper motion in RA: Solsys as/hr, ESat deg/min, else mas/yr on sky"},
    {MISC, "PMDec", "Proper motion in Dec: Solsys as/hr, ESat deg/min, else mas/yr"},
    {MISC, "Size", "Angular diameter, arc seconds"},
    {MISC, "Phase", "Percent illumination seen from Earth"},
    {MISC, "Elong", "Elongation: angular degrees from Sun, +E"},
    {MISC, "Spect", "Spectral classification"},
    {MISC, "HeLat", "Heliocentric latitude"},
    {MISC, "HeLong", "Heliocentric longitude"},
    {MISC, "GLat", "Galactic latitude"},
    {MISC, "GLong", "Galactic longitude"},
    {MISC, "EcLat", "Ecliptic latitude"},
    {MISC, "EcLong", "Ecliptic longitude"},
    {MISC, "EaDst", "Distance from Earth, AU (moon is km)"},
    {MISC, "EaLght", "Light travel time from Earth"},
    {MISC, "SnDst", "Distance from Sun, AU"},
    {MISC, "SnLght", "Light travel time from Sun"},
    {MISC, "Uranom", "Volume and page number in Uranometria"},
    {MISC, "Uran2k", "Volume and page number in Uranometria 2000"},
    {MISC, "MillSA", "Volume and page number in Millennium Star Atlas"},
    {RISET, "RisTm", "Rise time, today"},
    {RISET, "RisAz", "Rise azimuth, today"},
    {RISET, "TrnTm", "Transit time, today"},
    {RISET, "TrnAlt", "Transit altitude, today"},
    {RISET, "TrnAz", "Transit azimuth, today"},
    {RISET, "SetTm", "Set time, today"},
    {RISET, "SetAz", "Set azimuth, today"},
    {RISET, "HrsUp", "Number of hours object is up, today"},
    {SEP, "Sep", "Angular separation from selected favorite"},
};

DataTable &
datatable ()
{
	static DataTable t;
	return (t);
}

DataTable::DataTable ()
{
	for (int i = 0; i < NDMCol; i++)
	    vr_bflag ({"DataSetup", cols[i].name, "set"}, on[i]);
	vr_bres ({"DataSetup", "SepPartner", "labelString"}, "Sun", partner);
	/* define default separation target, if nothing else for dm_colFormat */
	sepop = db_basic (SUN);
	newfavs();
	tags();
}

/* dm_settags; which of the two show: ds_apply_selections */
void
DataTable::tags ()
{
	Now *np = xehost().now();
	char str[128], estr[64];
	bool rs = false;

	for (int i = 0; i < NDMCol; i++)
	    rs = rs || (on[i] && cols[i].kind == RISET);
	if (epoch == EOD)
	    (void) strcpy (estr, "EOD");
	else {
	    double y;
	    mjd_year (epoch, &y);
	    (void) snprintf (estr, sizeof(estr), "%.1f", y);
	}
	(void) snprintf (str, sizeof(str), "Equ: %s %s", pref_get(PREF_EQUATORIAL) == PREF_GEO ? "Geo":"Topo", estr);
	centric = on[RA_ID] || on[DEC_ID] || on[SEP_ID] ? str : "";
	limb = !rs ? "" : mainmodel().limb ? "Limb" : "Center";
}

void
DataTable::newfavs ()
{
	Obj **f;
	int n = fav_get_loaded (&f);
	bool found = false;

	favs.assign (f, f + n);
	cell.assign ((size_t)n, std::vector<std::string> (NDMCol));
	for (Obj *op : favs)
	    if (partner == op->o_name) {
		found = true;
		sepop = op;
	    }
	/* turn off sep column if partner no longer in list */
	if (!found) {
	    on[SEP_ID] = false;
	    sepop = db_basic (SUN);
	}
}

/* dm_compute, dm_format */
void
DataTable::update (Now *np)
{
	for (size_t r = 0; r < favs.size(); r++) {
	    Obj *op = favs[r];
	    RiseSet rs;
	    bool did_rs = false;
	    db_update (op);
	    for (int c = 0; c < NDMCol; c++) {
		DtCell o;
		if (!on[c])
		    continue;
		if (cols[c].kind == RISET && !did_rs) {
		    w_riset (np, op, &rs);
		    did_rs = true;
		}
		dt_format (np, op, &rs, c, sepop, o);
		fieldhub().log (std::string (op->o_name) + "." + cols[c].name, o);
		cell[r][(size_t)c] = o.s;
	    }
	}
	tags();
	stamp = vr_timestamp (np);
}

bool
DataTable::apply (const bool want[NDMCol], int sep, const std::string &horizon, bool wantlimb)
{
	/* if activating sep, must selected a partner */
	if (want[SEP_ID]) {
	    if (sep < 0 || sep >= (int)favs.size()) {
		host_msg (1, "Please select a Separation partner");
		return (false);
	    }
	    sepop = favs[(size_t)sep];
	    partner = sepop->o_name;
	}
	for (int i = 0; i < NDMCol; i++)
	    on[i] = want[i];
	mainmodel().hzndeg = atof (horizon.c_str());
	mainmodel().limb = wantlimb;
	tags();
	return (true);
}

int
DataTable::format (Now *np, Obj *op, RiseSet *rp, int c, std::string &s)
{
	DtCell o;

	dt_format (np, op, rp, c, sepop, o);
	s = o.s;
	return (on[c] ? 0 : -1);
}

/* the table as text.
 * N.B. this assumes all data rows in a given column are the same length. */
std::string
DataTable::list (Now *np) const
{
	std::string b;
	size_t maxrh = 0, maxch[NDMCol];
	char buf[64];
	auto add = [&b] (const std::string &s, size_t w) {
	    b += s;
	    if (s.size() < w)
		b.append (w - s.size(), ' ');
	};

	for (Obj *op : favs)
	    maxrh = std::max (maxrh, strlen (op->o_name));
	for (size_t c = 0; c < NDMCol; c++)
	    maxch[c] = std::max (strlen (cols[c].name), favs.empty() ? 0 : cell[0][c].size());	/* BUGFIXES 40 */

	/* print the column headers */
	add ("", maxrh);
	for (size_t c = 0; c < NDMCol; c++)
	    if (on[c]) {
		b += ' ';
		add (cols[c].name, maxch[c]);
	    }
	b += '\n';
	/* now print the table */
	for (size_t r = 0; r < favs.size(); r++) {
	    add (favs[r]->o_name, maxrh);
	    for (size_t c = 0; c < NDMCol; c++)
		if (on[c]) {
		    b += ' ';
		    add (cell[r][c], maxch[c]);
		}
	    b += '\n';
	}
	b += '\n';
	/* print the footer */
	if (!limb.empty())
	    b += limb + " ";
	if (!centric.empty())
	    b += centric + " ";
	b += stamp + "\n";
	/* add more details */
	if (const char *site = mainmodel().siteName())
	    b += std::string ("Site: ") + site + "\n";
	b += '\n';
	fs_sexa (buf, raddeg(lat), 4, 3600);
	b += std::string (" Lat: ") + buf + "\n";
	fs_sexa (buf, -raddeg(lng), 4, 3600);
	b += std::string ("Long: ") + buf + "\n";
	snprintf (buf, sizeof(buf), "Elev: %gm\n", elev*ERAD);
	b += buf;
	snprintf (buf, sizeof(buf), "Temp: %gC\n", temp);
	b += buf;
	snprintf (buf, sizeof(buf), "Pres: %gmB\n", pressure);
	b += buf;
	return (b);
}

/* ---- coordsmenu.cpp ---- */

const CoordConv::Field CoordConv::fields[CoordConv::LEQ] = {
    {"RA @", "RA, hours @ Equinox at left"},
    {"Declination:", "Dec, degrees @ Equinox at left"},
    {"RA @", "RA, hours @ Equinox in Main"},
    {"Declination:", "Dec, degrees @ Equinox in Main"},
    {"Altitude:", "Altitude, degrees"},
    {"Azimuth:", "Azimuth, degrees E of N"},
    {"Galactic lat:", "Galactic latitude, degrees"},
    {"Galactic lng:", "Galactic longitude, degrees"},
    {"Ecliptic lat:", "Ecliptic latitude, degrees"},
    {"Ecliptic lng:", "Ecliptic longitude, degrees"},
};

CoordConv::CoordConv ()
{
	for (std::string &s : text)
	    s = "  00:00:00.00";
	vr_bres ({"CoordsConv", "Equinox", "value"}, "2000.0", text[LEQ]);
}

/* canonFmt */
void
CoordConv::set (int which, double v)
{
	char buf[32];

	if (which == LRA || which == RA) {
	    fs_sexa (buf, v, 4, 360000);
	    text[which] = buf;
	} else {
	    fs_sexa (buf, v, 4, 36000);
	    text[which] = std::string (buf) + " ";
	}
}

double
CoordConv::value (int which) const
{
	double v = 0;

	f_scansexa (text[which].c_str(), &v);
	return (which == LRA || which == RA ? hrrad(v) : degrad(v));
}

void
CoordConv::canon ()
{
	for (int i = 0; i < LEQ; i++) {
	    double v = 0;
	    f_scansexa (text[i].c_str(), &v);
	    set (i, v);
	}
}

/* compute new values when the given one changes.
 * remember which one, to freeze it for next update.
 */
void
CoordConv::changed (Now *np, int w)
{
	double e = (epoch == EOD) ? mjd : epoch;
	double ra, dec, lst;
	char buf[32];
	bool eod = text[LEQ].find_first_of ("oO") != std::string::npos;

	last = w;

	/* current time and eq epoch */
	stamp = vr_timestamp (np);
	if (epoch == EOD)
	    radec = "RA @ EOD:";
	else {
	    double tmp;
	    mjd_year (epoch, &tmp);
	    snprintf (buf, sizeof(buf), "RA @ %.1f:", tmp);
	    radec = buf;
	}

	/* handy stuff */
	now_lst (np, &lst);
	lst = hrrad(lst);

	/* find astrometric ra/dec @ e from whatever changed */
	switch (w) {
	case ALT:
	case AZ:
	    {
		double alt = value (ALT), az = value (AZ), ha;
		unrefract (pressure, temp, alt, &alt);
		aa_hadec (lat, alt, az, &ha, &dec);
		ra = lst - ha;
		range (&ra, 2*PI);
		ap_as (np, e, &ra, &dec);
	    }
	    break;
	case GLAT:
	case GLNG:
	    gal_eq (e, value (GLAT), value (GLNG), &ra, &dec);
	    break;
	case ECLAT:
	case ECLNG:
	    ecl_eq (e, value (ECLAT), value (ECLNG), &ra, &dec);
	    if (epoch == EOD)
		ap_as (np, e, &ra, &dec);
	    break;
	case RA:
	case DEC:
	    ra = value (RA);
	    dec = value (DEC);
	    if (epoch == EOD)
		ap_as (np, e, &ra, &dec);
	    break;
	default:
	    ra = value (LRA);
	    dec = value (LDEC);
	    if (eod)
		ap_as (np, e, &ra, &dec);
	    else {
		double le;
		year_mjd (atof(text[LEQ].c_str()), &le);
		precess (le, e, &ra, &dec);
	    }
	    break;
	}

	/* find all others from ra/dec that were not set */

	if (w != ALT && w != AZ) {
	    double apra = ra, apdec = dec;	/* require apparent */
	    double alt, az, ha;
	    as_ap (np, e, &apra, &apdec);
	    ha = lst - apra;
	    hadec_aa (lat, ha, apdec, &alt, &az);
	    refract (pressure, temp, alt, &alt);
	    set (ALT, raddeg(alt));
	    set (AZ, raddeg(az));
	}

	if (w != GLAT && w != GLNG) {
	    double glat, glng;
	    eq_gal (e, ra, dec, &glat, &glng);
	    set (GLAT, raddeg(glat));
	    set (GLNG, raddeg(glng));
	}

	double era = ra, edec = dec;	/* want current epoch setting */
	if (epoch == EOD)
	    as_ap (np, e, &era, &edec);
	if (w != ECLAT && w != ECLNG) {
	    double eclat, eclng;
	    eq_ecl (e, era, edec, &eclat, &eclng);
	    set (ECLAT, raddeg(eclat));
	    set (ECLNG, raddeg(eclng));
	}
	if (w != RA && w != DEC) {
	    set (RA, radhr(era));
	    set (DEC, raddeg(edec));
	}

	if (w != LRA && w != LDEC && w != LEQ) {
	    double lra = ra, ldec = dec;
	    if (eod)
		as_ap (np, e, &lra, &ldec);
	    else {
		double le;
		year_mjd (atof(text[LEQ].c_str()), &le);
		precess (e, le, &lra, &ldec);
	    }
	    set (LRA, radhr(lra));
	    set (LDEC, raddeg(ldec));
	}
}

bool
CoordConv::skyObj (Now *np, Obj *op) const
{
	double e = epoch == EOD ? mjd : epoch;
	double ra = value (RA), dec = value (DEC);

	if (epoch == EOD)
	    ap_as (np, mjd, &ra, &dec);

	memset (op, 0, sizeof(*op));
	strcpy (op->o_name, "Anonymous");
	op->o_type = FIXED;
	op->f_RA = (float)ra;
	op->f_dec = (float)dec;
	op->f_epoch = (float)e;
	return (obj_cir (np, op) == 0);
}
