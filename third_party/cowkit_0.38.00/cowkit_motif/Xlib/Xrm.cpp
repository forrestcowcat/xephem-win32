/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
/* Xrm.cpp: see Xrm.h.  XEphem 48, in CowKit from 0.37.35.03, requested by Forrest Cowcat. */

#include <stdio.h>
#include <string.h>

#include <cowkit_motif/Xlib/Xrm.h>

namespace cowkit::motif {

/* Xrm's value escapes: \n is a newline, \\ a backslash, \ooo an octal byte; a backslash
 * before anything else stands for that character.  Leading blanks and tabs are skipped. */
static std::string
unescape (const char *v)
{
	std::string out;

	while (*v == ' ' || *v == '\t')
	    v++;
	for (; *v; v++) {
	    if (*v != '\\' || !v[1]) {
		out += *v;
		continue;
	    }
	    v++;
	    if (*v == 'n')
		out += '\n';
	    else if (*v >= '0' && *v <= '7' && v[1] >= '0' && v[1] <= '7' && v[2] >= '0' && v[2] <= '7') {
		out += (char)(((v[0]-'0')<<6) | ((v[1]-'0')<<3) | (v[2]-'0'));
		v += 2;
	    } else
		out += *v;
	}
	return (out);
}

bool
XrmDatabase::parse (const char *line, Ent &e)
{
	const char *p = line;
	bool tight = true;
	std::string cur;

	while (*p == ' ' || *p == '\t')
	    p++;
	if (*p == '!' || *p == '#' || *p == '\0')
	    return (false);
	e.comps.clear();
	for (; *p && *p != ':'; p++) {
	    if (*p == '.' || *p == '*') {
		if (!cur.empty()) {
		    e.comps.push_back (Comp {tight, cur});
		    cur.clear();
		    tight = true;
		}
		if (*p == '*')
		    tight = false;
	    } else if (*p != ' ' && *p != '\t')
		cur += *p;
	}
	if (*p != ':' || cur.empty())
	    return (false);
	e.comps.push_back (Comp {tight, cur});
	e.spec.clear();
	for (const Comp &c : e.comps) {
	    if (!(c.tight && e.spec.empty()))
		e.spec += c.tight ? "." : "*";
	    e.spec += c.s;
	}
	e.val = unescape (p+1);
	return (true);
}

void
XrmDatabase::putLine (const char *line, int override)
{
	Ent e;
	std::string l (line);

	/* as XrmPutLineResource: the line ends at a real newline */
	size_t nl = l.find ('\n');
	if (nl != std::string::npos)
	    l.erase (nl);
	if (!parse (l.c_str(), e))
	    return;
	for (Ent &o : ents)
	    if (o.spec == e.spec) {
		if (override)
		    o.val = e.val;
		return;
	    }
	ents.push_back (e);
}

int
XrmDatabase::loadFile (const char *path, int override)
{
	FILE *fp = fopen (path, "rb");
	std::string all, line;
	int ch;

	if (!fp)
	    return (-1);
	while ((ch = fgetc (fp)) != EOF)
	    all += (char)ch;
	fclose (fp);

	/* as XrmCombineFileDatabase: backslash-newline continues a line; one entry per line */
	for (size_t i = 0; i < all.size(); i++) {
	    if (all[i] == '\\' && i+1 < all.size() && all[i+1] == '\n') {
		i++;
		continue;
	    }
	    if (all[i] == '\\' && i+2 < all.size() && all[i+1] == '\r' && all[i+2] == '\n') {
		i += 2;
		continue;
	    }
	    if (all[i] == '\n') {
		if (!line.empty() && line.back() == '\r')
		    line.pop_back();
		putLine (line.c_str(), override);
		line.clear();
	    } else
		line += all[i];
	}
	if (!line.empty())
	    putLine (line.c_str(), override);
	return (0);
}

/* the best way entry e matches the paths, as one code per level, compared from the left:
 * 0 the level was skipped by a '*'; else 1 + 2*kind + tight, kind 0 '?', 1 class, 2 name.
 * true if it matches at all.
 */
bool
XrmDatabase::match (const Ent &e, const std::vector<std::string> &names,
		const std::vector<std::string> &classes, std::vector<int> &best)
{
	size_t L = names.size(), E = e.comps.size();

	/* quick no: the last component must be the resource itself, and no more components than levels */
	if (E > L)
	    return (false);
	const std::string &last = e.comps[E-1].s;
	if (last != names[L-1] && last != classes[L-1] && last != "?")
	    return (false);
	/* ok[ei][l]: comps ei.. can match levels l..; code[ei][l]: the best codes from there */
	std::vector<std::vector<char>> ok (E+1, std::vector<char>(L+1, 0));
	std::vector<std::vector<std::vector<int>>> code (E+1, std::vector<std::vector<int>>(L+1));

	ok[E][L] = 1;
	for (size_t l = L; l-- > 0; ) {
	    for (size_t ei = E; ei-- > 0; ) {
		const Comp &c = e.comps[ei];
		bool have = false;
		std::vector<int> b;
		int kind = -1;

		if (c.s == names[l])
		    kind = 2;
		else if (c.s == classes[l])
		    kind = 1;
		else if (c.s == "?")
		    kind = 0;
		if (kind >= 0 && ok[ei+1][l+1]) {
		    b.push_back (1 + 2*kind + (c.tight ? 1 : 0));
		    b.insert (b.end(), code[ei+1][l+1].begin(), code[ei+1][l+1].end());
		    have = true;
		}
		if (!c.tight && ok[ei][l+1]) {
		    std::vector<int> s (1, 0);
		    s.insert (s.end(), code[ei][l+1].begin(), code[ei][l+1].end());
		    if (!have || s > b)
			b = s;
		    have = true;
		}
		ok[ei][l] = have;
		if (have)
		    code[ei][l] = b;
	    }
	}
	if (!ok[0][0])
	    return (false);
	best = code[0][0];
	return (true);
}

const char *
XrmDatabase::get (const std::vector<std::string> &names, const std::vector<std::string> &classes) const
{
	const Ent *win = NULL;
	std::vector<int> wcode, c;

	if (names.empty() || names.size() != classes.size())
	    return (NULL);
	for (const Ent &e : ents)
	    if (match (e, names, classes, c) && (!win || c > wcode)) {
		win = &e;
		wcode = c;
	    }
	return (win ? win->val.c_str() : NULL);
}

const char *
XrmDatabase::getApp (const char *name) const
{
	return (get ({app, name}, {appClass, "AnyClass"}));
}

void
XrmDatabase::setApp (const char *name, const char *val)
{
	/* as setXRes: XrmPutLineResource of "<app>.name:val" */
	std::string line = app + "." + name + ":" + (val ? val : "");

	putLine (line.c_str(), 1);
}

} // namespace cowkit::motif
