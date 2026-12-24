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
/* favs_w.cpp: see favs_w.h.  54, requested by Forrest Cowcat. */

#include <stdio.h>
#include <string.h>

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "astro.h"
#include "host.h"
#include "lilxml.h"
#include "xedata.h"
#include "favs_w.h"
#include "viewres_w.h"

/* pointer to object if loaded, else just name. also on/off control.
 * N.B. don't point op at &o because the list gets realloced and can move.
 */
typedef struct {
    Obj o;				/* defn */
    Obj *op;				/* db object else NULL for our o */
    int on;				/* whether to use */
} Favorite;

static std::vector<Favorite> favs;	/* list of all favorites */
static std::vector<Obj *> xfavs;	/* list of fav Obj to export */
static int created;			/* the file has been read */
static int internal_scan;		/* flag to temp disable fav_scan */

std::function<void ()> fav_changed;

static const char fav_suffix[] = ".fav";	/* suffix of Favorites files */
static const char deffavfn[] = "favorites.fav";	/* default favorites to load */

/* build xfavs, list of Obj* to be exported as the current set of favs */
static void
bldExport ()
{
	xfavs.clear();
	for (Favorite &f : favs)
	    if (f.on)
		xfavs.push_back (f.op ? f.op : &f.o);
}

/* scan just the db (not favs) for entry with given name and return
 * pointer else NULL
 * N.B. this basically removes from db_scan() what fav_scan() adds
 */
static Obj *
srchRealDB (const char *name)
{
	DBScan dbs;
	Obj *op;

	/* flag to disable fav_scan() while we use db_scan() */
	internal_scan = 1;
	for (db_scaninit (&dbs,ALLM,NULL,0); (op = db_scan(&dbs)) != NULL; )
	    if (!strcmp (op->o_name, name))
		break;
	internal_scan = 0;
	return (op);
}

/* the file loaded at the start, and offered to save to (save_w) */
std::string
fav_file ()
{
	std::string fn = vr_res ({"Favorites", "File", "value"});

	return (fn.empty() ? deffavfn : fn);
}

static std::string
withSuffix (std::string fn)
{
	if (fn.find (fav_suffix) == std::string::npos)
	    fn += fav_suffix;
	return (fn);
}

/* set the current set of favorites from the file then build the export obj list. */
static bool
loadFavs (std::string fn)
{
	char msg[1024];
	XMLEle *root, *ep;
	LilXML *xp;
	FILE *fp;

	fn = withSuffix (fn);

	/* open file */
	fp = fopend (&fn[0], "auxil", "r");
	if (!fp)
	    return (false);	/* already informed user */

	/* read */
	msg[0] = '\0';
	xp = newLilXML();
	root = readXMLFile (fp, xp, msg);
	delLilXML (xp);
	fclose (fp);
	if (!root) {
	    host_msg (1, "%s: %s", fn.c_str(), msg[0] ? msg : "malformed xml");
	    return (false);
	}
	if (strcmp (tagXMLEle(root), "Favorites")) {
	    host_msg (1, "%s: not a Favorites file", fn.c_str());
	    delXMLEle (root);
	    return (false);
	}

	/* add new from file */
	favs.clear();
	for (ep = nextXMLEle(root,1); ep != NULL; ep = nextXMLEle(root,0)) {
	    Favorite f;

	    if (strcmp (tagXMLEle(ep), "favorite"))
		continue;
	    memset ((void *)&f, 0, sizeof(f));
	    if (db_crack_line (pcdataXMLEle(ep), &f.o, NULL, 0, msg) < 0) {
		host_msg (1, "Bad favorite: %s: %s", pcdataXMLEle(ep), msg);
		continue;
	    }
	    f.op = srchRealDB (f.o.o_name);
	    f.on = strcmp (findXMLAttValu (ep, "on"), "true") == 0;
	    favs.push_back (f);
	}

	/* clean up */
	delXMLEle (root);

	/* build export list */
	bldExport();
	return (true);
}

/* fav_create's half without a window */
static void
create ()
{
	if (created)
	    return;
	created = 1;		/* first: reading asks the database, which asks us */
	(void) loadFavs (fav_file());
}

/* tell whoever shows them */
static void
changed (void)
{
	bldExport();
	if (fav_changed)
	    fav_changed();
}

