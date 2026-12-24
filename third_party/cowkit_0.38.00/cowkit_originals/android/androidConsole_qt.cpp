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
// from Consed's Qt 6 GUI (gui/qt6/androidConsole_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidConsole_qt.cpp -- Qt port only (29.3.0.14), requested by Forrest
// Cowcat: the console on Android (see androidConsole_qt.h).

#include "androidConsole_qt.h"
#include "androidSwapchain_qt.h"

#include <QApplication>
#include <QPlainTextEdit>
#include <QMdiSubWindow>
#include <QScrollBar>
#include <QTextCursor>
#include <QTimer>
#include <QCloseEvent>
#include <QFontDatabase>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QPointer>

#include <android/log.h>
#include <mutex>
#include <string>
#include <thread>
#include <cerrno>
#include <cstdio>
#include <unistd.h>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

// CowKit 0.37.41.00: the folder, the file names and the log tag from the program's names (androidConfig_qt.h)
QByteArray abLogTag_qt() { return soAndroidFilePrefix_qt().toUtf8(); }
// what is kept in memory: until the file is open (s_early), and until the
// window takes it (s_pending); the oldest dropped beyond this
const std::size_t nMaxKept_qt = 4 * 1024 * 1024;
const int nMaxWindowLines_qt = 20000;

std::mutex s_mutex;
std::string s_early;     // everything before the file was opened
std::string s_pending;   // not yet in the window
std::string s_line;      // the line being collected for logcat
FILE* s_pFile = nullptr;
bool s_bCapturing = false;

void keepAtMost( std::string& s )
{
   if ( s.size() > nMaxKept_qt )
      s.erase( 0, s.size() - nMaxKept_qt );
}

// one piece read from the pipe (the reading thread; s_mutex held)
void takeText( const char* p, const std::size_t n )
{
   if ( s_pFile ) {
      fwrite( p, 1, n, s_pFile );
      fflush( s_pFile );
   } else {
      s_early.append( p, n );
      keepAtMost( s_early );
   }
   s_pending.append( p, n );
   keepAtMost( s_pending );
   for( std::size_t i = 0; i < n; ++i ) {
      if ( p[i] == '\n' ) {
         __android_log_write( ANDROID_LOG_INFO, abLogTag_qt().constData(), s_line.c_str() );
         s_line.clear();
      } else if ( s_line.size() < 4000 ) {   // (logcat cuts long lines anyway)
         s_line += p[i];
      }
   }
}

void readPipe( const int fdRead )
{
   char buffer[ 4096 ];
   for( ;; ) {
      const ssize_t n = read( fdRead, buffer, sizeof( buffer ) );
      if ( n > 0 ) {
         std::lock_guard<std::mutex> lock( s_mutex );
         takeText( buffer, (std::size_t) n );
      } else if ( n < 0 && errno == EINTR ) {
         continue;
      } else {
         break;   // (the write end is never closed while Consed runs)
      }
   }
}

// Qt's messages (warnings ...) to stderr, so into the console (and from
// there to logcat, as Qt's own handler would have sent them)
void qtMessageToStderr( QtMsgType type, const QMessageLogContext&, const QString& soMsg )
{
   const char* szType = "DEBUG";
   switch( type ) {
      case QtWarningMsg:  szType = "WARNING";  break;
      case QtCriticalMsg: szType = "CRITICAL"; break;
      case QtFatalMsg:    szType = "FATAL";    break;
      case QtInfoMsg:     szType = "INFO";     break;
      default: break;
   }
   const QByteArray aLine = QStringLiteral( "[%1] [Qt %2] %3\n" )
      .arg( QDateTime::currentDateTime().toString( QStringLiteral( "hh:mm:ss.zzz" ) ) )
      .arg( QLatin1String( szType ) ).arg( soMsg ).toUtf8();
   fputs( aLine.constData(), stderr );
   // [patched] Qt port (29.3.0.25), requested by Forrest Cowcat: the black
   // screen after switching apps: Vulkan's "window in use" mends itself
   // (androidSwapchain_qt.h); the warning itself is still printed above
   if ( type == QtWarningMsg ) androidSwapchainWarning_qt( soMsg );
}


