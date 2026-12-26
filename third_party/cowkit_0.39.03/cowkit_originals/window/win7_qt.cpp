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
// CowKit 0.16.15: moved from the Consed Qt port (29.1.0.10, part 4).  See win7_qt.h.
// Windows headers first: QtWinExtras brings in <windows.h>, whose rpcndr.h "byte" is ambiguous
// with std::byte in a program that has "using namespace std" in a header (Consed does)
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include    <windows.h>

#include    "win7_qt.h"
#include    "../settings/UiSettings_qt.h"

#include    <QApplication>
#include    <QCoreApplication>
#include    <QDir>
#include    <QEvent>
#include    <QFileInfo>
#include    <QObject>
#include    <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK( 5, 9, 0 )
#include    <QOperatingSystemVersion>
#else
#include    <QSysInfo>   // (Consed 29.1.0.09) Qt 5.6 has no QOperatingSystemVersion
#endif
#include    <QSettings>
#include    <QStringList>
#include    <QWidget>
#include    <QWindow>

#include    <QtWin>
#include    <QWinEvent>
#include    <QWinJumpList>
#include    <QWinJumpListCategory>
#include    <QWinJumpListItem>
#include    <QWinTaskbarButton>
#include    <QWinTaskbarProgress>


namespace cowkit::originals {

// the most files the jump list shows
static const int nMaxRecentAceFiles = 10;

// in UiSettings' settings (Consed: QSettings( "Consed", "QtPort" ))
static const char szRecentAceFilesKey[] = "win7RecentAceFiles";

// win7SetJumpList_qt (CowKit 0.16.15)
static QString* psoJumpListTitle = nullptr;
static QString* psoJumpListArgument = nullptr;


static QWidget* widMainWindow = nullptr;
static QWinTaskbarButton* pTaskbarButton = nullptr;
static QWinJumpList* pJumpList = nullptr;
static QWinJumpListCategory* pRecentCategory = nullptr;
static int nBusyDepth = 0;



// (Consed 29.1.0.09, the merged Windows build, requested by Forrest Cowcat)
// one exe for XP to 11, so what this Windows can do is decided here at run time.  The Windows version as major.minor
// (5.1 XP, 6.0 Vista, 6.1 7, 6.2 8, 10.0 10 / 11)
static bool bWindowsAtLeast( const int nMajor, const int nMinor ) {
#if QT_VERSION >= QT_VERSION_CHECK( 5, 9, 0 )
   return QOperatingSystemVersion::current() >=
      QOperatingSystemVersion( QOperatingSystemVersion::Windows, nMajor, nMinor );
#else
   // Qt 5.6: QSysInfo::WindowsVersion (WV_XP 0x30, WV_VISTA 0x80,
   // WV_WINDOWS7 0x90, WV_WINDOWS8 0xa0 ...; the NT versions are in order)
   int nWanted = QSysInfo::WV_XP;
   if ( nMajor > 6 || ( nMajor == 6 && nMinor >= 2 ) )
      nWanted = QSysInfo::WV_WINDOWS8;
   else if ( nMajor == 6 && nMinor == 1 )
      nWanted = QSysInfo::WV_WINDOWS7;
   else if ( nMajor == 6 )
      nWanted = QSysInfo::WV_VISTA;
   return ( QSysInfo::WindowsVersion & QSysInfo::WV_NT_based ) >= nWanted;
#endif
}


// Vista, Windows 7 and Server 2008 / 2008 R2 (6.0, 6.1) have the Aero
// glass; Windows 8 and later keep the composition always on but have no
// glass, so the sheet of glass would show as a transparent or black window
// there; XP has no composition (QtWin::isCompositionEnabled() is false)
static bool bWindowsHasGlass() {
   return bWindowsAtLeast( 6, 0 ) && !bWindowsAtLeast( 6, 2 );
}


// the taskbar progress and the jump list came with Windows 7 (6.1)
static bool bWindowsHasTaskbarExtras() {
   return bWindowsAtLeast( 6, 1 );
}


// as Qt's own QtWinExtras example (musicplayer): glass on -- the frame
// extended over the whole window, the window's own background
// transparent; glass off -- the frame reset, the window's ordinary
// background
static void setGlass( QWidget* widWindow, const bool bGlass ) {
   if ( bGlass ) {
      widWindow->setAttribute( Qt::WA_TranslucentBackground, true );
      widWindow->setAttribute( Qt::WA_NoSystemBackground, false );
      QtWin::extendFrameIntoClientArea( widWindow, -1, -1, -1, -1 );
   }
   else {
      QtWin::resetExtendedFrame( widWindow );
      widWindow->setAttribute( Qt::WA_TranslucentBackground, false );
   }
   widWindow->update();
}



// the user turning the Aero theme (the desktop composition) on or off
// while the program runs: QtWinExtras sends this event to the window
class win7CompositionWatcher_qt : public QObject {
 public:
   win7CompositionWatcher_qt( QObject* pParent ) : QObject( pParent ) {}

