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
// from Consed's Qt 6 GUI (gui/qt6/androidExitInfo_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidExitInfo_qt.cpp -- Qt port only (29.3.0.09), requested by Forrest
// Cowcat.  See androidExitInfo_qt.h.

#include "androidExitInfo_qt.h"

#include <QCoreApplication>
#include <QtCore/qcoreapplication_platform.h>   // QNativeInterface::QAndroidApplication
#include <QGuiApplication>
#include <QScreen>
#include <QJniObject>
#include <QJniEnvironment>
#include <QMessageBox>
#include <QSettings>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStringList>

#include <stdio.h>
#include <stdlib.h>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

static const char* szSettingsKeySeen_qt = "androidExitInfoSeenUpTo";

// ApplicationExitInfo.REASON_*
static QString soReasonName_qt( int nReason )
{
   switch( nReason ) {
      case 0:  return QStringLiteral( "UNKNOWN" );
      case 1:  return QStringLiteral( "EXIT_SELF (the program ended itself)" );
      case 2:  return QStringLiteral( "SIGNALED (killed by a signal)" );
      case 3:  return QStringLiteral( "LOW_MEMORY (Android needed the memory)" );
      case 4:  return QStringLiteral( "CRASH (Java exception)" );
      case 5:  return QStringLiteral( "CRASH_NATIVE (crash in %1 / Qt code)" ).arg( soAndroidProduct_qt() );
      case 6:  return QStringLiteral( "ANR (not responding)" );
      case 7:  return QStringLiteral( "INITIALIZATION_FAILURE" );
      case 8:  return QStringLiteral( "PERMISSION_CHANGE" );
      case 9:  return QStringLiteral( "EXCESSIVE_RESOURCE_USAGE" );
      case 10: return QStringLiteral( "USER_REQUESTED (swiped away / force stop)" );
      case 11: return QStringLiteral( "USER_STOPPED" );
      case 12: return QStringLiteral( "DEPENDENCY_DIED" );
      case 13: return QStringLiteral( "OTHER (ended by the system, e.g. Samsung's battery saving)" );
      case 14: return QStringLiteral( "FREEZER" );
      case 15: return QStringLiteral( "PACKAGE_STATE_CHANGE" );
      case 16: return QStringLiteral( "PACKAGE_UPDATED (a new APK was installed)" );
      default: return QStringLiteral( "reason %1" ).arg( nReason );
   }
}

static QString soNow_qt()
{
   return QDateTime::currentDateTime().toString( QStringLiteral( "yyyy-MM-dd HH:mm:ss.zzz" ) );
}

static QString soSessionLogPath_qt()
{
   const char* szHome = getenv( "HOME" );
   return QString::fromLocal8Bit( szHome && *szHome ? szHome : "." ) +
      QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_session_qt.log" );
}

// one line, opened and closed each time: still there if the process is
// killed right after
static void sessionLine_qt( const QString& soText )
{
   FILE* pFile = fopen( soSessionLogPath_qt().toLocal8Bit().constData(), "a" );
   if ( !pFile ) return;
   fprintf( pFile, "%s %s\n", soNow_qt().toUtf8().constData(), soText.toUtf8().constData() );
   fclose( pFile );
}

static void sessionCleanExit_qt()
{
   sessionLine_qt( QStringLiteral( "clean exit" ) );
}

// [patched] Qt port (29.3.0.25), requested by Forrest Cowcat: the file
// /storage/emulated/0/Consed/consed_android_exits_qt.txt he sent stopped at
// 2026-11-04 (29.3.0.12) though later versions had started many times.
// Android lets an app write only the files in that shared folder that this
// installation made; after Consed is uninstalled and installed again (an
// APK signed with another key cannot be installed over the old one), the
// old file can be read but not added to.  Then the text goes to the first
// of name_2.txt ... name_9.txt that can be written, and the console says
// which.  Returns the file written ("" if none).
static QString soAppendText_qt( const QString& soPath, const QString& soText )
{
   QString soTry = soPath;
   for( int n = 1; n <= 9; ++n ) {
      if ( n > 1 ) {
         soTry = soPath;
         soTry.insert( soTry.lastIndexOf( QLatin1Char( '.' ) ), QStringLiteral( "_%1" ).arg( n ) );
      }
      QFile file( soTry );
      if ( file.open( QIODevice::Append | QIODevice::Text ) ) {
         file.write( soText.toUtf8() );
         if ( n > 1 )
            fprintf( stderr, "cannot add to %s (made by an earlier installation of %s?): wrote %s\n",
                     soPath.toUtf8().constData(), soAndroidProduct_qt().toUtf8().constData(), soTry.toUtf8().constData() );
         return soTry;
      }
   }
   fprintf( stderr, "cannot write %s\n", soPath.toUtf8().constData() );
   return QString();
}

