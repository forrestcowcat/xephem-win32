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
/* objinfo.h: what the Data > Files and Data > Index windows show, without a GUI: an object's
 * database fields as text, the index of names with its types and search, the count of the objects in
 * memory, a catalog file's heading.  64, requested by Forrest Cowcat: from GUI/xephem/objmenu.cpp
 * (obj_setinfo and its xxxFld, obj_newlist, obj_srch_cb) and dbmenu.cpp (db_set_report, db_showhdr).
 */
#ifndef OBJINFO_H
#define OBJINFO_H

#include <string>
#include <vector>

#include "astro.h"
#include "db.h"

/* op's fields, in lines of nc characters (Latin-1); date_format: PREF_DATE_FORMAT.
 * op is one of the database's */
extern std::string oi_info (Now *np, Obj *op, int nc, int date_format);

enum OIType { OI_ALL, OI_DEEPSKY, OI_STELLAR, OI_BINARIES, OI_SOLSYS, OI_EARTHSAT };

/* the names in the database, in order; an object is there once for each of its names */
class ObjIndex
{
    public:
	std::vector<DupName> list;
	void newlist (OIType t);		/* read it again */
	/* the next name that matches the glob, from the last one found on, around the end; -1: none */
	int search (const std::string &glob);
    private:
	std::string last_str;			/* last string we searched for */
	int last_idx = -1;			/* index of last match for last_str */
};

extern std::string oi_report (int *count);	/* how many of each kind are in memory */
/* the lines of a catalog file that are not objects; false: no such file (it has said so) */
extern bool oi_cathdr (const char *fn, std::string &s);

#endif /* OBJINFO_H */
