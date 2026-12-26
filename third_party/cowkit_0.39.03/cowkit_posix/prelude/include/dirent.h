/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_DIRENT_H
#define COWKIT_POSIX_DIRENT_H
/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51 "你知道我说的 要补的是 mingw支持吧"): MinGW-w64.
   MinGW-w64 has <dirent.h>: its own header first, then only what it lacks. */
/* [patched] CowKit 0.37.39.00 (found by the XEphem line's 0.37.35.01: "the X builds' -D__MINGW32__ under MSVC"):
   MinGW-w64 is asked for as __MINGW32__ together with __GNUC__.  libX11's and Motif's files are compiled by MSVC
   with -D__MINGW32__ (VcXsrv's defines) and reach these headers; __MINGW32__ alone sent MSVC to #include_next. */
#if (defined(__MINGW32__) && defined(__GNUC__))
#include_next <dirent.h>
/* (nothing to add) */
#else   /* MSVC */
/* opendir / readdir / closedir, written with std::filesystem
   (src/posix_files_compat.cpp). Like POSIX, "." and ".." come first. */
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define COWKIT_NAME_MAX 259

struct dirent {
    long           d_ino;       /* always 0 on Windows */
    unsigned short d_reclen;    /* sizeof(struct dirent) */
    unsigned char  d_type;      /* DT_DIR, DT_REG or DT_UNKNOWN */
    char           d_name[COWKIT_NAME_MAX + 1];
};

#define DT_UNKNOWN 0
#define DT_DIR     4
#define DT_REG     8

typedef struct cowkit_DIR DIR;

DIR *opendir(const char *name);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);
void rewinddir(DIR *dir);

#ifdef __cplusplus
}
#endif
#endif   /* MSVC */
#endif
