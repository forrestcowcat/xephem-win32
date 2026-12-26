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
// CowKit 0.16.6: moved from the Consed Qt port (29.2.5.64, textLine_qt.h), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// textLine_qt.h -- Qt port only (29).  Text files written on Windows (an ace
// file, phd files) have lines ending in "\r\n".  Consed's parsers expect
// "\n": they count every character before the final "\n" (the bases of a
// line), and an empty line is "\n".  On Windows the C library's text mode
// turns "\r\n" into "\n"; on Linux nothing does.  A parser that includes
// this header reads its lines with fgetsWithoutCarriageReturn_qt (through
// "#define fgets ..." after its includes; CowKit 0.16.6:
// "#define fgets cowkit::posix::fgetsWithoutCarriageReturn"): fgets, then a "\r" at the end of
// the line is taken out, so both platforms read such a file the same way.
#ifndef COWKIT_POSIX_STDIO_TEXTLINE_H
#define COWKIT_POSIX_STDIO_TEXTLINE_H

#include <stdio.h>
#include <string.h>

namespace cowkit::posix {

// (CowKit 0.16.6: was fgetsWithoutCarriageReturn_qt; it needs no Qt)
inline char* fgetsWithoutCarriageReturn( char* szLine, int nSize, FILE* pFile )
{
   char* szResult = fgets( szLine, nSize, pFile );
   if ( szResult ) {
      const size_t nLength = strlen( szLine );
      if ( nLength >= 2 && szLine[ nLength - 2 ] == '\r' && szLine[ nLength - 1 ] == '\n' ) {
         szLine[ nLength - 2 ] = '\n';
         szLine[ nLength - 1 ] = '\0';
      }
      else if ( nLength >= 1 && szLine[ nLength - 1 ] == '\r' )   // the last line, without "\n"
         szLine[ nLength - 1 ] = '\0';
   }
   return szResult;
}

}   // namespace cowkit::posix

#endif
