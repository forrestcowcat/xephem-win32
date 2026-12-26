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
// appHomeAppData.h -- CowKit 0.16.6 (requested by Forrest Cowcat), from the Consed Qt port
// (consedHomeAppData_qt, 29.2.5.59), written anew without Consed's names: on Windows a program's
// home folder (Consed: consed_home, its helper programs and data) lives in the user's profile,
// %LOCALAPPDATA%\<folder>, not in the program folder (under Program Files the user cannot change
// it without administrator rights; Local, not Roaming: helper programs should not travel with a
// roaming profile).
//
// The installer puts a copy there for the user who installs.  For every other account (and after
// a plain unzip) the program does it at its first start: when <home variable> is not set, or names
// a folder that does not exist, and the program folder has <folder> (the master copy the package
// ships), the master copy is copied to %LOCALAPPDATA%\<folder> unless it is already there.  Then,
// for this process and the programs it starts:
//    <home variable>   = %LOCALAPPDATA%\<folder>
//    PATH              = %LOCALAPPDATA%\<folder>\bin;<PATH>          (if bin\ is there)
//    each <variable>   = %LOCALAPPDATA%\<folder>\<file>              (if the file is there and the
//                                                                     variable is not set)
// A <home variable> that is set and names a folder that exists is left alone: the user's choice
// wins.  Nothing happens on the other systems, unless the test folders are given.
// Uses only the C++ standard library (and windows.h on Windows): no Qt.
#ifndef COWKIT_ORIGINALS_APP_APPHOMEAPPDATA_H
#define COWKIT_ORIGINALS_APP_APPHOMEAPPDATA_H

#include <string>
#include <utility>
#include <vector>

namespace cowkit::originals {

struct AppHomeConfig {
   std::string soFolderName;   // e.g. "consed_home"
   std::string soHomeVariable; // e.g. "CONSED_HOME"
   // e.g. { "PHRED_PARAMETER_FILE", "lib/phredpar.dat" }: set when the file is there and the
   // variable is not set
   std::vector<std::pair<std::string, std::string>> aFileVariables;
   std::string soLogPrefix;    // e.g. "consed": "consed: consed_home copied to ..." on stderr
   // the tests: these folders instead of %LOCALAPPDATA% and the program's folder (then it works on
   // every system); empty: the real ones, on Windows only
   std::string soProfileFolderForTest;
   std::string soProgramFolderForTest;
};

// once, early in main(), before anything reads <home variable> or starts a helper program
void appHomeAppDataStartup( const AppHomeConfig& config );

}   // namespace cowkit::originals

#endif
