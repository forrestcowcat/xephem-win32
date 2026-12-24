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
/* objlist.h: the Sky View's List window without its widgets: the objects on the screen, sorted by keys in any
 * order, as a table or as .edb lines.  67: moved here from GUI/xephem/skylist.cpp, for the Win32 front end too.
 */
#ifndef OBJLIST_H
#define OBJLIST_H

#include <string>
#include <vector>

#include "astro.h"

/* what comes from the front end's Data Table */
struct ObjListTable {
    int ncols;
    void (*riset) (Now *np, Obj *op, RiseSet *rp);	/* dm_riset */
    double (*sep) (Obj *op);				/* dm_sep */
    int (*format) (Now *np, Obj *op, RiseSet *rp, int c, char *s);	/* dm_colFormat, 0: a column to show */
    void (*header) (int c, char *s);			/* dm_colHeader */
};

/* the keys: the name of the label that shows its place in the order (a resource), the title of its button */
extern const struct ObjListKey { const char *lname, *title; } objlist_keys[];
extern const int objlist_nkeys;

struct ObjListOut {
    int n;			/* how many objects */
    std::string text;		/* the lines, each with its \n; empty when n is 0 */
    std::string header;		/* the column headings: the 2nd line of a table */
};

/* sl_sort: the objects on the screen in the data base and in fs[nfs], sorted by order[] (indexes into
 * objlist_keys[]).  edb: .edb lines, else a table with the Data Table's columns */
extern void objlist_make (Now *np, ObjF *fs, int nfs, const std::vector<int> &order, bool edb, const ObjListTable &t, ObjListOut &o);

/* sl_info_eh: the object on the line of text that has the character pos; *bol is where that line begins,
 * name what it is called there.  NULL: none */
extern Obj *objlist_at (const std::string &text, int pos, bool edb, ObjF *fs, int nfs, int *bol, std::string &name);

/* slpu_del_cb: the length of the line that begins at bol, with its \n */
extern int objlist_line (const std::string &text, int bol);

#endif /* OBJLIST_H */