// Android's trace of a crash (a tombstone, binary) or an ANR (text)
static bool bSaveTrace_qt( QJniObject& info, const QString& soPath )
{
   QJniEnvironment env;
   QJniObject stream = info.callObjectMethod( "getTraceInputStream", "()Ljava/io/InputStream;" );
   if ( env.checkAndClearExceptions() || !stream.isValid() ) return false;
   QFile file( soPath );
   if ( !file.open( QIODevice::WriteOnly ) ) {
      stream.callMethod<void>( "close" );
      env.checkAndClearExceptions();
      return false;
   }
   const jsize nChunk = 65536;
   jbyteArray aBytes = env->NewByteArray( nChunk );
   QByteArray buffer( nChunk, 0 );
   for( ;; ) {
      const jint nRead = stream.callMethod<jint>( "read", "([B)I", aBytes );
      if ( env.checkAndClearExceptions() || nRead <= 0 ) break;
      env->GetByteArrayRegion( aBytes, 0, nRead, reinterpret_cast<jbyte*>( buffer.data() ) );
      file.write( buffer.constData(), nRead );
   }
   env->DeleteLocalRef( aBytes );
   stream.callMethod<void>( "close" );
   env.checkAndClearExceptions();
   return file.size() > 0;
}

// the log lines Consed's own processes left (Android lets an app read its own)
static bool bSaveLogcat_qt( const QString& soPath )
{
   QProcess process;
   process.start( QStringLiteral( "logcat" ),
                  { QStringLiteral( "-d" ), QStringLiteral( "-v" ), QStringLiteral( "threadtime" ),
                    QStringLiteral( "-b" ), QStringLiteral( "main,system,crash" ) } );
   if ( !process.waitForFinished( 15000 ) ) {
      process.kill();
      process.waitForFinished( 1000 );
   }
   const QByteArray output = process.readAllStandardOutput() + process.readAllStandardError();
   if ( output.isEmpty() ) return false;
   QFile file( soPath );
   if ( !file.open( QIODevice::WriteOnly ) ) return false;
   file.write( output );
   return true;
}


