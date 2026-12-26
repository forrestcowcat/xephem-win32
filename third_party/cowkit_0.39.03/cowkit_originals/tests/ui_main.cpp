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
// ui_main.cpp -- CowKit 0.3.0: runs every cowkit_originals test class (a QApplication;
// offscreen unless QT_QPA_PLATFORM says otherwise).  Settings go to a
// temporary folder (XDG_CONFIG_HOME / QSettings' IniFormat paths), never
// the user's.  The exit code is the number of classes with failures.

#include <QApplication>
#include <QSettings>
#include <QTemporaryDir>

int runUiSettingsTest( int argc, char** argv );
int runUiThemeTest( int argc, char** argv );
int runCowcatBlueTest( int argc, char** argv );
// (0.16.15: these three parts are Qt 6 only -- not built, not tested with Qt 5)
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
int runCornerSwitchTest( int argc, char** argv );
int runPerfOverlayTest( int argc, char** argv );
int runNativeWindowVisibilityTest( int argc, char** argv );   // 0.11.0
#endif
int runUiFontPreferenceTest( int argc, char** argv );   // 0.16.6
int runAppHomeTest( int argc, char** argv );   // 0.16.6
int runWslRunnerTest( int argc, char** argv );   // 0.16.8
int runNestopiaPartsTest( int argc, char** argv );   // 0.37.35.55.03
int runAppLogTest( int argc, char** argv );   // 0.16.6 (last: it keeps its message handler)
#ifdef COWKIT_ORIGINALS_WIDGET_TREE_INPUT
int runWidgetTreeInputTest( int argc, char** argv );
int runWidgetPaintingTest( int argc, char** argv );   // 0.37.4
#endif
#ifdef COWKIT_ORIGINALS_SLOTS
int runSlotsTest( int argc, char** argv );   // 0.16.4
#endif
#ifdef COWKIT_ORIGINALS_WIN7
int runWin7Test( int argc, char** argv );   // 0.16.15 (Windows, Qt 5)
#endif

int main( int argc, char** argv )
{
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QTemporaryDir dirSettings;
   qputenv( "XDG_CONFIG_HOME", dirSettings.path().toLocal8Bit() );
   QSettings::setDefaultFormat( QSettings::IniFormat );
   QSettings::setPath( QSettings::IniFormat, QSettings::UserScope, dirSettings.path() );
   QSettings::setPath( QSettings::NativeFormat, QSettings::UserScope, dirSettings.path() );
   QApplication app( argc, argv );
   app.setOrganizationName( QStringLiteral( "CowKitTest" ) );
   app.setApplicationName( QStringLiteral( "cowkit_originals_tests" ) );
   int nFailed = 0;
   nFailed += runUiSettingsTest( argc, argv ) != 0;
   nFailed += runUiThemeTest( argc, argv ) != 0;
   nFailed += runCowcatBlueTest( argc, argv ) != 0;
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   nFailed += runCornerSwitchTest( argc, argv ) != 0;
   nFailed += runPerfOverlayTest( argc, argv ) != 0;
   nFailed += runNativeWindowVisibilityTest( argc, argv ) != 0;
#endif
#ifdef COWKIT_ORIGINALS_WIDGET_TREE_INPUT
   nFailed += runWidgetTreeInputTest( argc, argv ) != 0;
   nFailed += runWidgetPaintingTest( argc, argv ) != 0;
#endif
#ifdef COWKIT_ORIGINALS_SLOTS
   nFailed += runSlotsTest( argc, argv ) != 0;
#endif
#ifdef COWKIT_ORIGINALS_WIN7
   nFailed += runWin7Test( argc, argv ) != 0;
#endif
   nFailed += runUiFontPreferenceTest( argc, argv ) != 0;
   nFailed += runAppHomeTest( argc, argv ) != 0;
   nFailed += runWslRunnerTest( argc, argv ) != 0;
   // 0.37.35.55.04: after the others (it sets the anti-aliasing, which RhiUiQt keeps from then on)
   nFailed += runNestopiaPartsTest( argc, argv ) != 0;
   nFailed += runAppLogTest( argc, argv ) != 0;
   return nFailed;
}
