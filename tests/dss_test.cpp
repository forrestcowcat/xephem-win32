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
/* dss_test.cpp: data/dss.cpp with no GUI and no other program (16, requested by Forrest Cowcat).
 * - the ESO and STScI GET commands, byte for byte as 15's skyfits.cpp wrote them;
 * - a made-up FITS file, gzip-compressed with zlib, fed to DssFetch in pieces of 1, 7, 333 and
 *   4096 bytes, plain and as two gzip members, against readFITSmem of the same file;
 * - broken gzip data, a file that is not FITS, and the progress percent;
 * - on POSIX: a whole HTTP reply through a socket pair (header lines, then the body read with
 *   readable() and step(), as skyfits.cpp's timer does), and a reply cut short.
 * Prints "DSS_TEST RESULT: PASS".
 *
 * dss_test --proxy PORT: one real https download through tests/fake_dss.py on 127.0.0.1:PORT
 * (CONNECT, TLS, the GET, a gzip'd FITS file); the server holds the connection open afterwards,
 * so this must finish without waiting for it (BUGFIXES 19).  Prints "DSS_HTTPS RESULT: PASS".
 */
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include <string>
#include <vector>

#include "zlib.h"

#include "dss.h"		/* net.h before astro.h */
#include "xedata.h"
#include "patchlevel.h"

#ifndef _WIN32
#include <thread>
#include <unistd.h>
#include <sys/socket.h>
#endif

/* libip's readFITS (from a file, not used here) moves the GUI's progress meter */
void pm_set (int) {}

/* a millisecond's wait; only the POSIX socket tests below use it (48: MinGW warned it unused) */
#ifndef _WIN32
static void
nap (void)
{
	usleep (1000);
}
#endif

static int bad;
#define CHECK(x) do { if (!(x)) { printf ("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)

/* a FITS file: BITPIX 16, w x h, pixel (x,y) = x*100 + y - 3000 */
static std::vector<char>
make_fits (int w, int h)
{
	std::vector<char> f;
	char row[81];
	const char *keys[] = {"SIMPLE  =                    T", "BITPIX  =                   16",
	    "NAXIS   =                    2", NULL, NULL, "OBJECT  = 'dss_test'", "END"};
	char n1[40], n2[40];

	snprintf (n1, sizeof(n1), "NAXIS1  = %20d", w);
	snprintf (n2, sizeof(n2), "NAXIS2  = %20d", h);
	keys[3] = n1;
	keys[4] = n2;
	for (const char *k : keys) {
	    snprintf (row, sizeof(row), "%-80s", k);
	    f.insert (f.end(), row, row + 80);
	}
	f.resize (2880, ' ');
	for (int y = 0; y < h; y++)
	    for (int x = 0; x < w; x++) {
		int v = x*100 + y - 3000;
		f.push_back ((char)((v >> 8) & 0xff));
		f.push_back ((char)(v & 0xff));
	    }
	f.resize ((f.size() + 2879) / 2880 * 2880, 0);
	return (f);
}

static std::vector<char>
gzip (const std::vector<char> &in)
{
	z_stream z;
	std::vector<char> out (compressBound ((uLong)in.size()) + 64);

	memset (&z, 0, sizeof(z));
	deflateInit2 (&z, 9, Z_DEFLATED, 16 + MAX_WBITS, 8, Z_DEFAULT_STRATEGY);
	z.next_in = (Bytef *)in.data();
	z.avail_in = (uInt)in.size();
	z.next_out = (Bytef *)out.data();
	z.avail_out = (uInt)out.size();
	deflate (&z, Z_FINISH);
	out.resize (z.total_out);
	deflateEnd (&z);
	return (out);
}

/* the same pixels as readFITSmem gives for the file itself */
static int
same_image (FImage *a, FImage *b)
{
	return (a->sw == b->sw && a->sh == b->sh && a->bitpix == b->bitpix
		&& a->totbytes == b->totbytes
		&& memcmp (a->image, b->image, (size_t)a->totbytes) == 0);
}

