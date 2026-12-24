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
/* dss.cpp: see dss.h.  [patched] 16, requested by Forrest Cowcat.
 * The request lines and the header checks are eso_fits() and stsci_fits() of
 * GUI/xephem/skyfits.cpp; the error texts are those of readFITSHeader() and readIncFITS().
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zlib.h"

#include "dss.h"		/* net.h before astro.h (winsock, openssl), as gscnet.cpp */
#include "xedata.h"
#include "patchlevel.h"

#define	READCHUNK	4096		/* as readIncFITS */

/* return 0 if find the string str in buf, else -1 */
static int
chk4str (const char str[], const char buf[])
{
	int l = (int)strlen (str);

	while (*buf != '\0')
	    if (strncmp (str, buf++, l) == 0)
		return (0);
	return (-1);
}

const char *
dss_command (DssServer s, DssSurvey v, double ra, double dec, double fov, int gz, char *buf,
size_t n)
{
	if (s == DSS_ESO) {
	    static char host[] = "archive.eso.org";
	    char rastr[32], *rap, decstr[32], *decp;
	    const char *survey;

	    ra = radhr (ra);
	    dec = raddeg (dec);

	    /* get desired survey */
	    switch (v) {
	    default:
	    case DSS_SURVEY_1:  survey = "DSS1"; break;
	    case DSS_SURVEY_2R: survey = "DSS2-red"; break;
	    case DSS_SURVEY_2B: survey = "DSS2-blue"; break;
	    }

	    /* format the request.
	     * N.B. ESO can't tolerate leading blanks in ra dec specs
	     */
	    fs_sexa (rastr, ra, 2, 3600);
	    for (rap = rastr; *rap == ' '; rap++)
		continue;
	    fs_sexa (decstr, dec, 3, 3600);
	    for (decp = decstr; *decp == ' '; decp++)
		continue;
	    (void) snprintf (buf, n, "GET https://%s/dss/dss?ra=%s&dec=%s&equinox=J2000&Sky-Survey=%s&mime-type=%s&x=%.0f&y=%.0f HTTP/1.0\r\nUser-Agent: xephem/%s\r\n\r\n",
						host, rap, decp, survey,
				gz ? "display/gz-fits" : "application/x-fits",
						fov, fov, PATCHLEVEL);
	    return (host);
	} else {
	    static char host[] = "archive.stsci.edu";
	    const char *survey;

	    ra = raddeg (ra);
	    dec = raddeg (dec);

	    /* get desired survey */
	    switch (v) {
	    default:
	    case DSS_SURVEY_1:  survey = "1"; break;
	    case DSS_SURVEY_2R: survey = "2r"; break;
	    case DSS_SURVEY_2B: survey = "2b"; break;
	    }

	    /* format the request */
	    (void) snprintf(buf, n, "GET https://%s/cgi-bin/dss_search?ra=%.5f&dec=%.5f&equinox=J2000&v=%s&height=%.0f&width=%.0f&format=FITS&compression=%s&version=3 HTTP/1.0\r\nUser-Agent: xephem/%s\r\n\r\n",
						host, ra, dec, survey, fov, fov,
						gz ? "gz" : "NONE",
						PATCHLEVEL);
	    return (host);
	}
}

int
dss_saw_fits (DssServer s, const char *line)
{
	if (s == DSS_ESO)
	    return (chk4str ("application/x-fits", line) == 0
					 || chk4str ("image/x-fits", line) == 0);
	return (chk4str ("image/x-fits", line) == 0);
}

DssFetch::DssFetch () : gz(0), zs(NULL), hdrbytes(-1), pixbytes(-1)
{
	sfd.fd = -1;
	sfd.ssl = NULL;
}

DssFetch::~DssFetch ()
{
	close ();
}

int
DssFetch::open (const char *host, char *cmd, char msg[])
{
	close ();
	memset (&sfd, 0, sizeof(sfd));
	sfd.fd = httpsGET (host, cmd, msg, &sfd);
	return (sfd.fd);
}

int
DssFetch::line (char buf[], int max)
{
	return (ssl_recvline (&sfd, buf, max));
}

void
DssFetch::body (int wantgz)
{
	gz = wantgz;
	data.clear();
	hdrbytes = pixbytes = -1;
	if (gz) {
	    z_stream *z = new z_stream;
	    memset (z, 0, sizeof(*z));
	    inflateInit2 (z, 16 + MAX_WBITS);		/* gzip wrapper, as gunzip */
	    zs = z;
	}
}

int
DssFetch::readable ()
{
	if (sfd.fd < 0)
	    return (0);
#ifndef XEPHEM_NO_SSL
	if (sfd.ssl && SSL_pending (sfd.ssl) > 0)
	    return (1);
#endif
	fd_set rset;
	struct timeval tv;
	FD_ZERO (&rset);
	FD_SET (sfd.fd, &rset);
	tv.tv_sec = 0;
	tv.tv_usec = 0;
	return (select (sfd.fd+1, &rset, NULL, NULL, &tv) > 0);
}

