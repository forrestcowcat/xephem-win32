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
// from Consed's Qt 6 GUI (gui/qt6/androidStartup_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidStartup_qt.cpp -- Qt port only (29.2.5.53), requested by Forrest
// Cowcat: the Android build (APK).  See androidStartup_qt.h.
//
// "All files access" (MANAGE_EXTERNAL_STORAGE, Android 11 / API 30 and
// later) lets the app open /storage/emulated/0/... with fopen() and
// ifstream, as Consed does everywhere; the permission is in the manifest
// (android_qt/make_android_manifest_qt.py), and the user turns it on in
// Settings, which this file opens.

#include "androidStartup_qt.h"
#include "androidDesktop_qt.h"   // [patched] Qt port (29.2.5.54)
#include "androidInput_qt.h"     // [patched] Qt port (29.3.0.05)
#include "androidUiScale_qt.h"   // [patched] Qt port (29.3.0.05)
#include "androidZoom_qt.h"      // [patched] Qt port (29.3.0.08)
#include "androidWallpaper_qt.h"       // [patched] Qt port (29.3.0.20)
#include "androidMiddleButton_qt.h"    // [patched] Qt port (29.3.0.20)
#include "androidExitInfo_qt.h"  // [patched] Qt port (29.3.0.09)
#include "androidTools_qt.h"     // [patched] Qt port (29.3.0.10)
#include "androidConsole_qt.h"   // [patched] Qt port (29.3.0.14)
#include <QMainWindow>
#include <QMenuBar>

#include <QCoreApplication>
#include <QtCore/qcoreapplication_platform.h>   // QNativeInterface::QAndroidApplication
#include <QJniObject>
#include <QJniEnvironment>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QDir>
#include <QUrl>
#include <QStringList>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

static const char* szStorageRoot_qt = "/storage/emulated/0";


void androidEarlyStartup_qt()
{
   // [patched] Qt port (29.3.0.14), requested by Forrest Cowcat: the console: stdout and
   // stderr (and the programs Consed runs) into a pipe, read for the
   // Console window, consed_console_qt.txt and logcat; first, so nothing
   // printed is lost (androidConsole_qt.h)
   androidConsoleCapture_qt();
   // [patched] Qt port (29.2.5.54), requested by Forrest Cowcat: each
   // window's menu bar drawn in the window, as on a desktop (Qt for
   // Android otherwise moves a window's menus into Android's app bar "⋮",
   // one window's at a time); before the QApplication exists
   QCoreApplication::setAttribute( Qt::AA_DontUseNativeMenuBar );
   // [patched] Qt port (29.3.0.05), requested by Forrest Cowcat: UI Size
   // (QT_SCALE_FACTOR), before the QApplication (androidUiScale_qt.h)
   androidApplyUiScale_qt();
   const char* szHome = getenv( "HOME" );
   if ( szHome && *szHome && chdir( szHome ) != 0 )
      perror( ( soAndroidFilePrefix_qt() + QStringLiteral( ": cannot change to $HOME" ) ).toUtf8().constData() );
}


static bool bHasAllFilesAccess_qt()
{
   return QJniObject::callStaticMethod<jboolean>( "android/os/Environment",
                                                  "isExternalStorageManager" );
}


// Settings' page for this app's "All files access" (or, where a phone does
// not have that page, the list of all apps with it)
static void openAllFilesAccessSettings_qt()
{
   // (Qt 6.7+: QtJniTypes::Context converts to QJniObject; Qt 6.4: through QtJniTypes::Object)
   QJniObject context = QNativeInterface::QAndroidApplication::context();
   QJniObject packageName = context.callObjectMethod( "getPackageName", "()Ljava/lang/String;" );
   QJniObject uriString = QJniObject::fromString( QStringLiteral( "package:" ) + packageName.toString() );
   QJniObject uri = QJniObject::callStaticObjectMethod( "android/net/Uri", "parse",
      "(Ljava/lang/String;)Landroid/net/Uri;", uriString.object<jstring>() );

   QJniObject action = QJniObject::fromString(
      QStringLiteral( "android.settings.MANAGE_APP_ALL_FILES_ACCESS_PERMISSION" ) );
   QJniObject intent( "android/content/Intent", "(Ljava/lang/String;Landroid/net/Uri;)V",
                      action.object<jstring>(), uri.object() );
   context.callMethod<void>( "startActivity", "(Landroid/content/Intent;)V", intent.object() );

   QJniEnvironment env;
   if ( env.checkAndClearExceptions() ) {
      QJniObject actionAll = QJniObject::fromString(
         QStringLiteral( "android.settings.MANAGE_ALL_FILES_ACCESS_PERMISSION" ) );
      QJniObject intentAll( "android/content/Intent", "(Ljava/lang/String;)V",
                            actionAll.object<jstring>() );
      context.callMethod<void>( "startActivity", "(Landroid/content/Intent;)V", intentAll.object() );
      env.checkAndClearExceptions();
   }
}


