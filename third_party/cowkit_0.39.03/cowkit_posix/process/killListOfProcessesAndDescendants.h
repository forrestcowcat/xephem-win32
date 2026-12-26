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
// killListOfProcessesAndDescendants.h -- CowKit 0.16.6 (requested by Forrest Cowcat): Windows
// has no kill() and no ps: ends each process in the list and all its descendants, children first
// (a Toolhelp snapshot of the process tree, TerminateProcess), as Consed's original does on Unix
// with "ps -al" and kill( SIGKILL ).  First written for the Consed Qt port (v447,
// killListOfProcessesAndDescendants_qt.cpp).  Windows only: on the other systems there is nothing
// to build (the function is not there).
#ifndef COWKIT_POSIX_PROCESS_KILLLISTOFPROCESSESANDDESCENDANTS_H
#define COWKIT_POSIX_PROCESS_KILLLISTOFPROCESSESANDDESCENDANTS_H

#ifdef _WIN32

#include <vector>

namespace cowkit::posix {

// a process that cannot be opened or ended: a line on stderr, and on with the next
void killListOfProcessesAndDescendants( const std::vector<int>& aPidsToKill );

}   // namespace cowkit::posix

#endif

#endif
