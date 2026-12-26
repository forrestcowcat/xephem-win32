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
// posix_main.cpp -- CowKit 0.16.6: runs every cowkit_posix test class (a QCoreApplication).  The
// exit code is the number of classes with failures.  (Only the tests use Qt.)

#include <QCoreApplication>

int runTextLineTest( int argc, char** argv );
int runKillProcessTest( int argc, char** argv );
#ifdef _MSC_VER
int runMsvcHeadersTest( int argc, char** argv );
#endif

int main( int argc, char** argv )
{
   QCoreApplication app( argc, argv );
   int nFailed = 0;
   nFailed += runTextLineTest( argc, argv ) != 0;
   nFailed += runKillProcessTest( argc, argv ) != 0;
#ifdef _MSC_VER
   nFailed += runMsvcHeadersTest( argc, argv ) != 0;
#endif
   return nFailed;
}
