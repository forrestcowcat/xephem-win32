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
// appLog_qt.cpp -- CowKit 0.16.6: see appLog_qt.h.  Consed's consedLog_qt.cpp (29.2.5.64) with
// its names taken out: consed.log -> <log prefix>.log, "Consed (<version>, Windows)" -> the
// product name and version of UiSettings; a path can be given (the tests, other systems).

#include <cowkit_originals/app/appLog_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QSysInfo>
#include <QtGlobal>
#include <cstdio>

namespace cowkit::originals {

namespace {

FILE* s_pLogFile_qt = nullptr;

void appMessageHandler_qt( QtMsgType type, const QMessageLogContext&, const QString& soMsg )
{
   const char* szTypeLabel = "DEBUG";
   switch ( type ) {
      case QtWarningMsg:  szTypeLabel = "WARNING";  break;
      case QtCriticalMsg: szTypeLabel = "CRITICAL"; break;
      case QtFatalMsg:    szTypeLabel = "FATAL";    break;
      case QtInfoMsg:     szTypeLabel = "INFO";     break;
      default: break;
   }
   const QString soLine = QStringLiteral( "[%1] [%2] %3\n" )
      .arg( QDateTime::currentDateTime().toString( QStringLiteral( "hh:mm:ss.zzz" ) ),
            QString::fromLatin1( szTypeLabel ), soMsg );
   const QByteArray abLine = soLine.toUtf8();
   std::fputs( abLine.constData(), stderr );
   std::fflush( stderr );
   if ( s_pLogFile_qt ) {
      std::fputs( abLine.constData(), s_pLogFile_qt );
      std::fflush( s_pLogFile_qt );
   }
}

}   // namespace

void setUpAppLog_qt( const QString& soLogPath )
{
   static bool bDone = false;
   if ( bDone ) return;
   QString soPath = soLogPath;
#ifdef _WIN32
   if ( soPath.isEmpty() )
      soPath = QCoreApplication::applicationDirPath() + QLatin1Char( '/' ) + QString::fromLatin1( UiSettings::logPrefix() ) + QStringLiteral( ".log" );
   const char* szSystem = "Windows";
#else
   if ( soPath.isEmpty() ) return;   // a terminal shows the messages
   const QByteArray abSystem = QSysInfo::kernelType().toUtf8();
   const char* szSystem = abSystem.constData();
#endif
   bDone = true;
   s_pLogFile_qt = std::fopen( QFile::encodeName( soPath ).constData(), "w" );
   qInstallMessageHandler( appMessageHandler_qt );
   qInfo( "=== %s (%s, %s) started %s ===", qUtf8Printable( UiSettings::productName() ),
          qUtf8Printable( UiSettings::config().soVersion ), szSystem,
          qUtf8Printable( QDateTime::currentDateTime().toString( QStringLiteral( "yyyy-MM-dd hh:mm:ss" ) ) ) );
}

}   // namespace cowkit::originals
