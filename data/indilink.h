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
/* indilink.h: the connection from XEphem's INDI panel to an INDI server, without a GUI.
 * [patched] 17, requested by Forrest Cowcat: GUI/xephem/indimenu.cpp wrapped the socket in a
 * FILE (fdopen, setbuf NULL) to fprintf the XML, read it with read(2) and closed it with fclose.
 * A Windows socket is not a C runtime file descriptor, so none of that works there.  Now the XML
 * is formatted here and written with data/net.cpp's sendbytes, read with net_read and parsed
 * with liblilxml; the bytes on the wire are the same as before.
 */
#ifndef INDILINK_H
#define INDILINK_H

#include <stdio.h>

#include "net.h"
#include "lilxml.h"

class IndiLink {
public:
    IndiLink ();
    ~IndiLink ();

    /* connect to host:port.  return 0, or -1 with why in msg[] (then the XML is traced on
     * stdout, as the original did) */
    int open (const char *host, int port, char msg[]);
    void close ();
    int connected () const { return (fd >= 0); }
    int socket () const { return (fd); }	/* for XtAppAddInput */

    /* send the XML to the server: printf-like, the whole text in one go.  Not connected: to
     * stdout if trace_stdout (the panel's test mode and after a failed connect), else nowhere.
     * return 0 if all sent, -1 if not.
     */
    int printf (const char *fmt, ...)
#if defined(__GNUC__)
	__attribute__ ((format (printf, 2, 3)))
#endif
	;
    int trace_stdout;

    /* read what has arrived (one read, as inputCB did) and parse it; got() is called for each
     * whole element (then deleted) or with root NULL and the parser's complaint in msg.
     * return the bytes read, 0 if the server closed the connection, -1 on error (errno).
     */
    int receive (void (*got)(XMLEle *root, const char *msg, void *arg), void *arg);

private:
    int fd;
    LilXML *lp;
};

#endif /* INDILINK_H */
