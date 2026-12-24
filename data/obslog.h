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
/* obslog.h: the Observers log book without its widgets: the fields, the file xelogbook.xml, and the listing.
 * 67: moved here from GUI/xephem/obslog.cpp, for the Win32 front end too.
 */
#ifndef OBSLOG_H
#define OBSLOG_H

#include <string>
#include <vector>

#include "astro.h"
#include "lilxml.h"

/* definition of each log field */
struct LogField {
    int justlabel;		/* just a label not a field */
    const char *label;		/* row title */
    const char *xml;		/* xml tag, if different from label */
    const char *tag (void) const { return (xml ? xml : label); }
};
extern const LogField logfields[];
enum { LOG_NFLDS = 31 };

class ObsLog
{
    public:
	~ObsLog ();

	/* what the window shows: the front end puts it here before add() and list() */
	std::string value[LOG_NFLDS], notes;
	bool key[LOG_NFLDS] = {};	/* K: sort by it: one of them */
	bool listed[LOG_NFLDS] = {};	/* L */
	bool search[LOG_NFLDS] = {};	/* S: match value[] */
	bool listnotes = false, searchnotes = false;

	/* fill value[] from the given object, and Now; site: where, or NULL */
	void setObj (Now *np, Obj *op, const char *site);
	/* the values as a new entry in the log book; msg: how it went */
	bool add (std::string &msg);
	/* the entries that match as a table; false: msg says why not */
	bool list (std::string &txt, std::string &msg);
	/* the place in the sky of the entry on this line of the last list (from 0); false: none there */
	bool at (int line, Now *np, Obj &o) const;

    private:
	XMLEle *root = NULL;			/* the entries in matches[] */
	std::vector<XMLEle *> matches;
	std::string &fld (const char *tag);
	bool match (XMLEle *ep) const;
	void headings (std::string &txt, int colw[]) const;
	void entry (XMLEle *ep, std::string &txt, const int colw[]) const;
};

#endif /* OBSLOG_H */
