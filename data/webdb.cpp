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
/* webdb.cpp: see webdb.h.  64, requested by Forrest Cowcat. */

#include "net.h"		/* before astro.h (winsock, openssl), as dss.cpp */

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "astro.h"
#include "db.h"
#include "host.h"
#include "patchlevel.h"
#include "webdb.h"
#include "xedata.h"

/* create local data file name */
std::string
webdb_file (const std::string &url, const std::string &dir)
{
	size_t t = url.find ("://");
	std::string rest = t == std::string::npos ? url : url.substr (t + 3), name = "badURL";	/* default file name */

	if (rest.find ("celestrak.org/NORAD/elements") != std::string::npos) {
	    /* Celestrak gp url format */
	    size_t g = rest.find ("GROUP=");
	    if (g != std::string::npos)
		name = rest.substr (g + 6, rest.find ('&', g) == std::string::npos ? std::string::npos : rest.find ('&', g) - g - 6);
	} else {
	    /* generic url format */
	    size_t slash = rest.rfind ('/');
	    if (slash != std::string::npos) {
		size_t dot = rest.rfind ('.');
		name = rest.substr (slash + 1, dot == std::string::npos || dot < slash ? std::string::npos : dot - slash - 1);
	    }
	}
	/* a name with ? or & in it is no file name everywhere */
	for (char &c : name)
	    if (strchr ("?*:|<>\"\\/", c))
		c = '_';
	if (name.empty())
	    name = "badURL";
	return (dir + "/" + name + ".edb");
}

int
webdb_get (const std::string &url, const std::string &dir)
{
	static const char http[] = "http://", https[] = "https://";
	char buf[1024], msg[1024];
	char l0[512], l1[512], l2[512];
	char *l0p = l0, *l1p = l1, *l2p = l2;
	XE_SSL_FD ssl_fd;
	int sockfd, nfound = 0;
	bool ishttps = url.compare (0, strlen (https), https) == 0;

	memset (&ssl_fd, 0, sizeof(ssl_fd));
	l0[0] = l1[0] = l2[0] = '\0';

	/* find transport and host */
	if (!ishttps && url.compare (0, strlen (http), http) != 0) {
	    host_msg (1, "URL must begin with %s or %s", http, https);
	    return (-1);
	}
	size_t h = strlen (ishttps ? https : http), slash = url.find ('/', h);
	if (slash == std::string::npos) {
	    host_msg (1, "Badly formed URL");
	    return (-1);
	}
	std::string host = url.substr (h, slash - h);

	/* connect to check url.
	 * HTTP/1.0: a 1.1 server may send the file in chunks, whose size lines fall inside our lines (BUGFIXES 42) */
	int n = snprintf (buf, sizeof(buf), "GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\nUser-Agent: xephem/%s\r\n\r\n",
						url.c_str(), host.c_str(), PATCHLEVEL);
	if (n < 0 || n >= (int)sizeof(buf) || host.size() > 127) {
	    host_msg (1, "The URL is too long");
	    return (-1);
	}
	xehost().busy (1);
	xehost().cancelBegin();
	if (ishttps)
	    sockfd = httpsGET (host.c_str(), buf, msg, &ssl_fd);
	else
	    ssl_fd.fd = sockfd = httpGET (&host[0], buf, msg);
	if (sockfd < 0) {
	    host_msg (1, "http GET to %s failed: %s%s\n", host.c_str(), buf, msg);
	    xehost().cancelEnd();
	    xehost().busy (0);
	    return (-1);
	}
	auto hangup = [&] () {
	    if (ssl_fd.ssl)
		SSL_free (ssl_fd.ssl);
	    net_close (ssl_fd.fd);
	    xehost().cancelEnd();
	};

	/* open local data file */
	std::string filename = webdb_file (url, dir);
	FILE *fp = fopen (filename.c_str(), "w");
	if (!fp) {
	    host_msg (1, "%s:\n%s", filename.c_str(), syserrstr());
	    hangup();			/* the Stop dialog goes too (BUGFIXES 42) */
	    xehost().busy (0);
	    return (-1);
	}

	/* add header to local data file */
	time_t nowtime = time (NULL);
	struct tm *datetime = localtime (&nowtime);
	fprintf (fp, "# URL: %s\n", url.c_str());
	fprintf (fp, "# Date: %04d-%02d-%02d\n", datetime->tm_year + 1900, datetime->tm_mon + 1, datetime->tm_mday);
	fprintf (fp, "#\n");

	/* copy data to file, insuring only .edb lines */
	int r;
	while ((r = ssl_recvlineb (&ssl_fd, l2p, sizeof(l2))) > 0) {
	    Obj o;

	    if (db_crack_line (l2p, &o, NULL, 0, msg) > 0) {
		fprintf (fp, "%s", l2p); /* retain full name */
		nfound++;
	    } else if (db_tle (l0p, l1p, l2p, &o) == 0) {
		db_write_line (&o, buf);
		fprintf (fp, "%s\n", buf);
		nfound++;
	    }
	    char *lrot = l0p;
	    l0p = l1p;
	    l1p = l2p;
	    l2p = lrot;
	}

	/* tidy up and done */
	fclose (fp);
	hangup();
	if (!nfound) {
	    host_msg (1, "  No objects in file\n\nCheck for malformed URL");
	    remove (filename.c_str());
	} else {
	    db_read (&filename[0]);
	    xehost().objectsChanged (1);
	}
	xehost().busy (0);
	return (nfound);
}
