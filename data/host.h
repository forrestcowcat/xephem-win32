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
/* host.h: everything the data layer asks of whatever user interface is running.
 *
 * Code in data/ must not include any GUI header (Motif, X11, Qt, windows.h);
 * it calls the host_* functions below and a GUI supplies the answers by
 * deriving from Host. Without a GUI the built-in HeadlessHost is used.
 * Requested by Forrest Cowcat.
 */
#ifndef HOST_H
#define HOST_H

#include "astro.h"

typedef void (*HostFdFn) (void *client);	/* input is ready on a watched fd */

class Host
{
    public:
	virtual ~Host() {}

	/* talking to the user */
	virtual void message (int alert, const char *text) = 0;
	virtual void splash (const char *text) = 0;
	virtual void busy (int on) = 0;
	virtual void progressBegin (void) = 0;
	virtual void progress (int percent) = 0;
	virtual void progressEnd (void) = 0;
	virtual void cancelBegin (void) = 0;	/* offer a Stop button */
	virtual void cancelEnd (void) = 0;

	/* saved settings */
	virtual const char *getRes (const char *name, const char *def) = 0;
	virtual void setRes (const char *name, const char *val) = 0;
	virtual void registerRes (const char *name, char *category) = 0;

	virtual char *privateDir (void) = 0;		/* per-user files go here */

	/* event loop: id is only valid until unwatched */
	virtual long watchFd (int fd, HostFdFn fn, void *client) = 0;
	virtual void unwatchFd (long id) = 0;

	/* whether the user pressed Stop (offered with cancelBegin) */
	virtual int cancelled (void) = 0;

	/* application state */
	virtual Now *now (void) = 0;
	virtual int wantAltNames (void) = 0;
	virtual int wantFavSingle (void) = 0;
	virtual void objectsChanged (int appended) = 0;
	virtual void catalogsChanged (void) = 0;
	virtual void favAdd (Obj *op) = 0;
	virtual int favLoaded (void) = 0;
	virtual Obj *favScan (int *np, int typemask) = 0;
};

extern void host_install (Host *hp);	/* NULL: back to headless */
extern Host &xehost (void);

/* handy plain-function spellings */
extern void host_msg (int alert, const char *fmt, ...)	/* [patched] 17: printf-checked */
#if defined(__GNUC__)
	__attribute__ ((format (printf, 2, 3)))
#endif
	;
extern void host_splash (const char *fmt, ...);

/* malloc family that gives up loudly, as the Xt versions did */
extern void *host_alloc (size_t n);
extern void *host_realloc (void *p, size_t n);
extern char *host_strdup (const char *s);

#endif /* HOST_H */
