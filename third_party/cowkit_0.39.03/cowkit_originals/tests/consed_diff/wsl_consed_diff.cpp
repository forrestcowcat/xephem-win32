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
// wsl_consed_diff.cpp -- CowKit 0.16.8: Consed's own WslRunner (copied from the Consed tree given
// to CMake as COWKIT_CONSED_DIR) beside cowkit_originals' WslRunner, given the same inputs, with a
// stand-in wsl.exe on the PATH ("wsl.exe bash -c CMD" runs CMD in bash, as the real one does
// inside the distribution).  Compared: every return value and every string that comes back.
//   paths       2000 random Windows paths (drive letters, \\wsl.localhost\, \\wsl$\, other shares,
//               slashes of both kinds, spaces, non-ASCII) through soWindowsPathToWsl
//   commands    400 random commands (printf of random arguments with quotes, $, `, \, newlines;
//               random exit codes; output on stderr) through bRunCommand
//   tools       bCheckToolExists for tools in ~/tools, full paths, names that are nowhere
//   checks      bIsWslAvailable, bIsX11Available, a time limit, no wsl.exe on the PATH
//   launch      bLaunchGuiApp: what the launched command saw (DISPLAY, its arguments)
//   wsl_consed_diff             : exit code = number of differences
//   wsl_consed_diff --negative  : CowKit's answers get one character more; differences must show

#include "WslRunner.h"
#include <cowkit_originals/process/WslRunner_qt.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QTemporaryDir>
#include <QThread>
#include <cstdio>
#include <map>

namespace {

bool s_bNegative = false;
long s_nChecks = 0;
std::map<QByteArray, long> s_mapDiffs;

void check( const char* szPart, const QString& soWhat, const QString& soConsed, QString soCowKit )
{
   if ( s_bNegative ) soCowKit += QLatin1Char( 'x' );
   ++s_nChecks;
   if ( soConsed != soCowKit ) {
      if ( ++s_mapDiffs[ szPart ] <= 3 && !s_bNegative )
         std::printf( "DIFF %s %s:\n  Consed: %s\n  CowKit: %s\n", szPart, qPrintable( soWhat ),
                      qPrintable( soConsed ), qPrintable( soCowKit ) );
   }
}
QString b( bool bValue ) { return bValue ? QStringLiteral( "true" ) : QStringLiteral( "false" ); }

void writeScript( const QString& so, const QByteArray& ab )
{
   QDir().mkpath( QFileInfo( so ).path() );
   QFile f( so );
   if ( f.open( QIODevice::WriteOnly ) ) f.write( ab );
   f.setPermissions( QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner );
}
QString readFile( const QString& so )
{
   for ( int n = 0; n < 100 && QFile( so ).size() == 0; ++n ) QThread::msleep( 20 );
   QThread::msleep( 50 );
   QFile f( so );
   return f.open( QIODevice::ReadOnly ) ? QString::fromUtf8( f.readAll() ) : QStringLiteral( "(none)" );
}

QString randomPathPart( QRandomGenerator& rng )
{
   static const QStringList aParts = { "Users", "x", "edit_dir", "a b", QString::fromUtf8( "猫" ), "y.ace",
                                       "..", ".", "", "phd_dir", QString::fromUtf8( "é" ), "C:", "%1" };
   return aParts[ rng.bounded( (int) aParts.size() ) ];
}

}   // namespace

