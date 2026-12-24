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
/* indilink.cpp: see indilink.h.  [patched] 17, requested by Forrest Cowcat.
 * open/close/receive are indi_connect, indi_disconnect and inputCB of GUI/xephem/indimenu.cpp
 * without their widgets; printf replaces fprintf (swfp, ...).
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "indilink.h"		/* net.h before astro.h (winsock, openssl) */
#include "xedata.h"

IndiLink::IndiLink () : trace_stdout(0), fd(-1), lp(NULL)
{
}

IndiLink::~IndiLink ()
{
	close ();
}

int
IndiLink::open (const char *host, int port, char msg[])
{
	close ();
	fd = mkconnection (host, port, msg);
	if (fd < 0) {
	    trace_stdout = 1;	/* tracing at least */
	    return (-1);
	}

	/* build a fresh parser context */
	lp = newLilXML();
	return (0);
}

void
IndiLink::close ()
{
	if (fd >= 0) {
	    (void) net_close (fd);
	    fd = -1;
	    trace_stdout = 0;	/* the original's swfp = NULL */
	}
	if (lp) {
	    delLilXML (lp);
	    lp = NULL;
	}
}

int
IndiLink::printf (const char *fmt, ...)
{
	char small[1024];
	std::vector<char> big;
	char *p = small;
	va_list ap;
	int n;

	va_start (ap, fmt);
	n = vsnprintf (small, sizeof(small), fmt, ap);
	va_end (ap);
	if (n < 0)
	    return (-1);
	if (n >= (int)sizeof(small)) {
	    big.resize ((size_t)n + 1);
	    va_start (ap, fmt);
	    (void) vsnprintf (big.data(), big.size(), fmt, ap);
	    va_end (ap);
	    p = big.data();
	}

	if (fd >= 0)
	    return (sendbytes (fd, (unsigned char *)p, n));
	if (trace_stdout)
	    return (fwrite (p, 1, (size_t)n, stdout) == (size_t)n ? 0 : -1);
	return (-1);
}

int
IndiLink::receive (void (*got)(XMLEle *root, const char *msg, void *arg), void *arg)
{
	char ibuf[32];	/* not so much user input lags */
	char msg[1024];
	int i, nr;

	if (fd < 0)
	    return (-1);

	nr = net_read (fd, ibuf, sizeof(ibuf));
	if (nr <= 0)
	    return (nr);

	/* process each char */
	for (i = 0; i < nr; i++) {
	    XMLEle *root = readXMLEle (lp, (int)ibuf[i], msg);
	    if (root) {
		(*got) (root, msg, arg);
		delXMLEle (root);
	    } else if (msg[0])
		(*got) (NULL, msg, arg);
	}
	return (nr);
}
