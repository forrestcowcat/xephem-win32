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
/* asteroids_test.cpp: asteroids_test <MPC|Lowell> <file.gz> <dir>: convert a data set as the download does
 * (data/asteroids.cpp), in pieces of odd sizes; asteroids_test.py compares it with the perl script's.
 * 64, requested by Forrest Cowcat. */
#include "asteroids.h"

#include <stdio.h>
#include <string.h>

int
main (int ac, char *av[])
{
	if (ac != 4) {
	    fprintf (stderr, "usage: %s MPC|Lowell file.gz dir\n", av[0]);
	    return (2);
	}
	AstFetch f (strcmp (av[1], "MPC") == 0 ? AST_MPC : AST_LOWELL);
	char msg[1024], buf[4096];
	FILE *fp = fopen (av[2], "rb");
	size_t n, want = 1;

	if (!fp || f.files (av[3], msg) < 0) {
	    fprintf (stderr, "%s\n", fp ? msg : av[2]);
	    return (1);
	}
	while ((n = fread (buf, 1, want, fp)) > 0) {
	    if (f.feed (buf, (int)n, msg) < 0) {
		fprintf (stderr, "%s\n", msg);
		return (1);
	    }
	    want = want*7 % 4093 + 1;
	}
	fclose (fp);
	if (f.finish (msg) < 0) {
	    fprintf (stderr, "%s\n", msg);
	    return (1);
	}
	printf ("%ld bright, %ld dim\n", f.count (0), f.count (1));
	return (0);
}
