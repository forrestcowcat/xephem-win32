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
// from Consed's Qt 6 GUI (gui/qt6/androidExitInfo_qt.h, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidExitInfo_qt.h -- Qt port only (29.3.0.09), requested by Forrest
// Cowcat: why did Consed start over?  On the phone, Consed sometimes (about
// half the times) came back to its first window (the ace file's folder)
// after switching to another app or the home screen and back: the program
// had ended and Android started it again.  Either Android ended it in the
// background (memory, Samsung's battery saving) or it crashed on the way
// back.  This finds out which:
//
//   - Android 11 (API 30) and later keep, for each app, why its last
//     processes ended (ActivityManager.getHistoricalProcessExitReasons:
//     low memory, crash, native crash, ANR, killed by the system, the user
//     swiping it away ...).  At start Consed reads the ones it has not seen
//     yet and writes them to
//         /storage/emulated/0/Consed/consed_android_exits_qt.txt
//     For a crash or ANR also Android's trace of it
//     (consed_android_exit_<time>.trace) and the log Consed's own process
//     left (consed_android_logcat_<time>.txt, "logcat -d" -- an app may
//     read its own log lines).
//   - Consed's own session log ($HOME/consed_session_qt.log): when it
//     started, each change of Android's app state (active, in the
//     background ...), screen size changes, and "clean exit" when it
//     ended normally.  The last session's log goes into the report.
//   - If the last end was not the user's (Quit Consed, swiping it away),
//     a message says what Android reported and where the files are.
#ifndef COWKIT_ORIGINALS_ANDROID_EXITINFO_QT_H
#define COWKIT_ORIGINALS_ANDROID_EXITINFO_QT_H


namespace cowkit::originals {

// once, at start, after "All files access" is allowed (androidStartup_qt.cpp)
void androidExitInfoStart_qt();

}   // namespace cowkit::originals

#endif
