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
// posix_consed_diff.cpp -- CowKit 0.16.6: Consed's own textLine_qt.h (copied from the Consed tree
// given to CMake as COWKIT_CONSED_DIR) beside cowkit_posix's stdio/textLine.h, given the same
// random files and buffer sizes: every line the same.
//   posix_consed_diff             : exit code = number of differences
//   posix_consed_diff --negative  : CowKit's files get one more "\r"; differences must show

#include "textLine_qt.h"
#include <cowkit_posix/stdio/textLine.h>

#include <QFile>
#include <QRandomGenerator>
#include <QTemporaryFile>
#include <cstdio>

int main( int argc, char** argv )
{
   const bool bNegative = argc > 1 && qstrcmp( argv[ 1 ], "--negative" ) == 0;
   QRandomGenerator rng( 20261201 );
   long nChecks = 0, nDiffs = 0;
   const char ac[] = { 'A', 'C', 'G', 'T', '*', '\r', '\n', '\n', ' ' };
   for ( int nFile = 0; nFile < 3000; ++nFile ) {
      QByteArray ab;
      const int nLength = rng.bounded( 400 );
      for ( int n = 0; n < nLength; ++n ) ab += ac[ rng.bounded( (int) sizeof( ac ) ) ];
      if ( rng.bounded( 2 ) ) ab.replace( "\n", "\r\n" );
      const int nSize = 2 + rng.bounded( 60 );
      QList<QByteArray> lists[ 2 ];
      for ( int nSide = 0; nSide < 2; ++nSide ) {
         QTemporaryFile file;
         if ( !file.open() ) return 1;
         file.write( nSide == 1 && bNegative ? ab + "\r" : ab );
         file.close();
         FILE* p = std::fopen( QFile::encodeName( file.fileName() ).constData(), "rb" );
         QByteArray abLine( nSize, '\0' );
         while ( nSide == 0 ? fgetsWithoutCarriageReturn_qt( abLine.data(), nSize, p )
                            : cowkit::posix::fgetsWithoutCarriageReturn( abLine.data(), nSize, p ) )
            lists[ nSide ] << QByteArray( abLine.constData() );
         std::fclose( p );
      }
      ++nChecks;
      if ( lists[ 0 ] != lists[ 1 ] ) {
         if ( ++nDiffs == 1 && !bNegative ) std::printf( "DIFF file %d, buffer %d\n", nFile, nSize );
      }
   }
   std::printf( "%ld files, %ld differences\n", nChecks, nDiffs );
   return bNegative ? ( nDiffs == 0 ) : (int) nDiffs;
}
