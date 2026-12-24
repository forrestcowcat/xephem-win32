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
/* indi_test.cpp: data/indilink.cpp with no GUI (17, requested by Forrest Cowcat), against a small
 * INDI server on 127.0.0.1:
 * - what the panel sends (getProperties, new*Vector, a BLOB with 72-character base64 lines, longer
 *   than printf's first buffer) arrives byte for byte as the original's fprintf on an fdopen'ed,
 *   unbuffered socket wrote it (the same calls are made both ways and compared);
 * - what the server sends, in pieces of any size, comes back as whole elements, a broken one as
 *   the parser's complaint, and the server closing as 0;
 * - a refused connection: -1 with a reason, then the XML goes to stdout (the original's tracing).
 * POSIX sockets for the server (as net_test).  Prints "INDI_TEST RESULT: PASS".
 */
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <thread>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "indilink.h"		/* net.h before astro.h */
#include "xedata.h"
#include "base64.h"

/* the messages are passed through a lambda, so their formats are not literals here */
#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wformat-security"
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif

static int bad;
#define CHECK(x) do { if (!(x)) { printf ("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)

static int
listener (int *port)
{
	struct sockaddr_in a;
	socklen_t l = sizeof(a);
	int s = socket (AF_INET, SOCK_STREAM, 0);

	memset (&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl (INADDR_LOOPBACK);
	if (s < 0 || bind (s, (struct sockaddr *)&a, sizeof(a)) < 0 || listen (s, 2) < 0)
	    return (-1);
	getsockname (s, (struct sockaddr *)&a, &l);
	*port = ntohs (a.sin_port);
	return (s);
}

/* everything the peer sends until it closes */
static std::string
drain (int fd)
{
	std::string got;
	char buf[4096];
	int n;

	while ((n = (int)read (fd, buf, sizeof(buf))) > 0)
	    got.append (buf, (size_t)n);
	return (got);
}

/* the panel's messages, written with print (either way) */
struct Blob { std::vector<unsigned char> b64; int n; };

static Blob
blob (int n)
{
	std::vector<unsigned char> raw ((size_t)n);
	Blob b;

	for (int i = 0; i < n; i++)
	    raw[(size_t)i] = (unsigned char)(i*7 + i/13);
	b.b64.resize ((size_t)(4*n/3 + 4));	/* as newBLOB_cb */
	b.n = to64frombits (b.b64.data(), raw.data(), n);
	return (b);
}

template <class P> static void
panel_says (P print)
{
	Blob b = blob (5000);
	double v[] = {5.5881111111111111, -5.3911111, 1e-300, 123456789.125};

	print ("<?xml version='1.0'?>\n");
	print ("<getProperties version='%g'/>\n", 1.7);
	print ("<newNumberVector device='%s' name='%s' timestamp='%s'>\n", "Fake Telescope",
						"EQUATORIAL_EOD_COORD", "2026-12-19T22:00:00");
	for (double x : v)
	    print ("  <oneNumber name='%s'>%.20g</oneNumber>\n", "RA", x);
	print ("</newNumberVector>\n");
	print ("<newSwitchVector device='%s' name='%s' timestamp='%s'>\n", "Fake Telescope",
						"CONNECTION", "2026-12-19T22:00:01");
	print ("  <oneSwitch name='%s'>%s</oneSwitch>\n", "CONNECT", "On");
	print ("</newSwitchVector>\n");
	std::string longtext (3000, 'x');
	print ("  <oneText name='%s'>%s</oneText>\n", "NOTE", longtext.c_str());
	print ("<newBLOBVector device='%s' name='%s' timestamp='%s'>\n", "CCD", "CCD1", "t");
	print ("  <oneBLOB name='%s' size='%d' format='%s'>\n", "CCD1", 5000, ".fits");
	for (int i = 0; i < b.n; i += 72)
	    print ("    %.72s\n", b.b64.data()+i);
	print ("  </oneBLOB>\n");
	print ("</newBLOBVector>\n");
	print ("<enableBLOB device='%s' name='%s'>%s</enableBLOB>\n", "CCD", "CCD1", "Also");
}

static void
sends ()
{
	int port, ls = listener (&port);
	std::string orig, now;
	char msg[1024] = "";

	CHECK (ls >= 0);

	/* the original: fdopen, setbuf NULL, fprintf, fclose */
	{
	    std::thread t ([&] { int c = accept (ls, NULL, NULL); orig = drain (c); close (c); });
	    int fd = mkconnection ("127.0.0.1", port, msg);
	    CHECK (fd >= 0);
	    FILE *swfp = fdopen (fd, "w");
	    setbuf (swfp, NULL);
	    panel_says ([&] (const char *fmt, auto... a) { fprintf (swfp, fmt, a...); });
	    fclose (swfp);
	    t.join ();
	}

	/* now */
	{
	    std::thread t ([&] { int c = accept (ls, NULL, NULL); now = drain (c); close (c); });
	    IndiLink il;
	    CHECK (il.open ("127.0.0.1", port, msg) == 0);
	    CHECK (il.connected() && il.socket() >= 0 && !il.trace_stdout);
	    int fails = 0;
	    panel_says ([&] (const char *fmt, auto... a) { fails += il.printf (fmt, a...) != 0; });
	    CHECK (fails == 0);
	    il.close ();
	    CHECK (!il.connected());
	    t.join ();
	}
	close (ls);

	CHECK (orig.size() > 9000);
	CHECK (now == orig);
	printf ("  sent %d bytes, %s the original's\n", (int)now.size(), now == orig ? "same as" : "NOT");
}

struct Got { std::vector<std::string> tags, names, errs; std::string ra; };

static void
got (XMLEle *root, const char *msg, void *arg)
{
	Got *g = (Got *)arg;

	if (!root) {
	    g->errs.push_back (msg);
	    return;
	}
	g->tags.push_back (tagXMLEle (root));
	g->names.push_back (findXMLAttValu (root, "name"));
	XMLEle *ep = findXMLEle (root, "defNumber");
	if (ep)
	    g->ra = pcdataXMLEle (ep);
}

static void
receives (int piece)
{
	const char server[] =
	    "<defSwitchVector device='Fake Telescope' name='CONNECTION' label='Connection' state='Idle' perm='rw' rule='OneOfMany'>\n"
	    "  <defSwitch name='CONNECT' label='Connect'>Off</defSwitch>\n"
	    "  <defSwitch name='DISCONNECT' label='Disconnect'>On</defSwitch>\n"
	    "</defSwitchVector>\n"
	    "<defNumberVector device='Fake Telescope' name='EQUATORIAL_EOD_COORD' state='Ok' perm='rw'>\n"
	    "  <defNumber name='RA' format='%10.6m' min='0' max='24' step='0'>5.58811</defNumber>\n"
	    "  <defNumber name='DEC' format='%10.6m' min='-90' max='90' step='0'>-5.39111</defNumber>\n"
	    "</defNumberVector>\n"
	    "<message device='Fake Telescope' message='h\xc3\xa9llo'/>\n"
	    "<oops></wrong>\n"
	    "<delProperty device='Fake Telescope'/>\n";
	int port, ls = listener (&port);
	char msg[1024] = "";
	std::string heard;
	Got g;

	std::thread t ([&] {
	    int c = accept (ls, NULL, NULL);
	    char b[256];
	    int n = (int)read (c, b, sizeof(b));	/* getProperties */
	    if (n > 0)
		heard.assign (b, (size_t)n);
	    for (size_t i = 0; i < sizeof(server) - 1; i += (size_t)piece) {
		size_t k = std::min ((size_t)piece, sizeof(server) - 1 - i);
		std::ignore = write (c, server + i, k);
		if (piece < 50)
		    usleep (200);
	    }
	    close (c);
	});

	IndiLink il;
	CHECK (il.open ("127.0.0.1", port, msg) == 0);
	CHECK (il.printf ("<getProperties version='%g'/>\n", 1.7) == 0);
	int r, reads = 0;
	while ((r = il.receive (got, &g)) > 0) {
	    CHECK (r <= 32);	/* one read of at most 32, as inputCB */
	    reads++;
	}
	CHECK (r == 0);		/* the server closed */
	t.join ();
	close (ls);

	CHECK (heard == "<getProperties version='1.7'/>\n");
	CHECK (g.tags.size() == 4);
	if (g.tags.size() == 4) {
	    CHECK (g.tags[0] == "defSwitchVector" && g.names[0] == "CONNECTION");
	    CHECK (g.tags[1] == "defNumberVector" && g.names[1] == "EQUATORIAL_EOD_COORD");
	    CHECK (g.tags[2] == "message");
	    CHECK (g.tags[3] == "delProperty");
	}
	CHECK (g.ra == "5.58811");
	CHECK (g.errs.size() >= 1);
	printf ("  pieces of %d: %d reads, %d elements, %d complaint(s)%s%s\n", piece, reads,
		(int)g.tags.size(), (int)g.errs.size(), g.errs.empty() ? "" : ": ",
		g.errs.empty() ? "" : g.errs[0].c_str());
	CHECK (il.receive (got, &g) == 0 || il.receive (got, &g) <= 0);
}

static void
refused ()
{
	int port, ls = listener (&port);
	char msg[1024] = "";
	IndiLink il;

	close (ls);		/* nobody there now */
	CHECK (il.open ("127.0.0.1", port, msg) < 0);
	CHECK (msg[0] != '\0');
	CHECK (!il.connected() && il.trace_stdout);

	/* the XML now goes to stdout: catch it in a file */
	fflush (stdout);
	FILE *tf = tmpfile ();
	int save = dup (1);
	dup2 (fileno (tf), 1);
	CHECK (il.printf ("<getProperties version='%g'/>\n", 1.7) == 0);
	fflush (stdout);
	dup2 (save, 1);
	close (save);
	char back[128] = "";
	rewind (tf);
	std::ignore = fgets (back, sizeof(back), tf);
	fclose (tf);
	CHECK (strcmp (back, "<getProperties version='1.7'/>\n") == 0);
	printf ("  refused: %s; traced to stdout: %s", msg, back);

	/* never connected and not tracing: nowhere, and says so */
	IndiLink quiet;
	CHECK (quiet.printf ("x") < 0);
	CHECK (quiet.receive (got, NULL) < 0);
}

int
main ()
{
	sends ();
	for (int piece : {1, 7, 32, 4096})
	    receives (piece);
	refused ();
	printf ("INDI_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