void
fav_add (Obj *op)
{
	create();

	/* replace if name is dup, else add */
	int i = fav_already (op->o_name);
	if (i >= 0) {
	    memcpy ((void *)&favs[(size_t)i].o, op, sizeof(Obj));
	    favs[(size_t)i].op = NULL;	/* local copy now for sure */
	} else {
	    Favorite f;
	    memcpy ((void *)&f.o, op, sizeof(Obj));
	    f.op = (op->o_flags & FLDSTAR) ? NULL : op;
	    favs.push_back (f);
	    i = (int)favs.size() - 1;
	}
	favs[(size_t)i].on = 1;
	changed();
}

/* ---- 64: for the window ---- */

int
fav_count ()
{
	create();
	return ((int)favs.size());
}

bool fav_ison (int i) { return (favs[(size_t)i].on != 0); }
const char *fav_name (int i) { return (favs[(size_t)i].o.o_name); }

std::string
fav_line (int i)
{
	Favorite &f = favs[(size_t)i];
	char buf[2048];

	db_write_line (f.op ? f.op : &f.o, buf);
	return (buf);
}

void
fav_seton (int i, bool on)
{
	favs[(size_t)i].on = on;
	changed();
}

void
fav_move (int i, int by)
{
	if (i + by < 0 || i + by >= (int)favs.size())
	    return;
	std::swap (favs[(size_t)i], favs[(size_t)(i + by)]);
	changed();
}

void
fav_del (int i)
{
	favs.erase (favs.begin() + i);
	changed();
}

/* fav_add_cb: line in .edb format.  ask: whether to change the one of that name */
bool
fav_addline (const std::string &line, const std::function<bool (const char *name)> &ask)
{
	Favorite f;
	char buf[1024];
	std::string l = line;

	create();
	memset ((void *)&f, 0, sizeof(f));
	if (db_crack_line (&l[0], &f.o, NULL, 0, buf) < 0) {
	    host_msg (1, "%s", buf);		/* unknown */
	    return (false);
	}
	if (srchRealDB (f.o.o_name)) {
	    host_msg (1, "%s is already in loaded database", f.o.o_name);
	    return (false);
	}
	f.on = 1;
	int i = fav_already (f.o.o_name);
	if (i < 0)
	    favs.push_back (f);
	else if (ask (f.o.o_name)) {
	    f.on = favs[(size_t)i].on;
	    favs[(size_t)i] = f;		/* local copy now for sure */
	} else
	    return (false);
	changed();
	return (true);
}

bool
fav_load (const std::string &fn)
{
	created = 1;
	if (!loadFavs (fn))
	    return (false);
	changed();
	return (true);
}

/* saveFavs; the name with its suffix, "" if it could not be written (it has said why) */
std::string
fav_save (const std::string &name)
{
	std::string fn = withSuffix (name);
	FILE *fp = fopend (&fn[0], NULL, "w");

	if (!fp)
	    return ("");
	fprintf (fp, "<Favorites>\n");
	for (int i = 0; i < fav_count(); i++)	/* names may have & or < (BUGFIXES 47) */
	    fprintf (fp, "  <favorite on='%s'>%s</favorite>\n", fav_ison (i) ? "true" : "false", entityXML (&fav_line (i)[0]));
	fprintf (fp, "</Favorites>\n");
	fclose (fp);
	return (fn);
}

int
fav_already (const char *name)
{
	for (size_t i = 0; i < favs.size(); i++)
	    if (strcmp (favs[i].o.o_name, name) == 0)
		return ((int)i);
	return (-1);
}

int
fav_get_loaded (Obj ***oppp)
{
	create();
	if (oppp)
	    *oppp = xfavs.data();
	return ((int)xfavs.size());
}

void
fav_newdb ()
{
	create();

	/* update db pointer if really in db */
	for (Favorite &f : favs)
	    f.op = srchRealDB (f.o.o_name);
	bldExport();
}

Obj *
fav_scan (int *np, int typemask)
{
	if (internal_scan)
	    return (NULL);

	for (int i = *np; i < (int)favs.size(); i++) {
	    Favorite &f = favs[(size_t)i];
	    if (f.on && !f.op && (OBJTYPE2MASK(f.o.o_type) & typemask)) {
		*np = i+1;
		return (&f.o);
	    }
	}
	return (NULL);
}