int main( int argc, char** argv )
{
   QCoreApplication app( argc, argv );
   s_bNegative = argc > 1 && qstrcmp( argv[ 1 ], "--negative" ) == 0;
   QRandomGenerator rng( 20261201 );
   QTemporaryDir dir;
   const QByteArray abPath = qgetenv( "PATH" );
   // (0.37.5: CowKit starts bash with --exec, Consed without; this stand-in runs both the same way: what is
   // compared is the command line and what comes back)
   writeScript( dir.filePath( QStringLiteral( "bin/wsl.exe" ) ),
                "#!/bin/sh\n[ \"$1\" = --exec ] && shift\nexec \"$@\"\n" );
   writeScript( dir.filePath( QStringLiteral( "home/tools/cowkit_diff_tool" ) ), "#!/bin/sh\necho tool \"$@\"\n" );
   const QByteArray abFakePath = dir.filePath( QStringLiteral( "bin" ) ).toLocal8Bit() + ":" + abPath;
   qputenv( "PATH", abFakePath );
   qputenv( "HOME", dir.filePath( QStringLiteral( "home" ) ).toLocal8Bit() );
   qunsetenv( "DISPLAY" );
   using CowKit = cowkit::originals::WslRunner;

   // ---- paths
   static const QStringList aStarts = { "C:", "c:", "Z:", "\\\\wsl.localhost\\Ubuntu", "\\\\WSL.LOCALHOST\\Debian-12",
                                        "\\\\wsl$\\Ubuntu", "//wsl$/Ubuntu", "\\\\server\\share", "", "relative", "C", ":",
                                        QString::fromUtf8( "猫:" ) };
   for ( int n = 0; n < 2000; ++n ) {
      QString so = aStarts[ rng.bounded( (int) aStarts.size() ) ];
      const int nParts = rng.bounded( 5 );
      for ( int k = 0; k < nParts; ++k ) so += ( rng.bounded( 2 ) ? "\\" : "/" ) + randomPathPart( rng );
      check( "paths", so, ::WslRunner::soWindowsPathToWsl( so ), CowKit::soWindowsPathToWsl( so ) );
   }

   // ---- commands
   static const QStringList aWords = { "plain", "two words", "it's", "$HOME", "`echo hi`", "\"q\"", "back\\slash",
                                       "semi;colon", "*", "", QString::fromUtf8( "猫" ), "line\nbreak", "%1", "'" };
   for ( int n = 0; n < 400; ++n ) {
      QStringList aArgs;
      const int nArgs = rng.bounded( 6 );
      for ( int k = 0; k < nArgs; ++k ) aArgs << aWords[ rng.bounded( (int) aWords.size() ) ];
      const int nExit = rng.bounded( 4 ) == 0 ? rng.bounded( 1, 5 ) : 0;
      const QString soCommand = QStringLiteral( "f() { printf '[%s]\\n' \"$@\"; echo err:$# 1>&2; exit %1; }; f" ).arg( nExit );
      QString soOut[ 2 ], soErr[ 2 ];
      const bool b0 = ::WslRunner::bRunCommand( soCommand, aArgs, soOut[ 0 ], soErr[ 0 ] );
      const bool b1 = CowKit::bRunCommand( soCommand, aArgs, soOut[ 1 ], soErr[ 1 ] );
      const QString soWhat = aArgs.join( QLatin1Char( '|' ) );
      check( "commands", soWhat + " result", b( b0 ), b( b1 ) );
      check( "commands", soWhat + " stdout", soOut[ 0 ], soOut[ 1 ] );
      check( "commands", soWhat + " stderr", soErr[ 0 ], soErr[ 1 ] );
   }

   // ---- tools
   const QStringList aTools = { "cowkit_diff_tool", "sh", "cowkit_nowhere", dir.filePath( QStringLiteral( "home/tools/cowkit_diff_tool" ) ),
                                dir.filePath( QStringLiteral( "nothing" ) ), "", "two words" };
   for ( const QString& so : aTools )
      check( "tools", so, b( ::WslRunner::bCheckToolExists( so ) ), b( CowKit::bCheckToolExists( so ) ) );
   {
      QString soOut[ 2 ], soErr[ 2 ];
      const bool b0 = ::WslRunner::bRunCommand( "cowkit_diff_tool", { "a b", "c" }, soOut[ 0 ], soErr[ 0 ] );
      const bool b1 = CowKit::bRunCommand( "cowkit_diff_tool", { "a b", "c" }, soOut[ 1 ], soErr[ 1 ] );
      check( "tools", "run from ~/tools", b( b0 ) + soOut[ 0 ], b( b1 ) + soOut[ 1 ] );
   }

   // ---- checks
   check( "checks", "bIsWslAvailable", b( ::WslRunner::bIsWslAvailable() ), b( CowKit::bIsWslAvailable() ) );
   check( "checks", "bIsX11Available", b( ::WslRunner::bIsX11Available() ), b( CowKit::bIsX11Available() ) );
   writeScript( dir.filePath( QStringLiteral( "home/tools/xset" ) ), "#!/bin/sh\n[ \"$1\" = q ]\n" );
   check( "checks", "bIsX11Available with xset", b( ::WslRunner::bIsX11Available() ), b( CowKit::bIsX11Available() ) );
   {
      QString soOut[ 2 ], soErr[ 2 ];
      const bool b0 = ::WslRunner::bRunCommand( "sleep", { "20" }, soOut[ 0 ], soErr[ 0 ], 300 );
      const bool b1 = CowKit::bRunCommand( "sleep", { "20" }, soOut[ 1 ], soErr[ 1 ], 300 );
      check( "checks", "time limit", b( b0 ) + soErr[ 0 ], b( b1 ) + soErr[ 1 ] );
   }
   qputenv( "DISPLAY", ":5" );
   {
      QString soOut[ 2 ], soErr[ 2 ];
      ::WslRunner::bRunCommand( "printenv DISPLAY", {}, soOut[ 0 ], soErr[ 0 ] );
      CowKit::bRunCommand( "printenv DISPLAY", {}, soOut[ 1 ], soErr[ 1 ] );
      check( "checks", "DISPLAY set", soOut[ 0 ], soOut[ 1 ] );
   }
   qunsetenv( "DISPLAY" );
   {
      QString soOut[ 2 ], soErr[ 2 ];
      ::WslRunner::bRunCommand( "printenv DISPLAY", {}, soOut[ 0 ], soErr[ 0 ] );
      CowKit::bRunCommand( "printenv DISPLAY", {}, soOut[ 1 ], soErr[ 1 ] );
      check( "checks", "DISPLAY not set", soOut[ 0 ], soOut[ 1 ] );
   }
   qputenv( "PATH", dir.filePath( QStringLiteral( "nothing" ) ).toLocal8Bit() );
   {
      QString soOut[ 2 ], soErr[ 2 ], soL[ 2 ];
      const bool b0 = ::WslRunner::bRunCommand( "true", {}, soOut[ 0 ], soErr[ 0 ] );
      const bool b1 = CowKit::bRunCommand( "true", {}, soOut[ 1 ], soErr[ 1 ] );
      check( "checks", "no wsl.exe: run", b( b0 ) + soErr[ 0 ], b( b1 ) + soErr[ 1 ] );
      check( "checks", "no wsl.exe: available", b( ::WslRunner::bIsWslAvailable() ), b( CowKit::bIsWslAvailable() ) );
      const bool l0 = ::WslRunner::bLaunchGuiApp( "true", {}, ":0", soL[ 0 ] );
      const bool l1 = CowKit::bLaunchGuiApp( "true", {}, ":0", soL[ 1 ] );
      check( "checks", "no wsl.exe: launch", b( l0 ) + soL[ 0 ], b( l1 ) + soL[ 1 ] );
   }
   qputenv( "PATH", abFakePath );

   // ---- launch
   static const QStringList aDisplays = { ":0", "192.168.1.5:0.0", "localhost:10.0", "", "host:0 x" };
   for ( int n = 0; n < 20; ++n ) {
      const QString soDisplay = aDisplays[ n % aDisplays.size() ];
      QStringList aArgs;
      const int nArgs = rng.bounded( 4 );
      for ( int k = 0; k < nArgs; ++k ) aArgs << aWords[ rng.bounded( (int) aWords.size() ) ];
      QString soSeen[ 2 ], soErr[ 2 ];
      bool bOk[ 2 ];
      for ( int nSide = 0; nSide < 2; ++nSide ) {
         const QString soFile = dir.filePath( QStringLiteral( "launch_%1_%2.txt" ).arg( n ).arg( nSide ) );
         const QString soCommand = QStringLiteral( "f() { { echo \"D=$DISPLAY\"; printf '[%s]\\n' \"$@\"; } > '%1'; }; f" ).arg( soFile );
         bOk[ nSide ] = nSide == 0 ? ::WslRunner::bLaunchGuiApp( soCommand, aArgs, soDisplay, soErr[ 0 ] )
                                   : CowKit::bLaunchGuiApp( soCommand, aArgs, soDisplay, soErr[ 1 ] );
         soSeen[ nSide ] = readFile( soFile );
      }
      check( "launch", soDisplay + " " + aArgs.join( '|' ), b( bOk[ 0 ] ) + soErr[ 0 ] + soSeen[ 0 ],
             b( bOk[ 1 ] ) + soErr[ 1 ] + soSeen[ 1 ] );
   }

   long nDiffs = 0;
   for ( const char* sz : { "paths", "commands", "tools", "checks", "launch" } ) {
      const long n = s_mapDiffs[ sz ];
      nDiffs += n;
      if ( s_bNegative ) std::printf( "negative: %-9s %ld differences\n", sz, n );
   }
   std::printf( "%ld checks, %ld differences\n", s_nChecks, s_bNegative ? 0 : nDiffs );
   if ( s_bNegative ) {
      for ( const char* sz : { "paths", "commands", "tools", "checks", "launch" } )
         if ( s_mapDiffs[ sz ] == 0 ) return 1;
      return 0;
   }
   return (int) nDiffs;
}
