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
/* asteroids.h: the big asteroid data sets of the Minor Planet Center and the Lowell Observatory as .edb
 * files, without other programs.  64, requested by Forrest Cowcat: GUI/xephem/webdbmenu.cpp runs
 * auxil/mpcorb2edb.pl or astorb2edb.pl, which want perl, curl and gunzip; Windows has none of them.
 * Here the file is read from the network, decompressed (libz/) and converted as it comes, with the
 * scripts' rules; tests/asteroids_test.py compares the files with the scripts' own.
 */
#ifndef ASTEROIDS_H
#define ASTEROIDS_H

#include "net.h"

#include <stdio.h>
#include <string>

enum AstSource { AST_MPC, AST_LOWELL };

/* one line of MPCORB.DAT or astorb.dat as an .edb line; "" if it is none.
 * bright: it goes to the file of those that might ever be bright, else to the dim ones'.
 * started: MPCORB.DAT's heading is over (keep it from line to line) */
extern std::string ast_line (AstSource s, const std::string &line, bool &started, bool &bright);

class AstFetch
{
    public:
	explicit AstFetch (AstSource s) : src(s) {}
	~AstFetch () { close(); }
	AstFetch (const AstFetch &) = delete;
	AstFetch &operator= (const AstFetch &) = delete;

	static const char *name (AstSource s);		/* the organization's */
	static const char *prefix (AstSource s);	/* the files': <prefix>.edb, <prefix>_dim.edb */

	int open (const std::string &dir, char msg[]);	/* connect, make the files in dir; -1: msg says why */
	bool active (void) const { return (brt != NULL); }
	bool readable (void) const;		/* data waiting, without blocking */
	int step (char msg[]);			/* a piece more: 1 more to come, 0 all done, -1 (msg) */
	int percent (void) const;
	void close (void);			/* not finished: the files are removed */
	long count (int dim) const { return (n[dim]); }

	/* what step() is made of, for tests: files without a connection, compressed bytes, the end */
	int files (const std::string &dir, char msg[]);
	int feed (const char *p, int len, char msg[]);
	int finish (char msg[]);

    private:
	AstSource src;
	XE_SSL_FD sfd = {-1, NULL};
	FILE *brt = NULL, *dim = NULL;
	std::string bfn, dfn, part;		/* part: the start of a line */
	void *zs = NULL;			/* z_stream */
	bool zend = false, started = false;
	long got = 0, total = 0;		/* compressed bytes */
	long n[2] = {0, 0};
	void digest (const char *p, size_t len);
	void line (const std::string &l);
};

#endif /* ASTEROIDS_H */
