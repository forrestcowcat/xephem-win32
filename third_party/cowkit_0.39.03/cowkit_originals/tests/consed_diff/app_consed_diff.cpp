/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// app_consed_diff.cpp -- CowKit 0.16.6: Consed's own consedHomeAppData_qt.cpp (built with its
// test hook CONSED_HOME_APPDATA_TEST) and UiFontPreference_qt.cpp (with its UiTheme_qt.cpp), copied
// from the Consed tree given to CMake as COWKIT_CONSED_DIR (global namespace), beside CowKit's
// appHomeAppData and UiFontPreference (namespace cowkit::originals), given the same inputs:
// everything they do must be the same.  (Consed's consedLog_qt.cpp is Windows-only code and is
// not built here; app_log_test.cpp tests CowKit's.)
//   app_consed_diff             : prints each kind of difference once; exit code = number
//   app_consed_diff --negative  : CowKit given slightly different inputs; every part must report
//                                 differences (exit 0 if each does)

#include "consedHomeAppData_qt.h"
#include "UiFontPreference_qt.h"
#include "UiTheme_qt.h"

#include <cowkit_originals/app/appHomeAppData.h>
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/theme/UiFontPreference_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>
#include <cowkit_motif/Xlib/fixedFonts_qt.h>

#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFontDatabase>
#include <QFontInfo>
#include <QMap>
#include <QRandomGenerator>
#include <QSettings>
#include <QTemporaryDir>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>

namespace ck = cowkit::originals;

int g_nConsedAfterStyle = 0;   // (colorDefaults.h / guicolortext.h stubs of consed_diff need nothing else)