void androidExitInfoStart_qt()
{
   // the last session's log, then a new one
   QString soLastSession;
   {
      QFile file( soSessionLogPath_qt() );
      if ( file.open( QIODevice::ReadOnly | QIODevice::Text ) )
         soLastSession = QString::fromUtf8( file.readAll() );
   }
   const bool bLastSessionClean = soLastSession.trimmed().endsWith( QStringLiteral( "clean exit" ) );
   QFile::remove( soSessionLogPath_qt() );
   sessionLine_qt( QStringLiteral( "start, %1 %2, pid %3" )
                   .arg( soAndroidProduct_qt(), soAndroidVersion_qt() )
                   .arg( QCoreApplication::applicationPid() ) );
   atexit( sessionCleanExit_qt );

   // why Android ended Consed's earlier processes (newest first; up to 16,
   // so the first start of a new version also reports the ones before it)
   QJniEnvironment env;
   QJniObject context = QNativeInterface::QAndroidApplication::context();
   QJniObject packageName = context.callObjectMethod( "getPackageName", "()Ljava/lang/String;" );
   QJniObject service = QJniObject::fromString( QStringLiteral( "activity" ) );
   QJniObject activityManager = context.callObjectMethod( "getSystemService",
      "(Ljava/lang/String;)Ljava/lang/Object;", service.object<jstring>() );
   QJniObject list;
   if ( activityManager.isValid() )
      list = activityManager.callObjectMethod( "getHistoricalProcessExitReasons",
         "(Ljava/lang/String;II)Ljava/util/List;", packageName.object<jstring>(), jint( 0 ), jint( 16 ) );
   if ( env.checkAndClearExceptions() ) list = QJniObject();

   QSettings& settings = UiSettings::settings();
   const qint64 nSeenUpTo = settings.value( szSettingsKeySeen_qt, 0 ).toLongLong();
   qint64 nNewestSeen = nSeenUpTo;
   QString soReport;
   QString soSummary;
   QStringList aFiles;
   bool bShowMessage = false;
   const int nEntries = list.isValid() ? list.callMethod<jint>( "size" ) : 0;
   QDir().mkpath( soAndroidSharedFolder_qt() );
   for( int n = 0; n < nEntries; ++n ) {
      QJniObject info = list.callObjectMethod( "get", "(I)Ljava/lang/Object;", jint( n ) );
      if ( env.checkAndClearExceptions() || !info.isValid() ) continue;
      const qint64 nTime = info.callMethod<jlong>( "getTimestamp" );
      if ( nTime <= nSeenUpTo ) continue;
      nNewestSeen = qMax( nNewestSeen, nTime );
      const int nReason = info.callMethod<jint>( "getReason" );
      const int nStatus = info.callMethod<jint>( "getStatus" );
      const QString soWhen = QDateTime::fromMSecsSinceEpoch( nTime ).toString( QStringLiteral( "yyyy-MM-dd HH:mm:ss" ) );
      const QString soDescription = info.callObjectMethod( "getDescription", "()Ljava/lang/String;" ).toString();
      const QString soAll = info.callObjectMethod( "toString", "()Ljava/lang/String;" ).toString();
      env.checkAndClearExceptions();

      soReport += QStringLiteral( "  ended %1: %2, status %3, \"%4\"\n    %5\n" )
         .arg( soWhen, soReasonName_qt( nReason ) ).arg( nStatus ).arg( soDescription, soAll );

      // the user's own ends are not a problem; nor Consed's own exit after
      // a clean session (Quit Consed)
      const bool bUsers = nReason == 10 || nReason == 11 || nReason == 15 || nReason == 16 ||
                          ( nReason == 1 && n == 0 && bLastSessionClean );
      if ( n == 0 && !bUsers ) {
         bShowMessage = true;
         soSummary = QStringLiteral( "%1 at %2" ).arg( soReasonName_qt( nReason ), soWhen );
         if ( !soDescription.isEmpty() ) soSummary += QStringLiteral( "\n(\"%1\")" ).arg( soDescription );
      }
      if ( !bUsers && ( nReason == 4 || nReason == 5 || nReason == 6 ) ) {
         const QString soStamp = QDateTime::fromMSecsSinceEpoch( nTime ).toString( QStringLiteral( "yyyyMMdd_HHmmss" ) );
         const QString soTrace = soAndroidSharedFolder_qt() +
            QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_android_exit_%1.trace" ).arg( soStamp );
         if ( bSaveTrace_qt( info, soTrace ) ) {
            aFiles << soTrace;
            soReport += QStringLiteral( "    Android's trace: %1\n" ).arg( soTrace );
         }
      }
   }
   if ( nNewestSeen != nSeenUpTo ) settings.setValue( szSettingsKeySeen_qt, nNewestSeen );
   if ( !list.isValid() )
      soReport += QStringLiteral( "  (Android gave no exit reasons)\n" );

   // nothing new and the last session ended cleanly: no report
   if ( !soReport.isEmpty() || !bLastSessionClean ) {
      const QString soReportPath = soAndroidSharedFolder_qt() +
         QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_android_exits_qt.txt" );
      QString soText = QStringLiteral( "==== %1  %2 %3 started; last session %4\n" )
         .arg( soNow_qt(), soAndroidProduct_qt(), soAndroidVersion_qt(),
               bLastSessionClean ? QStringLiteral( "ended cleanly" )
                                 : soLastSession.isEmpty() ? QStringLiteral( "has no log" )
                                                           : QStringLiteral( "did NOT end cleanly" ) );
      soText += soReport.isEmpty() ? QStringLiteral( "  (no new exit reasons from Android)\n" ) : soReport;
      if ( bShowMessage || !bLastSessionClean ) {
         const QString soLogcat = soAndroidSharedFolder_qt() +
            QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_android_logcat_%1.txt" )
            .arg( QDateTime::currentDateTime().toString( QStringLiteral( "yyyyMMdd_HHmmss" ) ) );
         if ( bSaveLogcat_qt( soLogcat ) ) {
            aFiles << soLogcat;
            soText += QStringLiteral( "  log (logcat -d): %1\n" ).arg( soLogcat );
         }
      }
      if ( !soLastSession.isEmpty() ) {
         soText += QStringLiteral( "  last session's log:\n" );
         for( const QString& soLine : soLastSession.split( QLatin1Char( '\n' ), Qt::SkipEmptyParts ) )
            soText += QStringLiteral( "    " ) + soLine + QLatin1Char( '\n' );
      }
      const QString soWritten = soAppendText_qt( soReportPath, soText );
      aFiles.prepend( soWritten.isEmpty() ? soReportPath : soWritten );

      if ( bShowMessage ) {
         QMessageBox::information( nullptr, soAndroidProduct_qt(),
            QStringLiteral( "Last time Android ended %1:\n%2\n\n"
                            "Written to:\n%3" ).arg( soAndroidProduct_qt(), soSummary, aFiles.join( QLatin1Char( '\n' ) ) ) );
      }
   }

   // this session: each change of Android's app state and of the screen
   if ( QGuiApplication* pApp = qobject_cast<QGuiApplication*>( QCoreApplication::instance() ) ) {
      QObject::connect( pApp, &QGuiApplication::applicationStateChanged, pApp,
                        []( Qt::ApplicationState eState ) {
         const char* sz = eState == Qt::ApplicationActive ? "active" :
                          eState == Qt::ApplicationInactive ? "inactive" :
                          eState == Qt::ApplicationHidden ? "hidden" :
                          eState == Qt::ApplicationSuspended ? "suspended (in the background)" : "?";
         sessionLine_qt( QStringLiteral( "state: %1" ).arg( QString::fromLatin1( sz ) ) );
      } );
      if ( QScreen* pScreen = pApp->primaryScreen() ) {
         QObject::connect( pScreen, &QScreen::geometryChanged, pApp, []( const QRect& rect ) {
            sessionLine_qt( QStringLiteral( "screen: %1x%2" ).arg( rect.width() ).arg( rect.height() ) );
         } );
      }
   }
}

}   // namespace cowkit::originals
