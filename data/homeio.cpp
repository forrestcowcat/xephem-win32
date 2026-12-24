/* functions to support paths relative to HOME, other misc io. */

#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "xedata.h"
#include "host.h"


/* if path starts with `~' replace with $HOME.
 * if path starts with '.' replace with pwd.
 * we also remove any leading or trailing blanks, and trailing / or \
 * caller should save returned string before calling us again.
 */
char *
expand_home (const char *path)
{
	static char *mpath;
	static char *home;
	static char *pwd;
	static int homel;
	static int pwdl;
	const char *p;
	int l;

	/* get home, if we don't already know it */
	if (!home) {
	    home = getenv ("HOME");
	    if (home)
		homel = (int)strlen (home);
	}

	/* get pwd, if we don't already know it */
	if (!pwd) {
	    pwd = getcwd (NULL, 0);
	    if (pwd)
		pwdl = (int)strlen (pwd);
	}

	/* start mpath so we can always just use realloc */
	if (!mpath)
	    mpath = static_cast<char *>(malloc (1));

	/* skip leading blanks */
	l = (int)strlen (path);
	while (*path == ' ') {
	    path++;
	    l--;
	}

	/* drop any trailing baggage from the length.
	 * N.B. the original wrote '\0' into the caller's string here, which
	 *   crashes on a string literal; we only shorten l.
	 */
	for (p = &path[l-1]; p >= path; --l)
	    if (*p == ' ' || *p == '/' || *p == '\\')
		p--;
	    else
		break;

	/* prepend home if starts with ~ or pwd if starts with . */
	if (l > 0 && path[0] == '~' && home)
	    sprintf (mpath = static_cast<char *>(realloc (mpath, homel+l)), "%s%.*s", home, l-1, path+1);
	else if (l > 0 && path[0] == '.' && pwd)
	    sprintf (mpath = static_cast<char *>(realloc (mpath, pwdl+l)), "%s%.*s", pwd, l-1, path+1);
	else
	    sprintf (mpath = static_cast<char *>(realloc(mpath, l+1)), "%.*s", l, path);

	return (mpath);
}

/* like fopen() but substitutes HOME if name starts with '~'
 */
FILE *
fopenh (const char * name, const char * how)
{
	return (fopen (expand_home(name), how));
}

/* like fopen() but uses Private then Share/sdir dirs unless starts with / or ~.
 * return fp else NULL if not found.
 */
FILE *
fopendq (const char *fn, const char *sdir, const char *how)
{
	char buf[1024];
	FILE *fp;

	if (fn[0] == '/' || fn[0] == '~')
	    return (fopenh(fn, how));
#ifdef _WIN32
	/* 67: C:... and \\server\... are whole names too (BUGFIXES 53) */
	if (fn[0] == '\\' || (fn[0] && fn[1] == ':'))
	    return (fopenh(fn, how));
#endif

	if (strchr (how, 'r')) {
	    /* open for reading -- check plane then both special dirs */
	    fp = fopenh (fn, how);
	    if (fp)
		return (fp);
	    sprintf (buf, "%s/%s", xehost().privateDir(), fn);
	    fp = fopenh (buf, how);
	    if (fp)
		return (fp);
	    sprintf (buf, "%s/%s/%s", getShareDir(), sdir?sdir:".", fn);
	    fp = fopenh (buf, how);
	    if (fp)
		return (fp);
	} else {
	    /* always create in private dir */
	    sprintf (buf, "%s/%s", xehost().privateDir(), fn);
	    fp = fopenh (buf, how);
	    if (fp)
		return (fp);
	}

	/* nope */
	return (NULL);
}

/* like fopendq() but issues xe_msg() if fails.
 */
FILE *
fopend (char *fn, const char *sdir, const char *how)
{
	FILE *fp = fopendq (fn, sdir, how);

	if (!fp)
	    host_msg (1, "%s:\n%s", fn, syserrstr());

	return (fp);
}

/* like open(2) but substitutes HOME if name starts with '~'.
 */
int
openh (const char *name, int flags, ...)
{
	va_list ap;
	int perm;

	va_start (ap, flags);
	perm = va_arg (ap, int);
	va_end (ap);

	return (open (expand_home(name), flags, perm));
}

/* return 0 if the given file exists, else -1.
 * substitute HOME if name starts with '~'.
 */
int
existsh (char * name)
{
	struct stat s;

	return (stat (expand_home(name), &s));
}

/* like existsh() but uses Private then Share/sdir dirs unless starts
 * with / or ~.  
 */
int
existd (char *name, char *sdir)
{
	FILE *fp = fopendq (name, sdir, "r");
	if (fp) {
	    fclose (fp);
	    return (0);
	}
	return (-1);
}

/* fill and return buf with a unique temporary file name containing the given
 * name and suffix
 */
char *
tempfilename (char *buf, const char *name, const char *suffix)
{
	sprintf (buf, "%s/%s%06ld%010ld%s%s", xehost().privateDir(), name,
	    (long)getpid(), (long)time(NULL), *suffix=='.' ? "" : ".", suffix);
	return (buf);
}

/* get the anchor for all of xephem's support files.
 * use TELHOME env first, else ShareDir X resource, else current dir.
 */
char *
getShareDir()
{
	static char *basedir;

	if (!basedir) {
	    char *th = getenv ("TELHOME");
	    if (th) {
		basedir = static_cast<char *>(malloc (strlen(th) + 10));
		if (basedir) {
		    (void) sprintf (basedir, "%s/xephem", th);
		    if (existsh(basedir) < 0) {
			(void) sprintf (basedir, "%s/archive", th);
			if (existsh(basedir) < 0) {
			    free (basedir);
			    basedir = NULL;
			}
		    }
		}
	    }
	    if (!basedir) {
		char *homebase = expand_home (xehost().getRes ("ShareDir", "."));
		basedir = strcpy(static_cast<char *>(malloc(strlen(homebase)+1)), homebase);
	    }
	}

	return (basedir);

}

/* return a string for whatever is in errno right now.
 * I never would have imagined it would be so crazy to turn errno into a string!
 */
char *
syserrstr ()
{
#if defined(__STDC__) || defined(__cplusplus)	/* [patched] 11: MSVC defines __STDC__ only for C, not C++ (requested by Forrest Cowcat) */
/* some older gcc don't have strerror */
#ifdef _WIN32
/* [patched] 68: a socket's trouble has a number of its own there, which strerror does not know */
	static const struct {
	    int e;
	    const char *s;
	} wsa[] = {
	    {10013, "Permission denied"}, {10035, "Operation would block"}, {10038, "Not a socket"},
	    {10048, "Address already in use"}, {10049, "Cannot assign requested address"},
	    {10050, "Network is down"}, {10051, "Network is unreachable"},
	    {10053, "Connection aborted"}, {10054, "Connection reset by peer"}, {10057, "Not connected"},
	    {10060, "Connection timed out"}, {10061, "Connection refused"}, {10064, "Host is down"},
	    {10065, "No route to host"}, {11001, "Host not found"},
	};
	for (const auto &w : wsa)
	    if (w.e == errno)
		return (const_cast<char *>(w.s));
#endif
return (strerror (errno));
#else
#if defined(VMS)
#include <errno.h>
#include <perror.h>
#else
#if !defined(__FreeBSD__) && !defined(__EMX__)
/* this is aready in stdio.h on FreeBSD */
/* this is already in stdlib.h in EMX   M. Goldberg 27 January 1997 for OS/2 */
extern char *sys_errlist[];
#endif
extern int errno;
#endif
return (sys_errlist[errno]);
#endif
}

