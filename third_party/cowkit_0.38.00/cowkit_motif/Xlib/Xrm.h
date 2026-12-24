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
/* Xrm.h: the X resource database (XrmDatabase), as far as XEphem uses it, without X.
 *
 * The Motif program keeps its settings as X resources: fallbacks[] (GUI/xephem/fallbacks.cpp),
 * then $TELHOME/archive/config/XEphem, then the user's file (~/.xephem/XEphem), the later ones
 * winning.  The Windows interface reads and writes the same files, so both programs share one
 * set of settings.  Lookups follow Xrm's precedence rules (a component beats a skipped level,
 * name beats class beats '?', '.' beats '*', level by level from the left); XEphem's tests/resdb_test.cpp
 * checks them against libX11's XrmQGetResource.  Portable C++, no windows.h.
 * XEphem 48 (its ResDB), in CowKit from 0.37.35.03, requested by Forrest Cowcat.
 */
#ifndef COWKIT_MOTIF_XLIB_XRM_H
#define COWKIT_MOTIF_XLIB_XRM_H

#include <string>
#include <vector>

namespace cowkit::motif {

class XrmDatabase
{
    public:
	/* one "spec: value" line; override 0 = keep an existing entry with the same spec
	 * (XrmCombineDatabase with override False, as fallbacks[] are added) */
	void putLine (const char *line, int override = 1);
	/* a whole file; returns -1 if it can not be opened */
	int loadFile (const char *path, int override = 1);

	/* full name and class paths (the same length), or NULL */
	const char *get (const std::vector<std::string> &names,
				const std::vector<std::string> &classes) const;
	/* an application resource: <app>.name, class <App>.AnyClass (as getXRes) */
	const char *getApp (const char *name) const;
	/* <app>.name: val (as setXRes) */
	void setApp (const char *name, const char *val);

	void setAppName (const char *name, const char *cls) { app = name; appClass = cls; }
	size_t size (void) const { return (ents.size()); }

    private:
	struct Comp {
	    bool tight;		/* '.' before it (else '*') */
	    std::string s;
	};
	struct Ent {
	    std::vector<Comp> comps;
	    std::string spec;	/* normalized, to find duplicates */
	    std::string val;
	};
	std::vector<Ent> ents;
	std::string app = "XEphem", appClass = "XEphem";

	static bool parse (const char *line, Ent &e);
	static bool match (const Ent &e, const std::vector<std::string> &names,
		const std::vector<std::string> &classes, std::vector<int> &best);
};

} // namespace cowkit::motif

#endif /* COWKIT_MOTIF_XLIB_XRM_H */
