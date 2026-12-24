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
/* host.cpp: the installed Host, plus a headless one for tests and tools.
 * Requested by Forrest Cowcat.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <string>

#include "host.h"

namespace {

class HeadlessHost : public Host
{
    public:
	void message (int, const char *text) override { fprintf (stderr, "%s\n", text); }
	void splash (const char *) override {}
	void busy (int) override {}
	void progressBegin (void) override {}
	void progress (int) override {}
	void progressEnd (void) override {}
	void cancelBegin (void) override {}
	void cancelEnd (void) override {}

	const char *
	getRes (const char *name, const char *def) override
	{
	    auto it = res.find (name);
	    return (it == res.end() ? def : it->second.c_str());
	}
	void setRes (const char *name, const char *val) override { res[name] = val ? val : ""; }
	void registerRes (const char *, char *) override {}

	char *privateDir (void) override { static char dot[] = "."; return (dot); }

	long watchFd (int, HostFdFn, void *) override { return (0); }
	void unwatchFd (long) override {}

	int cancelled (void) override { return (0); }

	Now *now (void) override { return (&hnow); }
	int wantAltNames (void) override { return (0); }
	int wantFavSingle (void) override { return (0); }
	void objectsChanged (int) override {}
	void catalogsChanged (void) override {}
	void favAdd (Obj *) override {}
	int favLoaded (void) override { return (0); }
	Obj *favScan (int *, int) override { return (NULL); }

    private:
	std::map<std::string, std::string> res;
	Now hnow = {};
};

Host *current;

} // namespace

void
host_install (Host *hp)
{
	current = hp;
}

Host &
xehost()
{
	static HeadlessHost headless;

	return (current ? *current : headless);
}

void
host_msg (int alert, const char *fmt, ...)
{
	char buf[4096];
	va_list ap;

	va_start (ap, fmt);
	(void) vsnprintf (buf, sizeof(buf), fmt, ap);
	va_end (ap);
	xehost().message (alert, buf);
}

void
host_splash (const char *fmt, ...)
{
	char buf[4096];
	va_list ap;

	va_start (ap, fmt);
	(void) vsnprintf (buf, sizeof(buf), fmt, ap);
	va_end (ap);
	xehost().splash (buf);
}

void *
host_realloc (void *p, size_t n)
{
	void *q = realloc (p, n ? n : 1);

	if (!q) {
	    fprintf (stderr, "No memory for %lu bytes\n", (unsigned long)n);
	    abort();
	}
	return (q);
}

void *
host_alloc (size_t n)
{
	return (host_realloc (NULL, n));
}

char *
host_strdup (const char *s)
{
	return (strcpy (static_cast<char *>(host_alloc (strlen(s)+1)), s));
}