// the Console window: read only; its close button minimizes it again
class ConsoleWindowQt : public QPlainTextEdit {
public:
   ConsoleWindowQt() {
      setObjectName( QStringLiteral( "cowkitAndroidConsole_qt" ) );
      setWindowTitle( QStringLiteral( "Console" ) );
      setReadOnly( true );
      setLineWrapMode( QPlainTextEdit::NoWrap );
      setMaximumBlockCount( nMaxWindowLines_qt );
      QFont font = QFontDatabase::systemFont( QFontDatabase::FixedFont );
      font.setPixelSize( 13 );
      setFont( font );
      resize( 760, 420 );
      QTimer* pTimer = new QTimer( this );
      QObject::connect( pTimer, &QTimer::timeout, this, [this]() { takePending(); } );
      pTimer->start( 200 );
   }
   void minimize() {
      for( QWidget* p = parentWidget(); p; p = p->parentWidget() ) {
         if ( QMdiSubWindow* pFrame = qobject_cast<QMdiSubWindow*>( p ) ) {
            pFrame->showMinimized();
            return;
         }
      }
   }
   void takePending() {
      std::string sNew;
      {
         std::lock_guard<std::mutex> lock( s_mutex );
         sNew.swap( s_pending );
      }
      if ( sNew.empty() ) return;
      QScrollBar* pBar = verticalScrollBar();
      const bool bAtEnd = pBar->value() >= pBar->maximum();
      // the window keeps the last nMaxWindowLines_qt lines only: more than
      // that at once (a program printing fast) replaces it with their last
      // ones (inserting all of them, for the window to drop again, took
      // seconds: 200000 lines; the file and logcat have every line)
      std::size_t nLines = 0;
      std::size_t iCut = std::string::npos;
      for( std::size_t i = sNew.size(); i-- > 0; ) {
         if ( sNew[i] == '\n' && ++nLines > (std::size_t) nMaxWindowLines_qt ) {
            iCut = i + 1;
            break;
         }
      }
      if ( iCut != std::string::npos ) {
         setPlainText( QString::fromUtf8( sNew.data() + iCut, (int) ( sNew.size() - iCut ) ) );
      } else {
         QTextCursor cursor( document() );
         cursor.movePosition( QTextCursor::End );
         cursor.insertText( QString::fromUtf8( sNew.data(), (int) sNew.size() ) );
      }
      if ( bAtEnd || iCut != std::string::npos ) pBar->setValue( pBar->maximum() );
   }
protected:
   void closeEvent( QCloseEvent* pEvent ) override {
      pEvent->ignore();
      minimize();
   }
};

}   // namespace


void androidConsoleCapture_qt()
{
   if ( s_bCapturing ) return;
   int fds[ 2 ];
   if ( pipe( fds ) != 0 ) {
      __android_log_write( ANDROID_LOG_ERROR, abLogTag_qt().constData(), "console: pipe() failed" );
      return;
   }
   fflush( stdout );
   fflush( stderr );
   dup2( fds[ 1 ], STDOUT_FILENO );
   dup2( fds[ 1 ], STDERR_FILENO );
   close( fds[ 1 ] );
   // stdout to a pipe would be buffered in large blocks: by line, as on a
   // terminal; stderr unbuffered (its last lines before a crash count)
   setvbuf( stdout, nullptr, _IOLBF, 0 );
   setvbuf( stderr, nullptr, _IONBF, 0 );
   s_bCapturing = true;
   std::thread( readPipe, fds[ 0 ] ).detach();
   qInstallMessageHandler( qtMessageToStderr );
   fprintf( stderr, "=== %s %s (Android) console, started %s ===\n",
            soAndroidProduct_qt().toUtf8().constData(), soAndroidVersion_qt().toUtf8().constData(),
            QDateTime::currentDateTime().toString( QStringLiteral( "yyyy-MM-dd hh:mm:ss" ) ).toUtf8().constData() );
}


void androidConsoleFile_qt()
{
   std::lock_guard<std::mutex> lock( s_mutex );
   if ( s_pFile ) return;
   const QString soFolder = soAndroidSharedFolder_qt();
   QDir().mkpath( soFolder );
   const QString soFile = soFolder + QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_console_qt.txt" );
   const QString soPrevious = soFolder + QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_console_qt_previous.txt" );
   if ( QFile::exists( soFile ) ) {
      QFile::remove( soPrevious );
      QFile::rename( soFile, soPrevious );
   }
   s_pFile = fopen( soFile.toUtf8().constData(), "w" );
   if ( !s_pFile ) {
      __android_log_write( ANDROID_LOG_ERROR, abLogTag_qt().constData(),
                           ( QStringLiteral( "console: cannot write " ) + soFile ).toUtf8().constData() );
      return;
   }
   fwrite( s_early.data(), 1, s_early.size(), s_pFile );
   fflush( s_pFile );
   std::string().swap( s_early );
}


void androidConsoleWindow_qt()
{
   static QPointer<ConsoleWindowQt> s_pWindow;
   if ( s_pWindow ) return;
   ConsoleWindowQt* pWindow = new ConsoleWindowQt();
   s_pWindow = pWindow;
   pWindow->takePending();
   pWindow->show();
   // the desktop puts the window into a frame in a queued call made by this
   // show(); this queued call comes after it: then the frame is minimized
   QMetaObject::invokeMethod( pWindow, [pWindow]() { pWindow->minimize(); }, Qt::QueuedConnection );
}

}   // namespace cowkit::originals
