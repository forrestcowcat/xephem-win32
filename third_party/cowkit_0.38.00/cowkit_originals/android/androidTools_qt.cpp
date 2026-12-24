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
// from Consed's Qt 6 GUI (gui/qt6/androidTools_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidTools_qt.cpp -- Qt port only (29.3.0.10), requested by Forrest
// Cowcat.  See androidTools_qt.h.

#include "androidTools_qt.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QDateTime>
#include <QSettings>

#ifdef __ANDROID__
#include <QCoreApplication>
#include <QtCore/qcoreapplication_platform.h>   // QNativeInterface::QAndroidApplication
#include <QJniObject>
#include <QJniEnvironment>
#endif

#include <stdlib.h>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {



QStringList aAndroidToolNames_qt()
{
   // CowKit 0.37.41.00: the program's own list (AndroidConfig::aToolNames; Consed: phred, phd2fasta, phrap, cross_match, swat)
   return androidConfig_qt().aToolNames;
}


// the program run once without arguments: its first line (its usage or
// version), or why it did not run
static QString soRunOnce_qt( const QString& soProgram, const QString& soWorkDir )
{
   QProcess process;
   process.setWorkingDirectory( soWorkDir );
   process.setProcessChannelMode( QProcess::MergedChannels );
   process.start( soProgram, QStringList() );
   if ( !process.waitForStarted( 5000 ) )
      return QStringLiteral( "did NOT start: %1" ).arg( process.errorString() );
   process.closeWriteChannel();   // a program waiting for input ends
   if ( !process.waitForFinished( 5000 ) ) {
      process.kill();
      process.waitForFinished( 1000 );
      return QStringLiteral( "started, still running after 5 s (stopped)" );
   }
   const QString soOutput = QString::fromLocal8Bit( process.readAll() );
   QString soFirst;
   for( const QString& soLine : soOutput.split( QLatin1Char( '\n' ) ) )
      if ( !soLine.trimmed().isEmpty() ) { soFirst = soLine.trimmed(); break; }
   return QStringLiteral( "ran, exit %1: \"%2\"" ).arg( process.exitCode() ).arg( soFirst.left( 100 ) );
}


QStringList aAndroidToolsSetUp_qt( const QString& soNativeLibDir, const QString& soHome,
                                   const QList<AndroidConfig::ToolFile>& aToolFiles, bool bRunEachOnce )
{
   QStringList aReport;
   aReport << QStringLiteral( "native-library folder: %1" ).arg( soNativeLibDir );

   // the links
   const QString soBin = soHome + QStringLiteral( "/bin" );
   QDir().mkpath( soBin );
   QStringList aLinked;
   for( const QString& soTool : aAndroidToolNames_qt() ) {
      const QString soTarget = soNativeLibDir + QStringLiteral( "/lib" ) + soTool + QStringLiteral( ".so" );
      const QString soLink = soBin + QLatin1Char( '/' ) + soTool;
      if ( !QFileInfo::exists( soTarget ) ) {
         QFile::remove( soLink );
         aReport << QStringLiteral( "%1: lib%1.so NOT in the APK" ).arg( soTool );
         continue;
      }
      const QFileInfo infoLink( soLink );
      if ( !( infoLink.isSymLink() && infoLink.symLinkTarget() == soTarget ) ) {
         QFile::remove( soLink );
         if ( !QFile::link( soTarget, soLink ) ) {
            aReport << QStringLiteral( "%1: could NOT make the link %2" ).arg( soTool, soLink );
            continue;
         }
      }
      aLinked << soTool;
      aReport << QStringLiteral( "%1: %2 -> %3" ).arg( soTool, soLink, soTarget );
   }

   // PATH: $HOME/bin first (once)
   const QByteArray path = qgetenv( "PATH" );
   const QStringList aPath = QString::fromLocal8Bit( path ).split( QLatin1Char( ':' ), Qt::SkipEmptyParts );
   if ( aPath.isEmpty() || aPath.first() != soBin ) {
      QStringList aNew = aPath;
      aNew.removeAll( soBin );
      aNew.prepend( soBin );
      qputenv( "PATH", aNew.join( QLatin1Char( ':' ) ).toLocal8Bit() );
   }
   aReport << QStringLiteral( "PATH=%1" ).arg( QString::fromLocal8Bit( qgetenv( "PATH" ) ) );

   // phred's parameter file
   // CowKit 0.37.41.00: the files the programs read (Consed: phredpar.dat, PHRED_PARAMETER_FILE), any number of them
   for( const AndroidConfig::ToolFile& toolFile : aToolFiles ) {
      const QString soDir = soHome + QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_tools" );
      const QString soCopy = soDir + QLatin1Char( '/' ) + toolFile.soName;
      if ( !toolFile.soFrom.isEmpty() && QFile::exists( toolFile.soFrom ) ) {
         QDir().mkpath( soDir );
         QFile::remove( soCopy );   // the one in this APK
         if ( QFile::copy( toolFile.soFrom, soCopy ) ) {
            QFile::setPermissions( soCopy, QFile::ReadOwner | QFile::WriteOwner );
            if ( !toolFile.abEnv.isEmpty() && qgetenv( toolFile.abEnv.constData() ).isEmpty() )
               qputenv( toolFile.abEnv.constData(), soCopy.toLocal8Bit() );
            aReport << QStringLiteral( "%1: %2" ).arg( toolFile.soName, soCopy );
         }
         else
            aReport << QStringLiteral( "%1: could NOT copy %2 to %3" ).arg( toolFile.soName, toolFile.soFrom, soCopy );
      }
      else
         aReport << QStringLiteral( "%1: NOT in the APK (%2)" ).arg( toolFile.soName, toolFile.soFrom );
      if ( !toolFile.abEnv.isEmpty() )
         aReport << QStringLiteral( "%1=%2" ).arg( QString::fromLatin1( toolFile.abEnv ),
                                                   QString::fromLocal8Bit( qgetenv( toolFile.abEnv.constData() ) ) );
   }

   if ( bRunEachOnce ) {
      for( const QString& soTool : aLinked )
         aReport << QStringLiteral( "run %1: %2" ).arg( soTool, soRunOnce_qt( soTool, soHome ) );
   }
   return aReport;
}


