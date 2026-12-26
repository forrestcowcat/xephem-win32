/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_posix: what POSIX / Unix gives a program and Windows does not (and the other way round),
 * written from scratch (first for Forrest Cowcat's Qt port of Consed, where it was the port's own
 * code; no Consed, MinGW or POSIX code is used). Names follow POSIX and the C library so that
 * ported code keeps its call sites. Uses only the C / C++ standard library and the system's own
 * API (Windows: windows.h).
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
/* CowKit 0.16.6: moved from the Consed Qt port (29.2.5.64, third_party/msvc_qt/msvcPosix_qt.h), where it was the
 * port's own code (Consed's original code has nothing of it).  The comments still tell of
 * Consed, where it was first used. */
/* msvc_qt/msvcPosix_qt.h -- [patched] Qt port (29.0.5.03), MSVC build only.
 *
 * Forced into every file that the MSVC (VS2019) build compiles: the original
 * .cpp and .c files, samtools-0.1.18 and the port's own files (skeleton.pro,
 * win32-msvc: -FI).  The MinGW and Linux builds never see it.
 *
 * It gives MSVC what MinGW64 gives the MinGW build without being asked, so
 * the original files compile unchanged:
 *   - _FILE_OFFSET_BITS=64: MinGW then makes off_t, lseek, fseeko and ftello
 *     64-bit (_mingw_off_t.h, io.h, stdio.h); MSVC has no such switch, and
 *     its off_t is a 32-bit long.  The same four here (stat is left alone,
 *     as MinGW leaves it).
 *   - strcasecmp / strncasecmp (MinGW's string.h; MSVC: _stricmp, _strnicmp).
 *   - ssize_t (MinGW's sys/types.h).
 * The POSIX headers MSVC lacks are in this folder too: unistd.h, strings.h.
 * (CowKit 0.16.6: Consed's folder also has dirent.h, getopt.h / .c and
 * regex.h; they are not Forrest Cowcat's work, or tie to TRE, and stay in the
 * program.) */
#ifndef COWKIT_POSIX_MSVC_MSVCPOSIX_H
#define COWKIT_POSIX_MSVC_MSVCPOSIX_H

#ifdef _MSC_VER

#include <sys/types.h>
#include <stdio.h>
#include <io.h>
#include <string.h>

/* off_t: the typedef in sys/types.h (included above, so it is not seen
   again) is long; from here on it is 64 bits, as MinGW's */
#define off_t __int64
#define lseek _lseeki64
#define fseeko _fseeki64
#define ftello _ftelli64

#define strcasecmp _stricmp
#define strncasecmp _strnicmp

#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef __int64 ssize_t;
#endif

/* (29.1.0.0) three more that MinGW has and MSVC lacks, defined as MinGW
   defines them:
   - popen / pclose (MinGW's stdio.h: #define popen _popen) -- 9 original
     files;
   - pid_t (MinGW's sys/types.h: __int64 on 64-bit Windows) --
     locatedFragment.cpp, printMemory.cpp;
   - the permission bits S_IRUSR .. S_IWOTH (MinGW's sys/stat.h) --
     openLogFiles.cpp, writeNewAceFileNameToFile.cpp. */
#define popen _popen
#define pclose _pclose

#ifndef _PID_T_
#define _PID_T_
#ifdef _WIN64
typedef __int64 pid_t;
#else
typedef int pid_t;
#endif
#endif

#include <sys/stat.h>
#ifndef S_IRUSR
#define S_IRUSR _S_IREAD
#define S_IWUSR _S_IWRITE
#define S_IXUSR _S_IEXEC
#define S_IRWXU (_S_IREAD | _S_IWRITE | _S_IEXEC)
#define S_IRGRP (S_IRUSR >> 3)
#define S_IWGRP (S_IWUSR >> 3)
#define S_IXGRP (S_IXUSR >> 3)
#define S_IRWXG (S_IRWXU >> 3)
#define S_IROTH (S_IRGRP >> 3)
#define S_IWOTH (S_IWGRP >> 3)
#define S_IXOTH (S_IXGRP >> 3)
#define S_IRWXO (S_IRWXG >> 3)
#endif

/* CowKit 0.37.26 (Consed 29.4.0.05; first in Consed's Qt 29.2.5.82 copy of this file), requested by Forrest Cowcat: localtime_r / ctime_r / strtok_r -- the
   files the Qt 6 line now shares with the Motif line call them (the Motif line's MSVC C4996 fixes;
   Linux, macOS and Android have them).  The same functions, with MSVC's names. */
#include <time.h>
#include <string.h>
static __inline struct tm *localtime_r( const time_t *pTime, struct tm *pResult )
{
    return localtime_s( pResult, pTime ) == 0 ? pResult : NULL;
}
static __inline char *ctime_r( const time_t *pTime, char *szResult )   /* szResult: 26 characters, as POSIX */
{
    return ctime_s( szResult, 26, pTime ) == 0 ? szResult : NULL;
}
#define strtok_r( s, delim, save ) strtok_s( ( s ), ( delim ), ( save ) )

#endif /* _MSC_VER */

#if defined(_WIN32) && !defined(_MSC_VER)
/* CowKit 0.37.26 (Consed 29.4.0.05; first in Consed's Qt 29.2.5.82 copy of this file), requested by Forrest Cowcat:
   MinGW (gcc, llvm-mingw clang; a program may force this file into its MinGW build too).  MinGW has strtok_r; localtime_r / ctime_r only with
   _POSIX_THREAD_SAFE_FUNCTIONS, and then through localtime_s / ctime_s, which the Windows XP
   msvcrt.dll lacks -- so here from localtime() / ctime(), whose buffers MinGW's CRT keeps per
   thread. */
#include <time.h>
#include <string.h>
#ifndef _POSIX_THREAD_SAFE_FUNCTIONS
static __inline struct tm *localtime_r( const time_t *pTime, struct tm *pResult )
{
    struct tm *p = localtime( pTime );
    if ( !p ) return NULL;
    *pResult = *p;
    return pResult;
}
static __inline char *ctime_r( const time_t *pTime, char *szResult )   /* szResult: 26 characters */
{
    const char *sz = ctime( pTime );
    if ( !sz ) return NULL;
    size_t n = strlen( sz );
    if ( n > 25 ) n = 25;
    memcpy( szResult, sz, n );
    szResult[ n ] = 0;
    return szResult;
}
#endif
#endif /* MinGW */


#endif /* COWKIT_POSIX_MSVC_MSVCPOSIX_H */