bool bAndroidStartup_qt()
{
   // CowKit 0.37.41.00: a program that keeps to its own folder turns this off (AndroidConfig::bAllFilesAccess)
   while( androidConfig_qt().bAllFilesAccess && !bHasAllFilesAccess_qt() ) {
      QMessageBox box;
      box.setIcon( QMessageBox::Information );
      box.setWindowTitle( soAndroidProduct_qt() );
      // CowKit 0.37.41.00: the first sentence is the program's to give (AndroidConfig::soAllFilesReason)
      const QString soReason = !androidConfig_qt().soAllFilesReason.isEmpty() ? androidConfig_qt().soAllFilesReason :
         QStringLiteral( "%1 opens and saves its files as ordinary files, so it needs \"All files access\"." ).arg( soAndroidProduct_qt() );
      box.setText( soReason + QStringLiteral(
         "\n\n"
         "Click \"Open Settings\", turn on \"Allow access to manage all files\" "
         "for %1, come back here and click \"Continue\"." ).arg( soAndroidProduct_qt() ) );
      QPushButton* pSettings = box.addButton( QStringLiteral( "Open Settings" ), QMessageBox::AcceptRole );
      QPushButton* pContinue = box.addButton( QStringLiteral( "Continue" ), QMessageBox::ActionRole );
      QPushButton* pExit = box.addButton( QStringLiteral( "Exit %1" ).arg( soAndroidProduct_qt() ), QMessageBox::RejectRole );
      box.setDefaultButton( pSettings );
      box.exec();
      if ( box.clickedButton() == pExit ) return false;
      if ( box.clickedButton() == pSettings ) openAllFilesAccessSettings_qt();
      (void) pContinue;   // Continue: check again
   }

   // [patched] Qt port (29.3.0.09), requested by Forrest Cowcat: why Android
   // ended Consed last time (it sometimes started over after switching
   // apps), written to /storage/emulated/0/Consed; this session's log
   // (androidExitInfo_qt.h)
   androidExitInfoStart_qt();
   // [patched] Qt port (29.3.0.14), requested by Forrest Cowcat: the console also to
   // /storage/emulated/0/Consed/consed_console_qt.txt, now that it may be
   // written (androidConsole_qt.h)
   androidConsoleFile_qt();
   // [patched] Qt port (29.3.0.10), requested by Forrest Cowcat: phred,
   // phrap, cross_match ... (the APK's lib<tool>.so) linked into $HOME/bin,
   // first on PATH, so Consed's own "phrap ...", "cross_match ..." run them
   // (androidTools_qt.h)
   androidToolsStart_qt();

   // the folder Consed works in until an ace file's folder is chosen
   // CowKit 0.37.41.00: the folder to start in is kept under the program's own key (AndroidConfig::soStartFolderKey)
   QString soFolder = androidConfig_qt().soStartFolderKey.isEmpty() ? QString() :
      UiSettings::settings().value( androidConfig_qt().soStartFolderKey ).toString();
   if ( soFolder.isEmpty() || !QDir( soFolder ).exists() ) {
      soFolder = soAndroidSharedFolder_qt();
      QDir().mkpath( soFolder );
   }
   QDir::setCurrent( soFolder );

   // [patched] Qt port (29.2.5.54), requested by Forrest Cowcat: the
   // desktop that holds Consed's windows, before the first one is shown
   // (androidDesktop_qt.h)
   androidDesktopStart_qt();
   // [patched] Qt port (29.3.0.14), requested by Forrest Cowcat: the Console window on the
   // desktop, minimized (androidConsole_qt.h)
   androidConsoleWindow_qt();
   // [patched] Qt port (29.3.0.05), requested by Forrest Cowcat: the
   // touchpad pointer, Android's keyboard for text fields, UI Size; their
   // menus in the desktop's menu bar (androidInput_qt.h, androidUiScale_qt.h)
   QMenuBar* pDesktopMenus = pAndroidDesktop_qt() ? pAndroidDesktop_qt()->menuBar() : nullptr;
   androidInputStart_qt( pDesktopMenus );
   androidUiScaleMenu_qt( pDesktopMenus );
   // [patched] Qt port (29.3.0.08), requested by Forrest Cowcat: pinch zoom,
   // the scroll bars and the joystick, the Zoom menu (androidZoom_qt.h)
   androidZoomStart_qt( pDesktopMenus );
   // [patched] Qt port (29.3.0.20), requested by Forrest Cowcat: the
   // desktop's wallpaper (androidWallpaper_qt.h), the middle button's
   // sector bottom left (androidMiddleButton_qt.h)
   androidWallpaperStart_qt();
   androidMiddleButtonStart_qt();
   return true;
}


