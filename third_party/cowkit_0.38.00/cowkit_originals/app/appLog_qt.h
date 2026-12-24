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
// appLog_qt.h -- CowKit 0.16.6 (requested by Forrest Cowcat), from the Consed Qt port
// (consedLog_qt, v500, from 26 v483's setUpCrashLog): on Windows a GUI program has no console, so
// Qt's own messages (warnings and errors) go nowhere.  This writes each one, with the time, to
// stderr and to a log file next to the program (<log prefix>.log, UiSettings::logPrefix(); Consed:
// consed.log), so a crash leaves its last messages in a file.  The first line says which program
// and version (UiSettings: product name and version) and when it started.
#ifndef COWKIT_ORIGINALS_APP_APPLOG_QT_H
#define COWKIT_ORIGINALS_APP_APPLOG_QT_H

#include <QString>

namespace cowkit::originals {

// once, right after the QApplication is made (again: nothing).  soLogPath empty: on Windows
// <the program's folder>/<log prefix>.log, on the other systems nothing (their programs have a
// terminal, as Consed); a path given: that file, on every system.
void setUpAppLog_qt( const QString& soLogPath = QString() );

}   // namespace cowkit::originals

#endif