namespace {

bool s_bNegative = false;
long s_nChecks = 0;
QMap<QByteArray, int> s_mapDiffs;

void check( const char* szPart, const QByteArray& abWhat, const QByteArray& abConsed, const QByteArray& abCowKit )
{
   ++s_nChecks;
   if ( abConsed == abCowKit ) return;
   const QByteArray abKey = QByteArray( szPart ) + ": " + abWhat;
   if ( !s_mapDiffs.contains( abKey ) && !s_bNegative )
      std::printf( "DIFF %s\n  Consed: %s\n  CowKit: %s\n", abKey.constData(), abConsed.constData(), abCowKit.constData() );
   s_mapDiffs[ abKey ]++;
}

QRandomGenerator s_rng( 20261201 );
int rnd( int n ) { return (int) s_rng.bounded( (quint32) n ); }

// ---------------------------------------------------------------- the home folder
void writeFile( const QString& so, const QByteArray& ab ) { QDir().mkpath( QFileInfo( so ).path() ); QFile f( so ); if ( f.open( QIODevice::WriteOnly ) ) f.write( ab ); }

QByteArray tree( const QString& soDir, const QString& soRoot )
{
   QByteArray ab;
   if ( !QFileInfo( soDir ).isDir() ) return "none";
   QStringList list;
   QDirIterator it( soDir, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDirIterator::Subdirectories );
   while ( it.hasNext() ) {
      const QString so = it.next();
      QFile f( so );
      QByteArray abContent;
      if ( QFileInfo( so ).isFile() && f.open( QIODevice::ReadOnly ) ) abContent = f.readAll();
      list << QString( so ).replace( soRoot, QStringLiteral( "ROOT" ) ) + "=" + QString::fromUtf8( abContent );
   }
   list.sort();
   return list.join( '|' ).toUtf8();
}

struct Scenario {
   int nHome = 0;          // 0 not set, 1 set and there, 2 set, not there
   bool bProfile = false;  // the profile copy already there
   bool bMaster = true, bBin = true, bPar = true, bProfilePar = false, bParSet = false;
   bool bNoAppData = false, bAppDataIsFile = false;
};

// one side in its own root: the environment and the folders after the call, and what it printed
QByteArray runHome( const Scenario& s, const QString& soRoot, bool bCowKit )
{
   const QString soAppData = soRoot + "/appdata", soExe = soRoot + "/exe";
   if ( s.bAppDataIsFile ) writeFile( soAppData, "a file" ); else QDir().mkpath( soAppData );
   if ( s.bMaster ) {
      writeFile( soExe + "/consed_home/readme.txt", "master" );
      if ( s.bBin ) writeFile( soExe + "/consed_home/bin/phred", "phred" );
      if ( s.bPar ) writeFile( soExe + "/consed_home/lib/phredpar.dat", "par" );
   }
   if ( s.bProfile && !s.bAppDataIsFile ) {
      writeFile( soAppData + "/consed_home/readme.txt", "profile" );
      if ( s.bProfilePar ) writeFile( soAppData + "/consed_home/lib/phredpar.dat", "profile par" );
   }
   qunsetenv( "CONSED_HOME" ); qunsetenv( "PHRED_PARAMETER_FILE" );
   qputenv( "PATH", "/usr/bin" );
   if ( s.nHome == 1 ) { QDir().mkpath( soRoot + "/mine" ); qputenv( "CONSED_HOME", ( soRoot + "/mine" ).toUtf8() ); }
   if ( s.nHome == 2 ) qputenv( "CONSED_HOME", ( soRoot + "/missing" ).toUtf8() );
   if ( s.bParSet ) qputenv( "PHRED_PARAMETER_FILE", "/my/par.dat" );
   // stderr into a file, to compare what each printed
   const QString soErr = soRoot + "/stderr.txt";
   std::fflush( stderr );
   const int fdSaved = dup( 2 );
   const int fd = open( QFile::encodeName( soErr ).constData(), O_WRONLY | O_CREAT | O_TRUNC, 0644 );
   dup2( fd, 2 ); close( fd );
   if ( !bCowKit ) {
      if ( s.bNoAppData ) qunsetenv( "CONSED_HOME_APPDATA_TEST" ); else qputenv( "CONSED_HOME_APPDATA_TEST", soAppData.toUtf8() );
      qputenv( "CONSED_HOME_APPDATA_EXEDIR", soExe.toUtf8() );
      consedHomeAppDataStartup_qt();
   }
   else {
      ck::AppHomeConfig c;
      c.soFolderName = "consed_home";
      c.soHomeVariable = "CONSED_HOME";
      c.aFileVariables = { { "PHRED_PARAMETER_FILE", s_bNegative ? "lib/phredpar.da" : "lib/phredpar.dat" } };
      c.soLogPrefix = "consed";
      c.soProfileFolderForTest = s.bNoAppData ? std::string() : soAppData.toStdString();
      c.soProgramFolderForTest = soExe.toStdString();
      // (no profile folder: CowKit's test mode does nothing on Linux, as Consed's does nothing
      // without LOCALAPPDATA)
      ck::appHomeAppDataStartup( c );
   }
   std::fflush( stderr );
   dup2( fdSaved, 2 ); close( fdSaved );
   QFile fErr( soErr ); fErr.open( QIODevice::ReadOnly );
   QByteArray ab = "CONSED_HOME=" + qgetenv( "CONSED_HOME" ) + " PATH=" + qgetenv( "PATH" ) +
                   " PHRED_PARAMETER_FILE=" + qgetenv( "PHRED_PARAMETER_FILE" ) +
                   " stderr=" + fErr.readAll() + " profile=" + tree( soAppData + "/consed_home", soRoot );
   fErr.close();
   QFile::remove( soErr );
   return ab.replace( soRoot.toUtf8(), "ROOT" );
}

void homes()
{
   const char* P = "app home";
   for ( int nCase = 0; nCase < 600; ++nCase ) {
      Scenario s;
      s.nHome = rnd( 3 ); s.bProfile = rnd( 3 ) == 0; s.bMaster = rnd( 5 ) != 0; s.bBin = rnd( 3 ) != 0;
      s.bPar = rnd( 3 ) != 0; s.bProfilePar = rnd( 2 ); s.bParSet = rnd( 4 ) == 0;
      s.bNoAppData = rnd( 12 ) == 0; s.bAppDataIsFile = rnd( 10 ) == 0;
      QTemporaryDir a, b;
      const QByteArray abA = runHome( s, a.path(), false ), abB = runHome( s, b.path(), true );
      check( P, "result", abA, abB );
   }
}

// ---------------------------------------------------------------- the UI font
QByteArray fontText( const QFont& f )
{
   return f.family().toUtf8() + " px " + QByteArray::number( f.pixelSize() ) + " pt " + QByteArray::number( f.pointSizeF() ) +
          " bold " + QByteArray::number( f.bold() ) + " fixed " + QByteArray::number( f.fixedPitch() ) +
          " kerning " + QByteArray::number( f.kerning() ) + " strategy " + QByteArray::number( int( f.styleStrategy() ) ) +
          " hint " + QByteArray::number( int( f.styleHint() ) ) + " info " + QFontInfo( f ).family().toUtf8();
}

void fonts()
{
   const char* P = "font preference";
   ck::UiFontPreference::setOriginalFont( []() {
      QFont font;   // as Consed with cowkit_motif's XLoadQueryFont
      if ( cowkit::motif::XLoadQueryFont( QStringLiteral( "Consed 7x13B" ), s_bNegative ? 14 : 13, font ) ) return font;
      return ck::UiFontPreference::fallbackOriginalFont();
   } );
   for ( int nRound = 0; nRound < 2; ++nRound ) {
      if ( nRound == 1 )   // Consed's own font file (Consed's setUpApplicationFont adds it from its resources)
         check( P, "font added", "1", QByteArray::number( QFontDatabase::addApplicationFont( QStringLiteral( COWKIT_CONSED_FONTS "/Consed7x13B.ttf" ) ) >= 0 ) );
      for ( int nOp = 0; nOp < 40; ++nOp ) {
         const int n = rnd( 5 );
         if ( n == 0 ) ::UiFontPreference::setModernFontEnabled( rnd( 2 ) );
         else if ( n == 1 ) ck::UiFontPreference::setModernFontEnabled( rnd( 2 ) );
         else if ( n == 2 ) QSettings( QStringLiteral( "Consed" ), QStringLiteral( "QtPort" ) ).remove( QStringLiteral( "useModernUiFont" ) );
         check( P, "the choice", QByteArray::number( ::UiFontPreference::bIsModernFontEnabled() ), QByteArray::number( ck::UiFontPreference::bIsModernFontEnabled() ) );
         check( P, "the font", fontText( ::UiFontPreference::fontForUi() ), fontText( ck::UiFontPreference::fontForUi() ) );
         ::UiFontPreference::setUpApplicationFont();
         const QByteArray abA = fontText( QApplication::font() );
         ck::UiFontPreference::setUpApplicationFont();
         check( P, "the application's font", abA, fontText( QApplication::font() ) );
      }
   }
}

}   // namespace

