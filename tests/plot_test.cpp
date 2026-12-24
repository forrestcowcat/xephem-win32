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
/* plot_test.cpp: the Plot tool's graph without a GUI (data/plotview.h).
 * [patched] 20, requested by Forrest Cowcat.
 * Describes auxil/analemma.plt and tests/plot_test1..4.plt with each view option, plus the three
 * files the original refuses, with a made-up font (6 pixels a character, ascent 10, descent 3),
 * and compares every drawing step and the graph boundaries with tests/plot_test.expected.
 * usage: plot_test <share dir> <tests dir> <expected> [--write]     exit 0 = pass
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "xedata.h"
#include "plotview.h"

static void
fake_extents (const char *, int l, int *width, int *ascent, int *descent, void *)
{
	*width = 6*l;
	*ascent = 10;
	*descent = 3;
}

static std::string out;

static void
describe (const char *fn, const char *label, int flipx, int flipy, int grid, int jd, int yr,
							int nx, int ny)
{
	FILE *fp = fopen (fn, "r");
	char buf[512], msg[256] = "";

	if (!fp) {
	    perror (fn);
	    exit (2);
	}
	PlotIn in = {fp, flipx, flipy, grid, jd, yr, nx, ny, fake_extents, NULL};
	PlotOut o;
	memset (&o, 0, sizeof(o));
	DrawList dl;
	int r = plot_describe (in, o, dl, msg);
	fclose (fp);

	snprintf (buf, sizeof(buf), "== %s flip %d%d grid %d jd %d yr %d %dx%d: %d %s\n", label, flipx,
					flipy, grid, jd, yr, nx, ny, r, msg);
	out += buf;
	snprintf (buf, sizeof(buf), "data %.9g %.9g %.9g %.9g win %d %d %d %d top %d\n", o.data_minx,
		o.data_maxx, o.data_miny, o.data_maxy, o.win_minx, o.win_maxx, o.win_miny, o.win_maxy,
		o.top_border);
	out += buf;
	for (const DLOp &op : dl.ops) {
	    if (op.kind == DL_LINE)
		snprintf (buf, sizeof(buf), "L %d %d %d %d %d %d\n", op.color, op.ps, op.x, op.y, op.w,
									op.h);
	    else if (op.kind == DL_STRING)
		snprintf (buf, sizeof(buf), "S %d %d %d %d |%s|\n", op.color, op.ps, op.x, op.y,
								    op.text.c_str());
	    else
		snprintf (buf, sizeof(buf), "? %d\n", (int)op.kind);
	    out += buf;
	}
}

int
main (int ac, char *av[])
{
	char fn[1024], tmpfn[] = "plot_test_tmp.plt";

	if (ac < 4) {
	    printf ("usage: %s <share dir> <tests dir> <expected> [--write]\n", av[0]);
	    return (2);
	}

	snprintf (fn, sizeof(fn), "%s/auxil/analemma.plt", av[1]);
	describe (fn, "analemma", 0, 0, 1, 0, 0, 350, 350);
	describe (fn, "analemma", 1, 1, 0, 0, 0, 500, 400);
	for (int t = 1; t <= 4; t++) {
	    char label[32];
	    snprintf (fn, sizeof(fn), "%s/plot_test%d.plt", av[2], t);
	    snprintf (label, sizeof(label), "plot_test%d", t);
	    describe (fn, label, 0, 0, 1, 0, 0, 350, 350);
	    describe (fn, label, 1, 0, 0, t == 2 || t == 3, t == 4, 500, 400);
	    describe (fn, label, 0, 1, 1, t == 2 || t == 3, t == 4, 260, 300);
	}

	/* what the original refuses: no points, no spread, more than MAXPLTLINES functions */
	FILE *fp = fopen (tmpfn, "w");
	fprintf (fp, "* only a title\n");
	fclose (fp);
	describe (tmpfn, "empty", 0, 0, 1, 0, 0, 350, 350);
	fp = fopen (tmpfn, "w");
	fprintf (fp, "A,1,2\nA,1,3\n");
	fclose (fp);
	describe (tmpfn, "flat", 0, 0, 1, 0, 0, 350, 350);
	fp = fopen (tmpfn, "w");
	for (int i = 0; i <= MAXPLTLINES; i++)
	    fprintf (fp, "F%d,%d,%d\n", i, i, i*i);
	fclose (fp);
	describe (tmpfn, "toomany", 0, 0, 1, 0, 0, 350, 350);
	remove (tmpfn);

	if (ac > 4 && !strcmp (av[4], "--write")) {
	    fputs (out.c_str(), stdout);
	    return (0);
	}
	fp = fopen (av[3], "r");
	if (!fp) {
	    perror (av[3]);
	    return (2);
	}
	std::string exp;
	char buf[512];
	while (fgets (buf, sizeof(buf), fp))
	    exp += buf;
	fclose (fp);
	if (exp != out) {
	    size_t i = 0;
	    while (i < exp.size() && i < out.size() && exp[i] == out[i])
		i++;
	    size_t ls = out.rfind ('\n', i);
	    ls = ls == std::string::npos ? 0 : ls + 1;
	    printf ("first difference: %s\n", out.substr (ls, out.find ('\n', ls) - ls).c_str());
	    printf ("PLOT_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nPLOT_TEST: PASS\n", n);
	return (0);
}
