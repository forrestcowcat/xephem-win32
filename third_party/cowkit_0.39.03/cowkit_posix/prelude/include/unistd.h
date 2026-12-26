/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_UNISTD_H
#define COWKIT_POSIX_UNISTD_H
/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51 "你知道我说的 要补的是 mingw支持吧"): MinGW-w64.
   MinGW-w64 has <unistd.h>: its own header first, then only what it lacks. */
/* [patched] CowKit 0.37.39.00 (found by the XEphem line's 0.37.35.01: "the X builds' -D__MINGW32__ under MSVC"):
   MinGW-w64 is asked for as __MINGW32__ together with __GNUC__.  libX11's and Motif's files are compiled by MSVC
   with -D__MINGW32__ (VcXsrv's defines) and reach these headers; __MINGW32__ alone sent MSVC to #include_next. */
#if (defined(__MINGW32__) && defined(__GNUC__))
#include_next <unistd.h>
#include <sys/types.h>   /* the prelude's: uid_t, gid_t */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* (sleep, getpid, access, the *_OK modes: MinGW-w64's own) */
uid_t getuid(void);
uid_t geteuid(void);
gid_t getgid(void);
gid_t getegid(void);
/* fork: cowkit_fork (returns -1, errno ENOSYS) behind a macro -- gcc knows fork as a built-in that returns int, and
   MinGW-w64's pid_t is 64 bits wide on 64-bit Windows.  A function-like macro: only calls are renamed. */
pid_t cowkit_fork(void);
#define fork() cowkit_fork()
pid_t getppid(void);
void *sbrk(intptr_t increment);
int cowkit_socket_read(int socket, void *buffer, unsigned int count);
int cowkit_socket_close(int socket);
#ifdef __cplusplus
}
#endif
#else   /* MSVC */
/* MSVC has no <unistd.h>. Its pieces live in the C runtime headers below. */
#include <io.h>
#include <process.h>
/* C built with __STDC__ (the X libraries, the tier-2 server): the C runtime
   hides getpid then; this is its own name for it. */
#if defined(__STDC__) && !defined(__cplusplus) && !defined(getpid)
#define getpid _getpid
#endif
#include <direct.h>
#include <sys/types.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* One user on Windows: compatibility uid 1000, gid 0 (src/posix_files_compat.cpp). */
/* sleep in whole seconds, with std::this_thread (src/posix_files_compat.cpp).
   The name is in parentheses: X11/Xw32defs.h and Xwindows.h may already have
   made sleep(x) a macro for Sleep(); a name in parentheses is not expanded. */
unsigned int (sleep)(unsigned int seconds);
uid_t getuid(void);
uid_t geteuid(void);
gid_t getgid(void);
gid_t getegid(void);
/* Windows cannot copy a running process: fork() returns -1 with errno
   ENOSYS, and callers take their "fork failed" path (src/posix_files_compat.cpp). */
pid_t fork(void);
/* The process that started this one (Toolhelp snapshot), or 0 if it has
   already ended (src/posix_win32_compat.cpp). */
pid_t getppid(void);
/* No program break on Windows: sbrk(0) returns a fixed address, any other
   increment fails with ENOMEM (src/posix_files_compat.cpp). */
void *sbrk(intptr_t increment);
/* Sockets are not C runtime file descriptors on Windows, so read() and
   close() do not work on them. Used by the [patched] Consed socket code
   (src/posix_win32_compat.cpp). */
int cowkit_socket_read(int socket, void *buffer, unsigned int count);
int cowkit_socket_close(int socket);
#ifdef __cplusplus
}
#endif
/* access() modes. The C runtime rejects mode 1 (execute) as an invalid
   parameter, so X_OK checks for reading, as in X11/Xw32defs.h. */
#ifndef F_OK
#define F_OK 0
#endif
#ifndef W_OK
#define W_OK 2
#endif
#ifndef R_OK
#define R_OK 4
#endif
#ifndef X_OK
#define X_OK R_OK
#endif
/* The X builds define __STDC__, which hides putenv in <stdlib.h>; the C runtime
   has it as _putenv. <stdlib.h> first, so its own declarations are not renamed. */
#include <stdlib.h>
#ifndef putenv
#define putenv _putenv
#endif
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strdup
#define strdup _strdup
#endif
#endif   /* MSVC */
#endif
