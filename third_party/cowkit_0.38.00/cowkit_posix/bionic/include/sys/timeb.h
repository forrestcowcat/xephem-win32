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
/* cowkit_posix/bionic/include/sys/timeb.h -- CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23:
 * the Android line's own parts join CowKit): <sys/timeb.h> for Android.
 *
 * Android's C library (Bionic) has no <sys/timeb.h>: ftime() is gone from it.  Old Unix programs still
 * include the header, often only for a "struct timeb" member that nothing fills.  This is the header
 * whole: the struct as glibc has it, and ftime() from clock_gettime().
 *
 * From the Android build of his Qt port of Consed (android_qt/include/sys/timeb.h, 29.2.5.53), where
 * consedParameters.h includes <sys/timeb.h> for its member "struct timeb tp".
 *
 * Use: put cowkit_posix/bionic/include on the include path of an Android build only (CMake:
 * if(ANDROID); qmake: android { INCLUDEPATH += ... }).  It also compiles on Linux, where the system
 * has the header itself and this one is only for its test. */
#ifndef COWKIT_POSIX_BIONIC_SYS_TIMEB_H
#define COWKIT_POSIX_BIONIC_SYS_TIMEB_H
#include <time.h>
struct timeb {
   time_t         time;      /* seconds since the Epoch */
   unsigned short millitm;   /* milliseconds */
   short          timezone;  /* minutes west of Greenwich */
   short          dstflag;   /* nonzero if daylight saving time */
};
static inline int ftime( struct timeb* tp ) {
   struct timespec ts;
   if ( clock_gettime( CLOCK_REALTIME, &ts ) != 0 ) return -1;
   tp->time = ts.tv_sec;
   tp->millitm = (unsigned short) ( ts.tv_nsec / 1000000 );
   tp->timezone = 0;
   tp->dstflag = 0;
   return 0;
}
#endif
