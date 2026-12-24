/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif: things Motif, Xt and Xlib give a program and Qt does not, written from scratch
 * (first for Forrest Cowcat's Qt port of Consed, where they were the port's own code; no Consed,
 * Motif or X code is used). Names are Motif's / X's own (XmDrawingArea, XSetFunction ...),
 * in namespace cowkit::motif, so that ported code keeps its call sites. Needs Qt (Widgets).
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
// fixedFonts_qt.cpp -- CowKit 0.16.4 (0.16.5: also a program's own fonts): see fixedFonts_qt.h.

#include <cowkit_motif/Xlib/fixedFonts_qt.h>

#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QString>
#include <QStringList>

// the built-in fonts are in this static library's resources: they must be registered once
static void initFixedFontsResource_qt() { Q_INIT_RESOURCE( cowkit_motif_fonts ); }

namespace cowkit::motif {

namespace {

struct FixedFontQt { const char* szName; const char* szFamily; const char* szFile; int nPixels; };
const FixedFontQt aFixedFonts_qt[] = {
   { "9x15", "CowKit 9x15", ":/cowkit/motif/fonts/CowKit9x15.ttf", 15 },
   { "7x13B", "CowKit 7x13B", ":/cowkit/motif/fonts/CowKit7x13B.ttf", 13 },   // (the family has only its bold face)
};

}   // namespace

bool XLoadQueryFont( const char* szName, QFont& font )
{
   if ( !szName ) return false;
   for ( const FixedFontQt& f : aFixedFonts_qt ) {
      if ( qstricmp( szName, f.szName ) != 0 ) continue;
      static int anId[ 2 ] = { -2, -2 };   // -2: not added yet
      int& nId = anId[ &f - aFixedFonts_qt ];
      if ( nId == -2 ) {
         initFixedFontsResource_qt();
         nId = QFontDatabase::addApplicationFont( QString::fromLatin1( f.szFile ) );
      }
      if ( nId < 0 ) return false;
      return XLoadQueryFont( QString::fromLatin1( f.szFamily ), f.nPixels, font );
   }
   return false;
}

bool XLoadQueryFont( const QString& soFamily, int nPixelSize, QFont& font )
{
   QFont fontX( soFamily );
   fontX.setPixelSize( nPixelSize );
   fontX.setStyleHint( QFont::TypeWriter );
   fontX.setFixedPitch( true );
   fontX.setKerning( false );
   fontX.setStyleStrategy( QFont::StyleStrategy( QFont::NoAntialias | QFont::NoFontMerging ) );
   // (0.37.0) no hinting: the outlines are already on the pixel grid, and the system's hinting
   // (FreeType's, as fontconfig sets it) moved the accents and the tall letters off X's bitmaps
   fontX.setHintingPreference( QFont::PreferNoHinting );
   // the family Qt really gives (another one if the font was not added)
   if ( QFontInfo( fontX ).family().compare( soFamily, Qt::CaseInsensitive ) != 0 ) return false;
   font = fontX;
   return true;
}

}   // namespace cowkit::motif