// content://com.android.externalstorage.documents/tree/primary%3AConsed%2Fproj
//    -> /storage/emulated/0/Consed/proj
// .../tree/<id>/document/<id2>: <id2>.  "primary:" the phone's storage,
// "home:" its Documents folder, "1234-ABCD:" an SD card or USB drive
// (/storage/1234-ABCD).  The Downloads provider: "downloads" its folder,
// "raw:/storage/..." the path itself; its other ids ("msf:123") are not
// paths.
QString soAndroidRealPath_qt( const QString& soFromPicker )
{
   if ( soFromPicker.isEmpty() ) return QString();
   const QUrl url( soFromPicker );
   if ( url.scheme().isEmpty() ) return soFromPicker;       // already a path
   if ( url.isLocalFile() ) return url.toLocalFile();
   if ( url.scheme() != QLatin1String( "content" ) ) return QString();

   const QStringList aSegments =
      url.path( QUrl::FullyEncoded ).split( QLatin1Char( '/' ), Qt::SkipEmptyParts );
   QString soId;
   for( int n = 0; n + 1 < aSegments.size(); ++n ) {
      if ( aSegments[ n ] == QLatin1String( "tree" ) ||
           aSegments[ n ] == QLatin1String( "document" ) )
         soId = QUrl::fromPercentEncoding( aSegments[ n + 1 ].toUtf8() );   // the last one wins
   }
   if ( soId.isEmpty() ) return QString();

   const QString soRoot = QString::fromLatin1( szStorageRoot_qt );
   const QString soHost = url.host();
   if ( soHost == QLatin1String( "com.android.externalstorage.documents" ) ) {
      const int nColon = soId.indexOf( QLatin1Char( ':' ) );
      if ( nColon < 0 ) return QString();
      const QString soVolume = soId.left( nColon );
      const QString soRelative = soId.mid( nColon + 1 );
      QString soBase;
      if ( soVolume == QLatin1String( "primary" ) ) soBase = soRoot;
      else if ( soVolume == QLatin1String( "home" ) ) soBase = soRoot + QStringLiteral( "/Documents" );
      else soBase = QStringLiteral( "/storage/" ) + soVolume;
      return soRelative.isEmpty() ? soBase : soBase + QLatin1Char( '/' ) + soRelative;
   }
   if ( soHost == QLatin1String( "com.android.providers.downloads.documents" ) ) {
      if ( soId == QLatin1String( "downloads" ) ) return soRoot + QStringLiteral( "/Download" );
      if ( soId.startsWith( QLatin1String( "raw:" ) ) ) return soId.mid( 4 );
   }
   return QString();
}


QString soAndroidPickedFolder_qt( QWidget* pParent, const QString& soFromPicker )
{
   if ( soFromPicker.isEmpty() ) return QString();
   const QString soPath = soAndroidRealPath_qt( soFromPicker );
   if ( !soPath.isEmpty() && QDir( soPath ).exists() ) return soPath;
   QMessageBox::warning( pParent, soAndroidProduct_qt(),
      QStringLiteral( "%2 cannot open this folder as an ordinary folder:\n%1\n\n"
                      "Choose it again through the phone's storage (the picker's menu: "
                      "the phone's name or \"Internal storage\"), not through Recent, "
                      "Downloads or another app." ).arg( soPath.isEmpty() ? soFromPicker : soPath, soAndroidProduct_qt() ) );
   return QString();
}

}   // namespace cowkit::originals
