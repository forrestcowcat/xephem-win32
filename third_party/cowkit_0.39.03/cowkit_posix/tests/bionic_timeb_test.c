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
/* bionic_timeb_test.c -- CowKit 0.37.41.00, requested by Forrest Cowcat: cowkit_posix/bionic's
 * <sys/timeb.h> (the header Android's C library lacks), compiled as C and run on a system that is
 * not Android: the struct's members are there and ftime() gives the clock's time.
 * (cowkit_posix/bionic/include is first on this program's include path, before the system's own.) */
#include <sys/timeb.h>
#include <stdio.h>
#include <time.h>

#ifndef COWKIT_POSIX_BIONIC_SYS_TIMEB_H
#error "this test is to be compiled with cowkit_posix/bionic/include first on the include path"
#endif

int main( void )
{
   struct timeb tb;
   time_t tBefore, tAfter;
   int nFailed = 0;
   tb.time = 0; tb.millitm = 9999; tb.timezone = 77; tb.dstflag = 77;
   tBefore = time( NULL );
   if ( ftime( &tb ) != 0 ) { printf( "FAIL: ftime() did not return 0\n" ); ++nFailed; }
   tAfter = time( NULL );
   if ( tb.time < tBefore || tb.time > tAfter ) { printf( "FAIL: ftime()'s seconds are not the clock's\n" ); ++nFailed; }
   if ( tb.millitm > 999 ) { printf( "FAIL: milliseconds %u\n", (unsigned) tb.millitm ); ++nFailed; }
   if ( tb.timezone != 0 || tb.dstflag != 0 ) { printf( "FAIL: timezone / dstflag not 0\n" ); ++nFailed; }
   printf( "bionic_timeb_test: 4 checks, %d failed\n", nFailed );
   return nFailed;
}