 protected:
   bool eventFilter( QObject* pObject, QEvent* pEvent ) override {
      if ( pEvent->type() == QWinEvent::CompositionChange &&
           pObject == widMainWindow ) {
         QWinCompositionChangeEvent* pChange =
            static_cast<QWinCompositionChangeEvent*>( pEvent );
         setGlass( widMainWindow,
                   bWindowsHasGlass() && pChange->isCompositionEnabled() );
      }
      return QObject::eventFilter( pObject, pEvent );
   }
};



// the jump list's list (Consed: "Recent Assemblies") from the saved list
static void fillRecentCategory() {
   if ( !pRecentCategory ) return;

   QStringList aAceFiles =
      UiSettings::settings().value( szRecentAceFilesKey ).toStringList();

   pRecentCategory->clear();
   const QString soProgram =
      QDir::toNativeSeparators( QCoreApplication::applicationFilePath() );
   for( const QString& soAceFile : aAceFiles ) {
      QFileInfo info( soAceFile );
      QStringList aArguments;
      if ( psoJumpListArgument && !psoJumpListArgument->isEmpty() )
         aArguments << *psoJumpListArgument;   // Consed: "-ace"
      aArguments << soAceFile;
      QWinJumpListItem* pItem =
         pRecentCategory->addLink( info.fileName(), soProgram, aArguments );
      pItem->setWorkingDirectory( QDir::toNativeSeparators( info.absolutePath() ) );
      pItem->setDescription( soAceFile );
   }
   pRecentCategory->setVisible( !aAceFiles.isEmpty() );
}



void win7PrepareMainWindow_qt( QWidget* widTopLevel ) {
   if ( !widTopLevel || widMainWindow ) return;
   widMainWindow = widTopLevel;

   // glass, before the window is shown (as the musicplayer example does it
   // in its constructor)
   setGlass( widTopLevel, bWindowsHasGlass() && QtWin::isCompositionEnabled() );
   widTopLevel->installEventFilter( new win7CompositionWatcher_qt( widTopLevel ) );

   // (Consed 29.1.0.09) XP and Vista have no taskbar progress and no jump list
   if ( !bWindowsHasTaskbarExtras() ) return;

   // the taskbar button needs the window's native handle
   widTopLevel->createWinId();
   pTaskbarButton = new QWinTaskbarButton( widTopLevel );
   pTaskbarButton->setWindow( widTopLevel->windowHandle() );
   // minimum == maximum == 0: the busy (indeterminate) progress
   pTaskbarButton->progress()->setRange( 0, 0 );
   pTaskbarButton->progress()->setVisible( nBusyDepth > 0 );

   pJumpList = new QWinJumpList( widTopLevel );
   pRecentCategory = new QWinJumpListCategory(
      psoJumpListTitle ? *psoJumpListTitle : QStringLiteral( "Recent Files" ) );
   pJumpList->addCategory( pRecentCategory );
   fillRecentCategory();
}



void win7TaskbarBusy_qt( const bool bBusy ) {
   if ( bBusy )
      ++nBusyDepth;
   else if ( nBusyDepth > 0 )
      --nBusyDepth;

   if ( pTaskbarButton )
      pTaskbarButton->progress()->setVisible( nBusyDepth > 0 );
}



void win7AddRecentAceFile_qt( const char* szAceFile ) {
   if ( !szAceFile || !*szAceFile ) return;
   // the batch modes (autoFinish ...) run without the main window
   if ( !qobject_cast<QApplication*>( QCoreApplication::instance() ) ) return;

   const QString soAceFile = QDir::toNativeSeparators(
      QFileInfo( QString::fromLocal8Bit( szAceFile ) ).absoluteFilePath() );

   QSettings& settings = UiSettings::settings();
   QStringList aAceFiles = settings.value( szRecentAceFilesKey ).toStringList();
   // newest first, each file once (Windows paths: case does not matter)
   for( int n = aAceFiles.size() - 1; n >= 0; --n ) {
      if ( aAceFiles[n].compare( soAceFile, Qt::CaseInsensitive ) == 0 )
         aAceFiles.removeAt( n );
   }
   aAceFiles.prepend( soAceFile );
   while( aAceFiles.size() > nMaxRecentAceFiles )
      aAceFiles.removeLast();
   settings.setValue( szRecentAceFilesKey, aAceFiles );

   fillRecentCategory();
}



void win7SetJumpList_qt( const QString& soTitle, const QString& soArgument ) {
   if ( !psoJumpListTitle ) psoJumpListTitle = new QString;
   if ( !psoJumpListArgument ) psoJumpListArgument = new QString;
   *psoJumpListTitle = soTitle;
   *psoJumpListArgument = soArgument;
   if ( pRecentCategory ) {
      pRecentCategory->setTitle( soTitle );
      fillRecentCategory();
   }
}

}   // namespace cowkit::originals
