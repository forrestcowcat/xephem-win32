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
/* data_test.cpp: run the data layer with no GUI linked at all.
 * usage: data_test <dir with catalogs/ and fifos/>      exit 0 = pass
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "xedata.h"
#include "host.h"

static int bad;
#define CHECK(x) do { if (!(x)) { printf ("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)

int
main (int ac, char *av[])
{
	char fn[1024], err[1024];

	if (ac != 2) {
	    printf ("usage: %s <share dir>\n", av[0]);
	    return (2);
	}
	xehost().setRes ("ShareDir", av[1]);

	/* paths: the trailing slash used to be written into the caller's string */
	CHECK (strcmp (expand_home ("  /tmp/x/ "), "/tmp/x") == 0);
	CHECK (strcmp (expand_home (""), "") == 0);

	/* time */
	Now *np = xehost().now();
	cal_mjd (12, 18.5, 2026, &np->n_mjd);
	np->n_epoch = J2000;
	np->n_lat = degrad (40.75);
	np->n_lng = degrad (-73.8);
	np->n_pressure = 1010;

	/* catalogs */
	int n0 = db_n();
	snprintf (fn, sizeof(fn), "%s/catalogs/Messier.edb", av[1]);
	db_read (fn);
	int n1 = db_n();
	snprintf (fn, sizeof(fn), "%s/catalogs/SKY2k65.edb", av[1]);
	db_read (fn);
	int n2 = db_n();
	printf ("objects: builtin %d, +Messier %d, +SKY2k65 %d\n", n0, n1-n0, n2-n1);
	CHECK (n1-n0 == 110);
	CHECK (n2-n1 > 8000);

	int ncats;
	DBCat *cats = db_getcats (&ncats);
	CHECK (ncats == 2 && strncmp (cats[0].name, "Messier", 7) == 0);

	/* scan everything, find M31 and compute it */
	DBScan ds;
	Obj *op, *m31 = NULL;
	int n = 0, misaligned = 0;
	for (db_scaninit (&ds, ALLM, NULL, 0); (op = db_scan (&ds)) != NULL; n++) {
	    if ((uintptr_t)op % alignof(Obj))
		misaligned++;
	    if (strcmp (op->o_name, "M31") == 0 || strncmp (op->o_name, "Andromeda", 9) == 0)
		m31 = op;
	}
	CHECK (misaligned == 0);
	CHECK (n > 8000);
	CHECK (m31 != NULL);
	if (m31) {
	    db_update (m31);
	    printf ("%s RA %.4fh Dec %.4fd alt %.2fd\n", m31->o_name, radhr(m31->s_ra), raddeg(m31->s_dec), raddeg(m31->s_alt));
	    CHECK (fabs (radhr(m31->s_ra) - 0.712) < 0.01);
	    CHECK (fabs (raddeg(m31->s_dec) - 41.27) < 0.05);
	}

	/* catalog removal */
	db_catdel (&cats[0]);
	CHECK (db_n() == n2-(n1-n0));

	/* expression compiler */
	char ex[] = "2*(3+4)-sqrt(16)";
	double v = 0;
	CHECK (compile_expr (ex, err) == 0);
	CHECK (execute_expr (&v, err) == 0 && v == 10);
	char bd[] = "2*(3+";
	CHECK (compile_expr (bd, err) < 0);

	/* numeric-aware names */
	char a[] = "M 9", b[] = "M10";
	CHECK (strnncmp (a, b) < 0);

	printf (bad ? "%d FAILED\n" : "data layer OK\n", bad);
	return (bad != 0);
}
