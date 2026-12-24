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
/* wxmap.cpp: see wxmap.h.  67: moved here from GUI/xephem/earthmenu3.cpp.
 */
#include "net.h"		/* before astro.h (winsock, openssl), as dss.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "astro.h"
#include "host.h"
#include "patchlevel.h"
#include "xedata.h"
#include "wxmap.h"

/* N.B. we assume image is simple cyl proj, N up, 180 long at left, E to right */
static const char wxhost[] = "www.ssec.wisc.edu";
static const char wxfile[] = "/data/comp/latest_cmoll.gif";
#define	MAXGIF	4000000		/* no map is this large */

int
wx_getgif (std::vector<unsigned char> &gif)
{
	unsigned char block[4096];
	char buf[1024];
	XE_SSL_FD ssl_fd;
	int isgif, length, nr;

	gif.clear();

	/* open test case, else real network */
	if (FILE *fp = fopen ("/tmp/latest_cmoll.gif", "rb")) {
	    size_t n;
	    while ((n = fread (block, 1, sizeof(block), fp)) > 0)
		gif.insert (gif.end(), block, block + n);
	    fclose (fp);
	    return (0);
	}

	memset (&ssl_fd, 0, sizeof(ssl_fd));

	/* announce net activity and give user a way to stop */
	xehost().cancelBegin();

	/* make connection to server for the file */
	host_msg (0, "Getting\nhttps://%s%s", wxhost, wxfile);
	(void) snprintf (buf, sizeof(buf), "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\nUser-Agent: xephem/%s\r\n\r\n",
						wxfile, wxhost, PATCHLEVEL);
	if (httpsGET (wxhost, buf, buf, &ssl_fd) < 0) {
	    host_msg (1, "https get:\n%s", buf);
	    xehost().cancelEnd();
	    return (-1);
	}

	/* read header, looking for some header info */
	isgif = 0;
	length = 0;
	while (ssl_recvline (&ssl_fd, buf, sizeof(buf)) > 1) {
	    host_msg (0, "Rcv: %s", buf);
	    if (strstr (buf, "image/gif"))
		isgif = 1;
	    if (strstr (buf, "Content-Length"))
		length = atoi (buf+15);
	}
	if (!isgif) {
	    while (ssl_recvline (&ssl_fd, buf, sizeof(buf)) > 1)
		host_msg (0, "Rcv: %s", buf);
	    SSL_free (ssl_fd.ssl);
	    net_close (ssl_fd.fd);
	    xehost().cancelEnd();
	    /* the original said nothing (BUGFIXES 56) */
	    host_msg (1, "https://%s%s:\nis not a gif image now .. see File->System log", wxhost, wxfile);
	    return (-1);
	}
	if (length <= 0)
	    length = 100000;	/* ?? */

	/* read the gif; the original could write past its buffer (BUGFIXES 56) */
	xehost().progressBegin();
	while ((nr = SSL_read (ssl_fd.ssl, block, sizeof(block))) > 0 && gif.size() < MAXGIF) {
	    gif.insert (gif.end(), block, block + nr);
	    xehost().progress ((int)(100.0*(double)gif.size()/length));
	}
	if (nr < 0)
	    host_msg (1, "%s: ssl read error code: %d", wxhost, SSL_get_error (ssl_fd.ssl, nr));
	else if (nr > 0)
	    host_msg (1, "File too large");
	xehost().cancelEnd();
	xehost().progressEnd();
	SSL_free (ssl_fd.ssl);
	net_close (ssl_fd.fd);
	return (nr == 0 ? 0 : -1);
}