static void
commands ()
{
	char buf[1024], want[1024];
	double ra = hrrad (5.0 + 35.0/60 + 17.3/3600), dec = degrad (-(5.0 + 23.0/60 + 28.0/3600));
	const char *h;

	h = dss_command (DSS_ESO, DSS_SURVEY_2R, ra, dec, 15, 1, buf, sizeof(buf));
	snprintf (want, sizeof(want), "GET https://archive.eso.org/dss/dss?ra=5:35:17&dec=-5:23:28&equinox=J2000&Sky-Survey=DSS2-red&mime-type=display/gz-fits&x=15&y=15 HTTP/1.0\r\nUser-Agent: xephem/%s\r\n\r\n", PATCHLEVEL);
	CHECK (strcmp (h, "archive.eso.org") == 0);
	CHECK (strcmp (buf, want) == 0);
	if (strcmp (buf, want) != 0)
	    printf ("  got  %s  want %s", buf, want);

	h = dss_command (DSS_ESO, DSS_SURVEY_1, ra, dec, 30, 0, buf, sizeof(buf));
	CHECK (strstr (buf, "Sky-Survey=DSS1&mime-type=application/x-fits&x=30&y=30 ") != NULL);
	h = dss_command (DSS_ESO, DSS_SURVEY_2B, ra, dec, 30, 0, buf, sizeof(buf));
	CHECK (strstr (buf, "Sky-Survey=DSS2-blue&") != NULL);

	h = dss_command (DSS_STSCI, DSS_SURVEY_2B, ra, dec, 20, 1, buf, sizeof(buf));
	snprintf (want, sizeof(want), "GET https://archive.stsci.edu/cgi-bin/dss_search?ra=83.82208&dec=-5.39111&equinox=J2000&v=2b&height=20&width=20&format=FITS&compression=gz&version=3 HTTP/1.0\r\nUser-Agent: xephem/%s\r\n\r\n", PATCHLEVEL);
	CHECK (strcmp (h, "archive.stsci.edu") == 0);
	CHECK (strcmp (buf, want) == 0);
	if (strcmp (buf, want) != 0)
	    printf ("  got  %s  want %s", buf, want);
	h = dss_command (DSS_STSCI, DSS_SURVEY_1, ra, dec, 20, 0, buf, sizeof(buf));
	CHECK (strstr (buf, "&v=1&") != NULL && strstr (buf, "compression=NONE") != NULL);

	CHECK (dss_saw_fits (DSS_ESO, "Content-Type: application/x-fits\r\n"));
	CHECK (dss_saw_fits (DSS_ESO, "Content-type: image/x-fits\n"));
	CHECK (dss_saw_fits (DSS_STSCI, "Content-type: image/x-fits\n"));
	CHECK (!dss_saw_fits (DSS_STSCI, "Content-Type: application/x-fits\r\n"));
	CHECK (!dss_saw_fits (DSS_ESO, "Content-Type: text/html\r\n"));
}

/* feed the whole of body in pieces of n; return what the last feed said */
static int
feed_all (DssFetch &f, const std::vector<char> &body, int n, char msg[], int *maxpct)
{
	int r = 1;

	*maxpct = 0;
	for (size_t i = 0; i < body.size() && r == 1; i += n) {
	    int k = (int)std::min ((size_t)n, body.size() - i);
	    r = f.feed (&body[i], k, msg);
	    if (f.percent() < *maxpct)
		printf ("  percent went back\n"), bad++;
	    *maxpct = f.percent();
	}
	return (r);
}

