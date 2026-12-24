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
// CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23 14:13: the Android line's own parts join CowKit):
// from Consed's Qt 6 GUI (gui/qt6/androidConsole_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidConsole_qt.h -- Qt port only (29.3.0.14), requested by Forrest
// Cowcat: "安卓版 也要把控制台带上 但是默认状态是最小化状态" -- the Android
// build with a console too, minimized at start.
//
// On the desktops Consed's console is the terminal (Linux) or the console
// window (Windows: CONFIG += console): everything Consed writes to stdout
// and stderr (cout, cerr, printf: its messages, its errors, Autofinish's
// progress) and what the programs it runs print (phred, phrap,
// cross_match ...).  An Android app has none: its stdout and stderr go to
// /dev/null.  So here:
//   - androidConsoleCapture_qt(), first thing in main() (through
//     androidEarlyStartup_qt): stdout and stderr (file descriptors 1 and 2)
//     become a pipe; the programs Consed runs inherit them, so their output
//     comes too.  A thread of its own reads the pipe all the time (Consed's
//     main thread may be busy for long: the pipe never fills, nobody
//     writing to it ever waits).  Every line also goes to Android's log
//     (logcat, tag "consed"), so the logcat files of the crash recorder
//     (androidExitInfo_qt.h) have it.  Qt's own messages (warnings ...) are
//     written to stderr, so they come too.
//   - androidConsoleFile_qt(), once Consed may write to
//     /storage/emulated/0/Consed ("All files access"): the console from the
//     start on is written to consed_console_qt.txt there as it comes; the
//     one of the run before is kept as consed_console_qt_previous.txt
//     (what Consed printed before a crash).
//   - androidConsoleWindow_qt(), once the desktop exists
//     (androidDesktop_qt.h): the "Console" window, on the desktop like
//     Consed's windows but minimized at start (Windows menu, or its title
//     bar, to open it); read only, a fixed-width font, the newest line
//     shown when the view is at the end; at most 20000 lines kept in the
//     window (the file keeps all).  Its close button minimizes it again.

#ifndef COWKIT_ORIGINALS_ANDROID_CONSOLE_QT_H
#define COWKIT_ORIGINALS_ANDROID_CONSOLE_QT_H


namespace cowkit::originals {

void androidConsoleCapture_qt();   // before anything is printed
void androidConsoleFile_qt();      // when /storage/emulated/0/Consed may be written
void androidConsoleWindow_qt();    // when the desktop exists

}   // namespace cowkit::originals

#endif
