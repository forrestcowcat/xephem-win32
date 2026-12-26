/*
 * CowKit posix_compat -- POSIX additions to the C runtime headers, for MSVC builds
 * and, from CowKit 0.37.37.00, for MinGW-w64 builds (gcc: -include; see "MinGW-w64" below).
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 *
 * POSIX puts these names in <stdio.h>, <stdlib.h>, <string.h>, <signal.h>,
 * <fcntl.h> and <sys/stat.h>. MSVC has those headers but not these names,
 * and its own headers cannot be replaced by ours (we cannot include "the
 * next" header of the same name with MSVC). So this file is force-included
 * (cl /FI) into the C++ code that needs it -- the Consed target only -- and
 * the original sources stay unchanged.
 *
 * Code: src/posix_files_compat.cpp (standard C++ and C runtime) and
 * src/posix_win32_compat.cpp (the Win32 part: processes, locks, uname, sockets).
 */
#ifndef COWKIT_POSIX_PRELUDE_H
#define COWKIT_POSIX_PRELUDE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <direct.h>
#include <io.h>        /* chmod, access, unlink ... (POSIX: <sys/stat.h>, <unistd.h>) */
#include <strings.h>   /* strcasecmp, strncasecmp (posix_compat) */
#include <sys/types.h>
#include <sys/stat.h>
/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51 "你知道我说的 要补的是 mingw支持吧"): MinGW-w64
   (x64 and i686; gcc's win32 and posix thread models).  MinGW-w64 has most of POSIX's names in its own headers, so
   with it this file and the headers beside it add only what it lacks:
     - a header MinGW-w64 has too (unistd.h, dirent.h, pthread.h, strings.h, libgen.h, sys/types.h, sys/time.h,
       sys/param.h, sys/file.h) includes MinGW-w64's own first (#include_next) and then declares the missing names;
     - the other headers (sys/socket.h, sys/utsname.h, sys/wait.h, pwd.h, regex.h, fnmatch.h, netdb.h ...) are the
       same for both compilers;
     - the MSVC-only renamings below (_unlink, _fsopen, sscanf_s, off_t, stat ...) stay under _MSC_VER: MinGW-w64
       keeps the C runtime's POSIX names and makes off_t / fseeko 64-bit itself with -D_FILE_OFFSET_BITS=64.
   MinGW-w64's own headers that declare a name this file turns into a function-like macro (getcwd) are included
   here, before the macro, so that their declarations are not rewritten later. */
/* [patched] CowKit 0.37.39.00 (found by the XEphem line's 0.37.35.01: "the X builds' -D__MINGW32__ under MSVC"):
   MinGW-w64 is asked for as __MINGW32__ together with __GNUC__.  libX11's and Motif's files are compiled by MSVC
   with -D__MINGW32__ (VcXsrv's defines) and reach these headers; __MINGW32__ alone sent MSVC to #include_next. */
#if (defined(__MINGW32__) && defined(__GNUC__))
#include <unistd.h>
#include <time.h>
#include <process.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ---- <stdio.h> */
#ifndef popen           /* (MinGW-w64's stdio.h has the two already) */
#define popen  _popen
#define pclose _pclose
#endif
/* 64-bit file offsets (the [patched] Consed code uses fseeko for files over 2 GB) */
#ifdef _MSC_VER         /* [patched] CowKit 0.37.37.00: MinGW-w64 has fseeko / ftello (64-bit with _FILE_OFFSET_BITS=64) */
#define fseeko _fseeki64
#define ftello _ftelli64
#endif
/* [patched] m45_05, requested by Forrest Cowcat: off_t and lseek 64-bit too, as MinGW makes
   them with _FILE_OFFSET_BITS=64 and as the Qt 6 line's msvc_qt/msvcPosix_qt.h does: MSVC's
   off_t is a 32-bit long, and the Windows 64-bit fixes brought over from the Qt 6 line (v478)
   keep file offsets in off_t.  sys/types.h is included above, so its typedef is not seen again.
   struct stat's st_size (_off_t) is left alone, as MinGW leaves it.  This header is forced only
   into Consed's own files (/FI), so no library's off_t changes. */
#ifdef _MSC_VER
#define off_t __int64
#define lseek _lseeki64
/* [patched] 0.37.9, requested by Forrest Cowcat: stat() / struct stat 64-bit too (_stat64: the
   function and the struct have the same name, so "struct stat buf; stat(name, &buf)" both turn
   into it; fstat likewise).  MSVC's plain stat is _stat64i32, whose st_size is a 32-bit long: for
   a file over 2 GB it fails (EOVERFLOW), and Consed reads a failing stat as "no such file"
   (FileName::bFileByThisNameExists, the Open dialog's path check, tracefile.cpp).  The m45_05
   note above ("st_size left alone") is replaced by this.  Found while preparing Consed m6_04's
   file-over-2-GB test (tests/bigfiletest.cpp shows both the plain and the mapped call). */
#define stat _stat64
#define fstat _fstat64
#endif

/* [patched] qt3b_m5_02, requested by Forrest Cowcat: MSVC C4996 fixed, not hidden (no
   _CRT_SECURE_NO_WARNINGS / _CRT_NONSTDC_NO_WARNINGS).  The Consed sources now call the bounded
   or reentrant functions (snprintf, vsnprintf, strtok_r, localtime_r, ctime_r; sscanf / fscanf
   with CONSED_SCANF_ROOM, consed/scanfRoom.h), which exist on Linux, Cygwin and Android; what
   MSVC lacks or names differently is given here.  For the rest the call stays as in the
   original and only the name MSVC wants is used:
     - POSIX names MSVC keeps under an underscore (_unlink ...): the same functions;
     - fopen -> _fsopen(..., _SH_DENYNO): fopen's sharing (fopen_s would lock the file
       against other programs);
     - getenv -> cowkit_getenv (_dupenv_s), strerror -> cowkit_strerror (strerror_s);
     - sscanf / fscanf -> sscanf_s / fscanf_s: every %s %c %[ in Consed's calls carries its
       destination's size (CONSED_SCANF_ROOM; tools/check_scanf_room.py).
   Function-like macros, so only calls are renamed.  open / close are not mapped (Consed has
   members called open and close: ofstream::open ...); their three calls use _open / _close
   under _MSC_VER in place. */
#ifdef _MSC_VER
#include <share.h>
#include <process.h>   /* declares getpid( void ): included before the getpid() macro below */
#include <time.h>
#define strtok_r(s, delim, save) strtok_s((s), (delim), (save))
static __inline struct tm *cowkit_localtime_r(const time_t *t, struct tm *result)
{
    return localtime_s(result, t) == 0 ? result : NULL;
}
#define localtime_r(t, result) cowkit_localtime_r((t), (result))
static __inline char *cowkit_ctime_r(const time_t *t, char *buf)   /* buf: 26 characters, as POSIX */
{
    return ctime_s(buf, 26, t) == 0 ? buf : NULL;
}
#define ctime_r(t, buf) cowkit_ctime_r((t), (buf))
static __inline FILE *cowkit_fopen(const char *path, const char *mode)
{
    return _fsopen(path, mode, _SH_DENYNO);
}
#define fopen(path, mode) cowkit_fopen((path), (mode))
char *cowkit_getenv(const char *name);      /* src/posix_files_compat.cpp */
#define getenv(name) cowkit_getenv(name)
char *cowkit_strerror(int errnum);          /* src/posix_files_compat.cpp; one buffer per thread */
#define strerror(errnum) cowkit_strerror(errnum)
#define unlink(path) _unlink(path)
#define access(path, mode) _access((path), (mode))
#ifndef strdup   /* [patched] CowKit 0.37.3, requested by Forrest Cowcat: include/unistd.h maps it too, and
                    a file that includes it before the prelude got C4005 (posix_files_compat.cpp) */
#define strdup(s) _strdup(s)
#endif
#define getpid() _getpid()
#define chmod(path, mode) _chmod((path), (mode))
#define chdir(path) _chdir(path)
#define fdopen(fd, mode) _fdopen((fd), (mode))
/* [patched] 0.37.23.05, requested by Forrest Cowcat (found while porting XEphem): a program whose
   %s %c %[ do not carry sizes (XEphem) defines COWKIT_POSIX_PLAIN_SCANF and keeps the C runtime's
   own sscanf / fscanf -- sscanf_s would read a size that is not there */
#ifndef COWKIT_POSIX_PLAIN_SCANF
#define sscanf(...) sscanf_s(__VA_ARGS__)
#define fscanf(...) fscanf_s(__VA_ARGS__)
#endif
#endif

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat: MinGW-w64.  It has strtok_r; localtime_r / ctime_r only
   with _POSIX_THREAD_SAFE_FUNCTIONS, and then through localtime_s / ctime_s, which Windows XP's msvcrt.dll lacks --
   so here from localtime() / ctime(), whose buffers the C runtime keeps per thread (as cowkit_posix/msvc/msvcPosix.h's
   MinGW section, which a program that forces this file in does not need any more). */
#if (defined(__MINGW32__) && defined(__GNUC__)) && !defined(_POSIX_THREAD_SAFE_FUNCTIONS) && !defined(COWKIT_POSIX_MSVC_MSVCPOSIX_H)
static __inline struct tm *cowkit_localtime_r(const time_t *t, struct tm *result)
{
    struct tm *p = localtime(t);
    if (!p) return NULL;
    *result = *p;
    return result;
}
#define localtime_r(t, result) cowkit_localtime_r((t), (result))
static __inline char *cowkit_ctime_r(const time_t *t, char *buf)   /* buf: 26 characters, as POSIX */
{
    const char *sz = ctime(t);
    size_t n;
    if (!sz) return NULL;
    n = strlen(sz);
    if (n > 25) n = 25;
    memcpy(buf, sz, n);
    buf[n] = 0;
    return buf;
}
#define ctime_r(t, buf) cowkit_ctime_r((t), (buf))
#endif

/* ---- <stdlib.h> */
int setenv(const char *name, const char *value, int overwrite);   /* _putenv_s */
int unsetenv(const char *name);

/* [patched] CowKit 0.37.23.05, requested by Forrest Cowcat: found while porting XEphem.
   pipe(): the C runtime's _pipe, binary, 64 KiB (a Linux pipe's buffer).  O_NONBLOCK: Windows files
   and pipes have no non-blocking mode, so 0 (they open blocking; there are no FIFOs to wait on).
   strptime(): src/posix_text_compat.cpp, checked against glibc (tests/text_compat_test.cpp). */
#define pipe(fds) _pipe((fds), 65536, _O_BINARY)
#ifndef O_NONBLOCK
#define O_NONBLOCK 0
#endif
struct tm;
char *cowkit_strptime(const char *s, const char *format, struct tm *tm);
#define strptime(s, format, tm) cowkit_strptime((s), (format), (tm))
/* Full path with '/' separators, the file must exist (POSIX). resolved needs
   room for PATH_MAX characters. */
char *realpath(const char *path, char *resolved);
void srand48(long seed);                                           /* std::mt19937 */
double drand48(void);
long lrand48(void);

/* ---- <unistd.h> / <direct.h>: getcwd with '/' separators.
   Consed (like the Motif file dialogs, see Xmos.c [patched]) splits paths at
   '/'; Windows accepts '/' everywhere, so the current directory is given the
   same way. A function-like macro: only calls are renamed. */
char *cowkit_getcwd(char *buf, int size);
#define getcwd(buf, size) cowkit_getcwd((buf), (size))

/* ---- <strings.h> (old BSD names) */
#ifndef bzero
#define bzero(p, n) memset((p), 0, (n))
#endif

/* ---- <signal.h>: the C runtime has SIGINT SIGILL SIGFPE SIGSEGV SIGTERM SIGABRT. */
#ifndef SIGHUP
#define SIGHUP  1
#endif
#ifndef SIGQUIT
#define SIGQUIT 3
#endif
#ifndef SIGKILL
#define SIGKILL 9
#endif
#ifndef SIGPIPE
#define SIGPIPE 13
#endif
#ifndef SIGALRM
#define SIGALRM 14
#endif
#ifndef SIGCHLD
#define SIGCHLD 17
#endif
typedef unsigned long sigset_t;
struct sigaction {
    void (*sa_handler)(int);
    sigset_t sa_mask;
    int sa_flags;
};
#ifndef SA_RESTART
#define SA_RESTART 0x10000000
#endif
int sigemptyset(sigset_t *set);
int sigaddset(sigset_t *set, int signum);
/* No SIGCHLD on Windows (no fork): the handler is stored, never called. */
int sigaction(int signum, const struct sigaction *act, struct sigaction *oldact);
/* [patched] CowKit 0.37.23.06, requested by Forrest Cowcat (found while porting XEphem, which blocks
   SIGCHLD around a fork): the mask is kept per thread and returned, nothing is ever delivered
   asynchronously on Windows to be held back.  Values as Linux. */
#ifndef SIG_BLOCK
#define SIG_BLOCK   0
#define SIG_UNBLOCK 1
#define SIG_SETMASK 2
#endif
int sigprocmask(int how, const sigset_t *set, sigset_t *oldset);
/* SIGKILL / SIGTERM: TerminateProcess. 0: does the process exist. */
int kill(pid_t pid, int sig);

/* ---- <fcntl.h>: record locks (whole-file and ranges) via LockFileEx. */
#ifndef F_GETLK
#define F_GETLK  5
#define F_SETLK  6
#define F_SETLKW 7
#endif
#ifndef F_RDLCK
#define F_RDLCK 0
#define F_WRLCK 1
#define F_UNLCK 2
#endif
struct flock {
    short l_type;
    short l_whence;
    long  l_start;
    long  l_len;      /* 0: to the end of the file and beyond */
    pid_t l_pid;
};
int fcntl(int fd, int cmd, ...);

/* ---- <sys/stat.h> */
#ifndef S_ISREG
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#endif
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#ifndef S_ISCHR
#define S_ISCHR(m) (((m) & _S_IFMT) == _S_IFCHR)
#endif
/* [patched] 0.37.23.06 (XEphem): the C runtime has _S_IFIFO (pipes, from fstat) */
#ifndef S_IFIFO
#define S_IFIFO _S_IFIFO
#endif
#ifndef S_ISFIFO
#define S_ISFIFO(m) (((m) & _S_IFMT) == _S_IFIFO)
#endif
/* Windows has one read-only bit: owner, group and others all map to it. */
#ifndef S_IRUSR
#define S_IRUSR _S_IREAD
#define S_IWUSR _S_IWRITE
#define S_IXUSR _S_IEXEC
#define S_IRWXU (S_IRUSR | S_IWUSR | S_IXUSR)
#define S_IRGRP _S_IREAD
#define S_IWGRP _S_IWRITE
#define S_IXGRP _S_IEXEC
#define S_IRWXG (S_IRGRP | S_IWGRP | S_IXGRP)
#define S_IROTH _S_IREAD
#define S_IWOTH _S_IWRITE
#define S_IXOTH _S_IEXEC
#define S_IRWXO (S_IROTH | S_IWOTH | S_IXOTH)
#endif

#ifdef __cplusplus
}

/* POSIX mkdir(path, mode); Windows has no mode bits for directories. */
inline int mkdir(const char *path, int /* mode */) { return _mkdir(path); }

/* 64-bit Windows: MSVC's NULL is the int 0. Passed as the last argument of a
   varargs call (XtVaSetValues (..., NULL), 2129 calls in Consed) it fills only
   4 of the 8 bytes Xt reads as the end-of-list pointer, so the list may not
   end there. nullptr is pointer-sized. Consed uses NULL only as a pointer
   (checked: clang -Wnull-conversion finds no other use). */
#if defined(_WIN64) && defined(_MSC_VER)   /* [patched] CowKit 0.37.37.00: MSVC only (gcc's NULL is __null, pointer-sized) */
#include <stddef.h>
#undef NULL
#define NULL nullptr
#endif
#endif

#endif
