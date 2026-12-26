/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_LIBGEN_H
#define COWKIT_POSIX_LIBGEN_H
/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51 "你知道我说的 要补的是 mingw支持吧"): MinGW-w64.
   MinGW-w64 has <libgen.h>: its own header first, then only what it lacks. */
/* [patched] CowKit 0.37.39.00 (found by the XEphem line's 0.37.35.01: "the X builds' -D__MINGW32__ under MSVC"):
   MinGW-w64 is asked for as __MINGW32__ together with __GNUC__.  libX11's and Motif's files are compiled by MSVC
   with -D__MINGW32__ (VcXsrv's defines) and reach these headers; __MINGW32__ alone sent MSVC to #include_next. */
#if (defined(__MINGW32__) && defined(__GNUC__))
#include_next <libgen.h>
/* (nothing to add) */
#else   /* MSVC */
/* POSIX basename / dirname: they may change the string they are given and
   return a pointer into it (or to a static "." / "/"). Both '/' and '\\'
   count as separators; a drive prefix ("C:") is kept with dirname.
   Code: src/posix_files_compat.cpp */
#ifdef __cplusplus
extern "C" {
#endif
char *basename(char *path);
char *dirname(char *path);
#ifdef __cplusplus
}
#endif
#endif   /* MSVC */
#endif
