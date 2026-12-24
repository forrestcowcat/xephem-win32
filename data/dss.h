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
/* dss.h: Digitized Sky Survey images from ESO or STScI, without a GUI and without other programs.
 * [patched] 16, requested by Forrest Cowcat: GUI/xephem/skyfits.cpp used to fork a child to
 * decrypt the https stream and fork/exec gunzip to decompress it, each feeding the next through a
 * pipe; neither works on Windows.  Now the stream is read here, in the same process, and
 * decompressed with zlib (libz/ in this tree).
 */
#ifndef DSS_H
#define DSS_H

#include <stddef.h>
#include <string>
#include <vector>

#include "net.h"
#include "ip.h"

enum DssServer { DSS_ESO, DSS_STSCI };
enum DssSurvey { DSS_SURVEY_1, DSS_SURVEY_2R, DSS_SURVEY_2B };

/* the GET command for the image at ra/dec (rads, J2000), fov x fov arcmin, into buf[n].
 * gz: ask for it gzip-compressed.  return the host to send it to.
 */
extern const char *dss_command (DssServer s, DssSurvey v, double ra, double dec, double fov,
    int gz, char *buf, size_t n);

/* whether a line of the reply's HTTP header says a FITS file follows */
extern int dss_saw_fits (DssServer s, const char *line);

/* one download: the reply's body, decompressed if gz, collected until the FITS file is complete */
class DssFetch {
public:
    XE_SSL_FD sfd;		/* the connection; ssl NULL: plain socket (or pipe, for tests) */

    DssFetch ();
    ~DssFetch ();
    int open (const char *host, char *cmd, char msg[]);	/* httpsGET */
    int line (char buf[], int max);			/* a line of the HTTP header */
    void body (int gz);				/* the header is done; body follows */
    int readable ();				/* data waiting, without blocking */
    int step (char msg[]);			/* read and digest one chunk: see below */
    int feed (const char *p, int n, char msg[]);	/* digest n bytes as read */
    int header_done () const { return (pixbytes >= 0); }
    int complete () const;
    int percent () const;			/* of the pixels, as readIncFITS's caller showed */
    int finish (FImage *fip, char msg[]);	/* the FITS image, once complete */
    void close ();

    /* step() and feed(): 1 ok, more to come; 0 the FITS file is complete; -1 error in msg */

private:
    int gz;
    void *zs;				/* z_stream */
    std::vector<char> data;		/* the FITS file so far */
    long hdrbytes, pixbytes;		/* sizes once the FITS header is in, else -1 */
    int digest (char msg[]);
};

#endif /* DSS_H */
