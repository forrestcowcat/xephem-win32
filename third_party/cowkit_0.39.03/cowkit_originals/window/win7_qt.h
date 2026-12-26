/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later); win7_qt is the one part
 * that needs Qt 5 instead (QtWinExtras, which Qt 6 does not have).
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
// CowKit 0.16.15: moved from the Consed Qt port (29.1.0.10, part 4), where it was the port's own
// code (win7_qt.h / .cpp, 29.1.0.0 - 29.1.0.09).  Changes from Consed's:
// - the namespace cowkit::originals;
// - the recent-files list is kept in UiSettings' settings (Consed: QSettings( "Consed", "QtPort" ),
//   the same place with Consed's UiSettings configuration), under the same key;
// - what the jump list shows and starts is the program's: win7SetJumpList_qt( title, argument )
//   (Consed: "Recent Assemblies", "-ace <file>"); without it "Recent Files" and the file alone.
// The function names are Consed's (win7AddRecentAceFile_qt adds any file).
//
// win7_qt.h -- the Windows 7 touches, with Qt 5's QtWinExtras, each decided at run time from the
// Windows the program runs on (one exe for XP to 11):
// - Aero glass: the main window's glass frame is extended over the whole window ("sheet of
//   glass"); the lists, text fields and buttons stay as they are.  Only on Vista / 7 / Server
//   2008 (R2) (XP has none; Windows 8 and later have no glass), and only while the desktop
//   composition (an Aero theme) is on; when the user turns it off or on, the window follows.
// - Taskbar progress (Windows 7 and later): while the program is busy (win7TaskbarBusy_qt) the
//   taskbar button shows the green busy progress.
// - Jump list (Windows 7 and later): right-clicking the taskbar button lists the files opened
//   recently; picking one starts the program again with that file, in that file's folder.
// Qt 5 on Windows only (COWKIT_ORIGINALS_WIN7, CMake); Qt 6 has no QtWinExtras.

#ifndef COWKIT_ORIGINALS_WIN7_QT_H
#define COWKIT_ORIGINALS_WIN7_QT_H

#include <QtGlobal>

QT_FORWARD_DECLARE_CLASS(QString)
QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit::originals {

// before the main window is shown (Consed: GuiApp::makeVisible())
void win7PrepareMainWindow_qt( QWidget* widTopLevel );

// true when the program starts being busy, false when it stops (nested calls are counted)
// (Consed: busyCursor() / unbusyCursor(), and Miniassembly's wait for phredPhrap)
void win7TaskbarBusy_qt( const bool bBusy );

// a file the program opened, for the jump list (newest first, at most 10; Consed: an ace file,
// from ConsEd::openAssemblyFile())
void win7AddRecentAceFile_qt( const char* szAceFile );

// what the jump list shows: the title of its list, and the argument put before the file when
// one is picked (empty: the file alone).  Call it before win7PrepareMainWindow_qt.
// Consed: win7SetJumpList_qt( "Recent Assemblies", "-ace" ).
void win7SetJumpList_qt( const QString& soTitle, const QString& soArgument );

}   // namespace cowkit::originals

#endif