static void
decode (FImage *ref, const std::vector<char> &fits)
{
	std::vector<char> gz = gzip (fits);
	char msg[1024];
	int pct;

	CHECK (gz.size() < fits.size());
	for (int n : {1, 7, 333, 4096, 1 << 20}) {
	    for (int z = 0; z < 2; z++) {
		DssFetch f;
		FImage fi;
		msg[0] = '\0';
		f.body (z);
		int r = feed_all (f, z ? gz : fits, n, msg, &pct);
		CHECK (r == 0);
		CHECK (f.complete() && f.header_done() && pct == 100);
		initFImage (&fi);
		CHECK (f.finish (&fi, msg) == 0);
		CHECK (same_image (&fi, ref));
		resetFImage (&fi);
	    }
	}

	/* two gzip members, as gunzip takes them: the first half, then the rest */
	{
	    size_t h = fits.size() / 2;
	    std::vector<char> a (fits.begin(), fits.begin() + h), b (fits.begin() + h, fits.end());
	    std::vector<char> two = gzip (a), gb = gzip (b);
	    two.insert (two.end(), gb.begin(), gb.end());
	    for (int n : {1, 100, 1 << 20}) {
		DssFetch f;
		FImage fi;
		f.body (1);
		CHECK (feed_all (f, two, n, msg, &pct) == 0);
		initFImage (&fi);
		CHECK (f.finish (&fi, msg) == 0 && same_image (&fi, ref));
		resetFImage (&fi);
	    }
	}

	/* half a file: not complete, percent in between, finish refuses */
	{
	    DssFetch f;
	    FImage fi;
	    std::vector<char> half (fits.begin(), fits.begin() + 2880 + (fits.size() - 2880) / 2);
	    f.body (0);
	    CHECK (feed_all (f, half, 100, msg, &pct) == 1);
	    CHECK (f.header_done() && !f.complete() && pct > 0 && pct < 100);
	    initFImage (&fi);
	    CHECK (f.finish (&fi, msg) < 0);
	    resetFImage (&fi);
	}

	/* broken gzip */
	{
	    DssFetch f;
	    std::vector<char> b = gz;
	    for (size_t i = 20; i < b.size(); i += 7)
		b[i] ^= 0x5a;
	    f.body (1);
	    msg[0] = '\0';
	    CHECK (feed_all (f, b, 4096, msg, &pct) < 0);
	    CHECK (strncmp (msg, "gzip: ", 6) == 0);
	}

	/* an HTML error page where the FITS file should be */
	{
	    DssFetch f;
	    std::string page = "<html><body>No image here</body></html>\n";
	    page.resize (200, ' ');
	    f.body (0);
	    CHECK (f.feed (page.data(), (int)page.size(), msg) < 0);
	    CHECK (strcmp (msg, "Not a simple FITS file") == 0);
	}

	/* BITPIX FITS can't show */
	{
	    DssFetch f;
	    std::vector<char> b = fits;
	    memcpy (&b[80], "BITPIX  =                   32", 30);
	    f.body (0);
	    CHECK (feed_all (f, b, 4096, msg, &pct) < 0);
	    CHECK (strcmp (msg, "BITPIX must be 8, 16 or -32.") == 0);
	}
}

#ifndef _WIN32
/* skyfits.cpp's way: the HTTP header by lines, then the body as it arrives */
static int
fetch (DssFetch &f, int fd, char msg[], int *nsteps)
{
	char line[1024];
	int sawfits = 0, r;

	f.sfd.fd = fd;
	f.sfd.ssl = NULL;
	while (f.line (line, sizeof(line)) > 1)
	    if (dss_saw_fits (DSS_STSCI, line))
		sawfits = 1;
	if (!sawfits) {
	    strcpy (msg, "no FITS");
	    return (-1);
	}
	f.body (1);
	*nsteps = 0;
	do {
	    while (!f.readable())
		nap ();
	    r = f.step (msg);
	    (*nsteps)++;
	} while (r == 1);
	return (r);
}

