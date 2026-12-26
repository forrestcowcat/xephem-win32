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
/* CowKit 0.16.6: moved from the Consed Qt port (29.2.5.64, third_party/msvc_qt/unistd.h), where it was the
 * port's own code (Consed's original code has nothing of it).  The comments still tell of
 * Consed, where it was first used. */
/* msvc_qt/unistd.h -- [patched] Qt port (29.0.5.03), MSVC build only
 * (skeleton.pro puts msvc_qt/ on the include path only for win32-msvc).
 *
 * MSVC has no <unistd.h>; 54 original files and 18 samtools files include
 * it.  This is what MinGW64's unistd.h (and its io.h) give the MinGW build:
 * io.h, process.h, getopt.h (getopt / optarg: samtools' bam_md.c, bam_sort.c,
 * bam_cat.c; MinGW-w64's own getopt.h and getopt.c, v12.0.0, unchanged), the
 * SEEK_ and STDIN_FILENO.. constants, sleep(), usleep(), ftruncate(); plus direct.h (getcwd, chdir, rmdir) and the access() modes
 * F_OK / R_OK / W_OK, which MinGW's io.h has and MSVC's does not.
 * X_OK is 0 (exists): MSVC's _access() rejects mode 1 as an invalid
 * parameter, and Windows has no execute permission to test. */
#ifndef MSVC_QT_UNISTD_H
#define MSVC_QT_UNISTD_H

#include <io.h>
#include <process.h>
/* as MinGW's unistd.h: getopt.h then leaves out getopt_long.  CowKit 0.16.6:
   CowKit has no getopt.h (MinGW-w64's is not Forrest Cowcat's work; Consed
   keeps it in third_party/msvc_qt/): the program puts one on its include
   path, or defines COWKIT_POSIX_NO_GETOPT to go without getopt.  (Not
   __has_include: MSVC's C compiler, which compiles the .c files that include
   this, may not know it.) */
#define __UNISTD_H_SOURCED__ 1
#ifndef COWKIT_POSIX_NO_GETOPT
#include "getopt.h"
#endif
#include <direct.h>
#include <stdlib.h>
#include <sys/types.h>

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

#ifndef STDIN_FILENO
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif

#ifndef F_OK
#define F_OK 0
#define W_OK 2
#define R_OK 4
#define X_OK 0
#endif

#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) void __stdcall Sleep( unsigned long dwMilliseconds );
#ifdef __cplusplus
}
#endif

static __inline unsigned int sleep( unsigned int nSeconds ) {
   Sleep( (unsigned long) nSeconds * 1000 );
   return 0;
}

typedef unsigned int useconds_t;
static __inline int usleep( useconds_t nMicroseconds ) {
   Sleep( (unsigned long) ( nMicroseconds / 1000 ) );
   return 0;
}

static __inline int ftruncate( int nFd, __int64 lLength ) {
   return _chsize_s( nFd, lLength ) == 0 ? 0 : -1;
}

#endif /* MSVC_QT_UNISTD_H */