#ifdef __ANDROID__
void androidToolsStart_qt()
{
   QJniEnvironment env;
   QJniObject context = QNativeInterface::QAndroidApplication::context();
   QJniObject appInfo = context.callObjectMethod( "getApplicationInfo",
                                                  "()Landroid/content/pm/ApplicationInfo;" );
   QString soNativeLibDir;
   if ( appInfo.isValid() )
      soNativeLibDir = appInfo.getObjectField<jstring>( "nativeLibraryDir" ).toString();
   env.checkAndClearExceptions();

   const char* szHome = getenv( "HOME" );
   const QString soHome = QString::fromLocal8Bit( szHome && *szHome ? szHome : "." );

   // run each once per APK (its install time)
   qint64 nInstalled = 0;
   {
      QJniObject packageName = context.callObjectMethod( "getPackageName", "()Ljava/lang/String;" );
      QJniObject packageManager = context.callObjectMethod( "getPackageManager",
                                                            "()Landroid/content/pm/PackageManager;" );
      QJniObject packageInfo = packageManager.callObjectMethod( "getPackageInfo",
         "(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;", packageName.object<jstring>(), jint( 0 ) );
      if ( !env.checkAndClearExceptions() && packageInfo.isValid() )
         nInstalled = packageInfo.getField<jlong>( "lastUpdateTime" );
      env.checkAndClearExceptions();
   }
   QSettings& settings = UiSettings::settings();
   const bool bRunEachOnce = settings.value( "androidToolsCheckedInstall" ).toLongLong() != nInstalled;

   const QStringList aReport = aAndroidToolsSetUp_qt( soNativeLibDir, soHome,
      androidConfig_qt().aToolFiles, bRunEachOnce );

   if ( bRunEachOnce ) {
      settings.setValue( "androidToolsCheckedInstall", nInstalled );
      const QString soFolder = soAndroidSharedFolder_qt();
      QDir().mkpath( soFolder );
      // [patched] Qt port (29.3.0.25), requested by Forrest Cowcat: a file
      // an earlier installation of Consed made cannot be added to (see
      // androidExitInfo_qt.cpp, soAppendText_qt): then the first of
      // consed_android_tools_qt_2.txt ... _9.txt that can be written
      QFile file( soFolder + QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_android_tools_qt.txt" ) );
      for( int n = 2; n <= 10 && !file.open( QIODevice::Append | QIODevice::Text ); ++n )
         if ( n <= 9 ) file.setFileName( soFolder + QLatin1Char( '/' ) + soAndroidFilePrefix_qt() + QStringLiteral( "_android_tools_qt_%1.txt" ).arg( n ) );
      if ( file.isOpen() ) {
         QString soText = QStringLiteral( "==== %1  %2 %3\n" )
            .arg( QDateTime::currentDateTime().toString( QStringLiteral( "yyyy-MM-dd HH:mm:ss" ) ),
                  soAndroidProduct_qt(), soAndroidVersion_qt() );
         for( const QString& soLine : aReport ) soText += QStringLiteral( "  " ) + soLine + QLatin1Char( '\n' );
         file.write( soText.toUtf8() );
      }
   }
}
#endif

}   // namespace cowkit::originals
