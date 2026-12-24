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
// CowKit 0.16.6: moved from the Consed Qt port (29.2.5.64, killListOfProcessesAndDescendants_qt.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// killListOfProcessesAndDescendants_qt.cpp -- Qt port only (v447), Windows.
//
// The original killListOfProcessesAndDescendants.cpp reads the process tree
// from "ps -al" and kill()s with SIGKILL, children first.  Windows has no ps
// or kill(): the process tree comes from a Toolhelp snapshot and each
// process is ended with TerminateProcess(), children first, as in the
// original.  bamView::quitBamView() uses it for the consed's it started.
// CowKit 0.16.6: a std::vector<int> (Consed: RWTValOrderedVector<int>, its Rogue Wave
// container); on the other systems kill() and the process tree are the program's own.

#ifdef _WIN32

#include    <cowkit_posix/process/killListOfProcessesAndDescendants.h>
// [patched] Qt port (29.2.5.42): only if not set already (skeleton.pro
// passes -DNOMINMAX for MSVC: C4005 macro redefinition)
#ifndef     NOMINMAX
#define     NOMINMAX
#endif
#define     WIN32_LEAN_AND_MEAN
#include    <windows.h>
#include    <tlhelp32.h>
#include    <iostream>
#include    <vector>
using namespace std;

namespace cowkit::posix {


static void getProcessTree( std::vector<int>& aPids,
                            std::vector<int>& aPPids ) {

   HANDLE hSnapshot = CreateToolhelp32Snapshot( TH32CS_SNAPPROCESS, 0 );
   if ( hSnapshot == INVALID_HANDLE_VALUE ) {
      cerr << "could not get the list of processes" << endl;
      return;
   }

   PROCESSENTRY32 myProcessEntry;
   myProcessEntry.dwSize = sizeof( myProcessEntry );
   if ( Process32First( hSnapshot, &myProcessEntry ) ) {
      do {
         aPids.push_back( (int) myProcessEntry.th32ProcessID );
         aPPids.push_back( (int) myProcessEntry.th32ParentProcessID );
      } while( Process32Next( hSnapshot, &myProcessEntry ) );
   }
   CloseHandle( hSnapshot );
}


static void killListOfProcessesAndDescendants2( 
        const std::vector<int>& aPids, 
        const std::vector<int>& aPPids, 
        const int nPidToKill ) {

   for( int nIndex = 0; nIndex < (int) aPPids.size(); ++nIndex ) {
      // (a pid can be its own "parent" in the snapshot: pid 0)
      if ( aPPids[ nIndex ] == nPidToKill && aPids[ nIndex ] != nPidToKill ) {

         // so the pid to kill is the parent of a child, 
         // so kill the child first

         killListOfProcessesAndDescendants2( aPids, aPPids, aPids[ nIndex ] );
      }
   }

   // at this point, all children of nPidToKill should be killed
   // so kill nPidToKill

   HANDLE hProcess = OpenProcess( PROCESS_TERMINATE, FALSE, (DWORD) nPidToKill );
   if ( !hProcess || !TerminateProcess( hProcess, 1 ) ) {
      cerr << "error trying to kill process " << nPidToKill << endl;
   }
   if ( hProcess ) CloseHandle( hProcess );
}



void killListOfProcessesAndDescendants( const std::vector<int>& aPidsToKill ) {

   // first get the process tree

   std::vector<int> aPids;
   std::vector<int> aPPids;

   getProcessTree( aPids, aPPids );

   for( int n = 0; n < (int) aPidsToKill.size(); ++n ) {

      killListOfProcessesAndDescendants2( aPids, aPPids, aPidsToKill[ n ] );
   }
}

}   // namespace cowkit::posix

#endif