int main( int argc, char** argv )
{
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QTemporaryDir dirSettings;   // Consed's QSettings( "Consed", "QtPort" ): never the user's
   qputenv( "XDG_CONFIG_HOME", dirSettings.path().toLocal8Bit() );
   QSettings::setPath( QSettings::NativeFormat, QSettings::UserScope, dirSettings.path() );
   QSettings::setPath( QSettings::IniFormat, QSettings::UserScope, dirSettings.path() );
   QApplication app( argc, argv );
   s_bNegative = argc > 1 && qstrcmp( argv[ 1 ], "--negative" ) == 0;
   ck::UiSettings::Config config;   // Consed's names: the same setting
   config.soOrganization = QStringLiteral( "Consed" );
   config.soApplication = QStringLiteral( "QtPort" );
   config.abEnvPrefix = "CONSED_";
   config.abLogPrefix = "consed";
   ck::UiSettings::setConfig( config );
   homes();
   fonts();
   int nDiffs = 0;
   for ( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it ) nDiffs += it.value();
   std::printf( "%ld checks, %d differences\n", s_nChecks, nDiffs );
   if ( !s_bNegative ) return nDiffs;
   int nMissing = 0;
   for ( const char* szPart : { "app home", "font preference" } ) {
      int n = 0;
      for ( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it )
         if ( it.key().startsWith( szPart ) ) n += it.value();
      std::printf( "negative: %-16s %d differences\n", szPart, n );
      if ( n == 0 ) ++nMissing;
   }
   return nMissing;
}