/* once the FITS header is all in, how big the pixels are */
int
DssFetch::digest (char msg[])
{
	if (pixbytes >= 0)
	    return (complete() ? 0 : 1);

	/* the header is whole 2880-byte blocks of 80-character rows, the last block has END */
	long nrows = (long)data.size() / FITS_HCOLS;
	int sawend = 0;
	long r;

	if (nrows > 0 && strncmp (&data[0], "SIMPLE", 6) != 0) {
	    sprintf (msg, "Not a simple FITS file");
	    return (-1);
	}
	for (r = 0; r < nrows; r++)
	    if (strncmp (&data[(size_t)r*FITS_HCOLS], "END", 3) == 0) {
		sawend = 1;
		break;
	    }
	if (!sawend)
	    return (1);
	r = (r/FITS_HROWS + 1)*FITS_HROWS;	/* rows to the end of END's block */
	if (r > nrows)
	    return (1);

	/* the size from the header, as readFITSHeader */
	FImage t;
	int i, n1, n2;
	initFImage (&t);
	for (long k = 0; k < r; k++) {
	    const char *row = &data[(size_t)k*FITS_HCOLS];
	    if (strncmp (row, "END", 3) == 0)
		break;
	    addFImageVar (&t, (char *)row);
	}
	if (getLogicalFITS (&t, "SIMPLE", &i) < 0 || !i) {
	    sprintf (msg, "File must claim to be a SIMPLE image.");
	    resetFImage (&t);
	    return (-1);
	}
	if (getIntFITS (&t, "BITPIX", &i) < 0 || (i != 16 && i != 8 && i != -32)) {
	    sprintf (msg, "BITPIX must be 8, 16 or -32.");
	    resetFImage (&t);
	    return (-1);
	}
	if (getNAXIS (&t, &n1, &n2, msg) < 0) {
	    resetFImage (&t);
	    return (-1);
	}
	resetFImage (&t);

	hdrbytes = r*FITS_HCOLS;
	pixbytes = (long)n1 * n2 * abs(i/8);
	return (complete() ? 0 : 1);
}

int
DssFetch::complete () const
{
	return (pixbytes >= 0 && (long)data.size() >= hdrbytes + pixbytes);
}

int
DssFetch::percent () const
{
	if (pixbytes <= 0)
	    return (0);
	long got = (long)data.size() - hdrbytes;
	if (got > pixbytes)
	    got = pixbytes;
	return ((int)(got * 100 / pixbytes));
}

int
DssFetch::feed (const char *p, int n, char msg[])
{
	if (!gz)
	    data.insert (data.end(), p, p+n);
	else {
	    z_stream *z = (z_stream *)zs;
	    char out[16384];

	    z->next_in = (Bytef *)p;
	    z->avail_in = (uInt)n;
	    while (z->avail_in > 0) {
		z->next_out = (Bytef *)out;
		z->avail_out = sizeof(out);
		int ret = inflate (z, Z_NO_FLUSH);
		data.insert (data.end(), out, out + (sizeof(out) - z->avail_out));
		if (ret == Z_STREAM_END) {
		    /* gunzip also takes another member after this one */
		    if (z->avail_in == 0)
			break;
		    inflateReset (z);
		    continue;
		}
		if (ret != Z_OK && ret != Z_BUF_ERROR) {
		    sprintf (msg, "gzip: %s", z->msg ? z->msg : "bad data");
		    return (-1);
		}
		if (ret == Z_BUF_ERROR && z->avail_out != 0)
		    break;
	    }
	}

	return (digest (msg));
}

int
DssFetch::step (char msg[])
{
	char buf[READCHUNK];
	int s;

	s = ssl_readbytes (&sfd, (unsigned char *)buf, sizeof(buf));
	if (s <= 0) {
	    if (s < 0)
		sprintf (msg, "%s", pixbytes < 0 ? "FITS file header is short"
						  : "FITS file short: read error");
	    else if (pixbytes < 0)
		sprintf (msg, "FITS file header is short");
	    else
		sprintf (msg, "FITS file short after %ld bytes",
						(long)data.size() - hdrbytes);
	    return (-1);
	}
	return (feed (buf, s, msg));
}

int
DssFetch::finish (FImage *fip, char msg[])
{
	if (!complete()) {
	    sprintf (msg, "FITS file is not complete");
	    return (-1);
	}
	return (readFITSmem (data.data(), (int)(hdrbytes + pixbytes), fip, msg));
}

void
DssFetch::close ()
{
	if (zs) {
	    inflateEnd ((z_stream *)zs);
	    delete (z_stream *)zs;
	    zs = NULL;
	}
	if (sfd.ssl) {
	    SSL_free (sfd.ssl);
	    sfd.ssl = NULL;
	}
	if (sfd.fd >= 0) {
	    net_close (sfd.fd);
	    sfd.fd = -1;
	}
}