static void
socket_reply (FImage *ref, const std::vector<char> &fits)
{
	std::vector<char> gz = gzip (fits);
	std::string hdr = "HTTP/1.0 200 OK\r\nServer: dss_test\r\nContent-type: image/x-fits\r\n\r\n";
	char msg[1024];

	for (int cut = 0; cut < 2; cut++) {
	    int sv[2];
	    if (socketpair (AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
		printf ("FAIL socketpair\n");
		bad++;
		return;
	    }
	    std::vector<char> body = gz;
	    if (cut)
		body.resize (body.size() * 2 / 3);
	    std::thread srv ([&] {
		/* slowly, in odd pieces, so the reader sees partial reads */
		(void) !write (sv[1], hdr.data(), hdr.size());
		for (size_t i = 0; i < body.size(); i += 517) {
		    size_t k = std::min ((size_t)517, body.size() - i);
		    (void) !write (sv[1], &body[i], k);
		    if (i % (517*8) == 0)
			usleep (2000);
		}
		close (sv[1]);
	    });
	    DssFetch f;
	    int nsteps = 0;
	    msg[0] = '\0';
	    int r = fetch (f, sv[0], msg, &nsteps);
	    srv.join ();
	    if (!cut) {
		FImage fi;
		CHECK (r == 0);
		CHECK (nsteps > 1);
		initFImage (&fi);
		CHECK (f.finish (&fi, msg) == 0 && same_image (&fi, ref));
		resetFImage (&fi);
	    } else {
		CHECK (r < 0);
		CHECK (strncmp (msg, "FITS file short after ", 22) == 0);
	    }
	    f.close ();		/* closes sv[0] */
	    CHECK (f.sfd.fd < 0);
	}
}
#endif

static int
https_fetch (int port)
{
#ifdef XEPHEM_NO_SSL
	(void) port;
	printf ("built without OpenSSL\nDSS_HTTPS RESULT: PASS\n");
	return (0);
#else
	NetState &ns = net_state();
	char buf[2048], msg[1024];
	double ra = degrad (83.822083), dec = degrad (-5.391111);
	time_t t0 = time (NULL);
	int sawfits = 0, r = -1, steps = 0;
	DssFetch f;
	FImage fi;
	double fra, fdec;

	ns.proxy_on = 1;
	ns.proxy_host = strdup ("127.0.0.1");
	ns.proxy_port = port;

	const char *host = dss_command (DSS_STSCI, DSS_SURVEY_2R, ra, dec, 8.5, 1, buf, sizeof(buf));
	if (f.open (host, buf, msg) < 0) {
	    printf ("FAIL open: %s\n", msg);
	    bad++;
	} else {
	    while (f.line (buf, sizeof(buf)) > 1)
		if (dss_saw_fits (DSS_STSCI, buf))
		    sawfits = 1;
	    CHECK (sawfits);
	    f.body (1);
	    do {
		/* as skyfits.cpp's timer: only step when there is something to read */
		while (!f.readable() && time (NULL) - t0 < 8)
		    nap ();
		if (!f.readable())
		    break;
		r = f.step (msg);
		steps++;
	    } while (r == 1);
	    CHECK (r == 0);
	    if (r < 0)
		printf ("  %s\n", msg);
	    printf ("  %d steps, %d s, %d%%\n", steps, (int)(time (NULL) - t0), f.percent());
	    CHECK (time (NULL) - t0 < 5);	/* the server waits 10 s before closing */
	    initFImage (&fi);
	    CHECK (f.finish (&fi, msg) == 0);
	    CHECK (fi.sw == 300 && fi.sh == 300 && fi.bitpix == 16);
	    CHECK (xy2RADec (&fi, 150.0, 150.0, &fra, &fdec) == 0);
	    CHECK (fabs (raddeg (fra) - 83.822083) < 1e-3 && fabs (raddeg (fdec) + 5.391111) < 1e-3);
	    resetFImage (&fi);
	}
	f.close ();
	printf ("DSS_HTTPS RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
#endif
}

int
main (int argc, char *argv[])
{
	if (argc == 3 && strcmp (argv[1], "--proxy") == 0)
	    return (https_fetch (atoi (argv[2])));

	std::vector<char> fits = make_fits (300, 211);
	FImage ref;
	char msg[1024];

	commands ();

	initFImage (&ref);
	if (readFITSmem (fits.data(), (int)fits.size(), &ref, msg) < 0) {
	    printf ("FAIL readFITSmem: %s\n", msg);
	    bad++;
	} else {
	    CHECK (ref.sw == 300 && ref.sh == 211 && ref.bitpix == 16);
	    decode (&ref, fits);
#ifndef _WIN32
	    socket_reply (&ref, fits);
#endif
	}
	resetFImage (&ref);

	printf ("DSS_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
