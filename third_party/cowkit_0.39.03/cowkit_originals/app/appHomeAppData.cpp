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
// appHomeAppData.cpp -- CowKit 0.16.6: see appHomeAppData.h.  Consed's consedHomeAppData_qt.cpp
// (29.2.5.59-64) with its names in AppHomeConfig: consed_home, CONSED_HOME, PHRED_PARAMETER_FILE,
// "consed:", and its test hook (CONSED_HOME_APPDATA_TEST, a compile switch reading two variables)
// as the two test folders.

// Windows' headers first (as win11_qt.cpp)
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <cowkit_originals/app/appHomeAppData.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <system_error>

namespace cowkit::originals {

namespace fs = std::filesystem;

namespace {

std::string envGet( const char* szName )
{
   const char* p = std::getenv( szName );
   return p ? std::string( p ) : std::string();
}

void envSet( const char* szName, const std::string& soValue )
{
#ifdef _WIN32
   _putenv_s( szName, soValue.c_str() );
#else
   setenv( szName, soValue.c_str(), 1 );
#endif
}

bool isDir( const fs::path& p )
{
   std::error_code ec;
   return !p.empty() && fs::is_directory( p, ec );
}

fs::path profileHome( const AppHomeConfig& c )
{
   std::string so = c.soProfileFolderForTest;
#ifdef _WIN32
   if ( so.empty() ) so = envGet( "LOCALAPPDATA" );
#endif
   if ( so.empty() ) return fs::path();
   return fs::path( so ) / c.soFolderName;
}

fs::path programFolderHome( const AppHomeConfig& c )
{
   if ( !c.soProgramFolderForTest.empty() ) return fs::path( c.soProgramFolderForTest ) / c.soFolderName;
#ifdef _WIN32
   wchar_t szExe[ MAX_PATH * 4 ];
   const DWORD n = GetModuleFileNameW( NULL, szExe, MAX_PATH * 4 );
   if ( n == 0 || n >= MAX_PATH * 4 ) return fs::path();
   return fs::path( szExe ).parent_path() / c.soFolderName;
#else
   return fs::path();
#endif
}

// the environment for this process and its children
void pointAt( const AppHomeConfig& c, const fs::path& home )
{
   envSet( c.soHomeVariable.c_str(), home.string() );
   const fs::path bin = home / "bin";
   if ( isDir( bin ) ) {
#ifdef _WIN32
      const char* szSep = ";";
#else
      const char* szSep = ":";
#endif
      envSet( "PATH", bin.string() + szSep + envGet( "PATH" ) );
   }
   for ( const auto& fileVariable : c.aFileVariables ) {
      // (0.37.5: with the system's own separators: AppHomeConfig gives "lib/par.dat", and on Windows
      // the variable came out as "...\test_home\lib/par.dat")
      const fs::path file = ( home / fs::path( fileVariable.second ) ).make_preferred();
      std::error_code ec;
      if ( fs::is_regular_file( file, ec ) && envGet( fileVariable.first.c_str() ).empty() )
         envSet( fileVariable.first.c_str(), file.string() );
   }
}

}   // namespace

void appHomeAppDataStartup( const AppHomeConfig& c )
{
#ifndef _WIN32
   if ( c.soProfileFolderForTest.empty() || c.soProgramFolderForTest.empty() ) return;
#endif
   // 1. the user's own setting wins
   const std::string soSet = envGet( c.soHomeVariable.c_str() );
   if ( !soSet.empty() && isDir( fs::path( soSet ) ) ) return;

   const fs::path profile = profileHome( c );
   if ( profile.empty() ) return;   // no LOCALAPPDATA: nothing to do

   // 2. already in the profile: use it
   if ( isDir( profile ) ) {
      pointAt( c, profile );
      return;
   }

   // 3. first start for this account: copy the master copy, if there is one
   const fs::path master = programFolderHome( c );
   if ( !isDir( master ) ) return;   // a package without the folder: as before

   std::error_code ec;
   fs::create_directories( profile.parent_path(), ec );
   fs::copy( master, profile, fs::copy_options::recursive | fs::copy_options::skip_existing, ec );
   if ( ec ) {
      std::fprintf( stderr, "%s: could not copy %s to %s (%s); using %s\n", c.soLogPrefix.c_str(),
                    master.string().c_str(), profile.string().c_str(), ec.message().c_str(),
                    master.string().c_str() );
      pointAt( c, master );
      return;
   }
   std::fprintf( stderr, "%s: %s copied to %s\n", c.soLogPrefix.c_str(), c.soFolderName.c_str(),
                 profile.string().c_str() );
   pointAt( c, profile );
}

}   // namespace cowkit::originals
