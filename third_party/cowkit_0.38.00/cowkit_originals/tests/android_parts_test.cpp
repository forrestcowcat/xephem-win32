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
// android_parts_test.cpp -- CowKit 0.37.41.00, requested by Forrest Cowcat: the Android parts
// (cowkit_originals/android) that need no Android, on a desktop system with Qt's offscreen screen:
// the names (androidConfig_qt), the UI size's file, the programs out of the APK (with a folder
// standing in for the APK's), the desktop that frames the program's windows, the pointer the touch
// screen moves, the zoom, the middle button's sector, the two 3dr, the picture.
// Not here, because they call Android through JNI: the console, the exit reasons, the start-up.
// A program of its own (CMakeLists.txt says why).
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/android/androidConfig_qt.h>
#include <cowkit_originals/android/androidDesktop_qt.h>
#include <cowkit_originals/android/androidInput_qt.h>
#include <cowkit_originals/android/androidInputAndroidMiddleButton3dr_qt.h>
#include <cowkit_originals/android/androidInputAndroidZoom3dr_qt.h>
#include <cowkit_originals/android/androidMiddleButton_qt.h>
#include <cowkit_originals/android/androidTools_qt.h>
#include <cowkit_originals/android/androidUiScale_qt.h>
#include <cowkit_originals/android/androidWallpaper_qt.h>
#include <cowkit_originals/android/androidZoom_qt.h>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QMainWindow>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenuBar>
#include <QPointer>
#include <QPointingDevice>
#include <QScrollArea>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

using namespace cowkit::originals;

class AndroidPartsTest : public QObject {
   Q_OBJECT
public:
   QString soHome_;
private:
   static QMdiSubWindow* pFrameOf( QWidget* pWidget )
   {
      for( QWidget* p = pWidget ? pWidget->parentWidget() : nullptr; p; p = p->parentWidget() )
         if ( QMdiSubWindow* pSub = qobject_cast<QMdiSubWindow*>( p ) ) return pSub;
      return nullptr;
   }
private slots:
   // the names without anything set: the application's name, UiSettings' short name
   void namesWithoutSettings()
   {
      UiSettings::setConfig( UiSettings::Config() );
      setAndroidConfig_qt( AndroidConfig() );
      QCOMPARE( soAndroidProduct_qt(), QStringLiteral( "Cow Kit-Test 2" ) );
      QCOMPARE( soAndroidFilePrefix_qt(), QStringLiteral( "cowkit" ) );   // UiSettings' own
      QCOMPARE( soAndroidSharedFolder_qt(), QStringLiteral( "/storage/emulated/0/Cow Kit-Test 2" ) );
      QCOMPARE( soAndroidVersion_qt(), QStringLiteral( "?" ) );
      QCOMPARE( androidConfig_qt().soWallpaper, QStringLiteral( ":/cowkit/android/wallpaper_qt.png" ) );
      QVERIFY( androidConfig_qt().bAllFilesAccess );
   }
   // with Consed's values the names are the ones the Android line of Consed had
   void namesAsInConsed()
   {
      UiSettings::Config c;
      c.format = QSettings::IniFormat;
      c.soOrganization = QStringLiteral( "Consed" );
      c.soApplication = QStringLiteral( "QtPort" );
      c.soProductName = QStringLiteral( "Consed" );
      c.abLogPrefix = "consed";
      c.soVersion = QStringLiteral( "29.3.0.28" );
      UiSettings::setConfig( c );
      UiSettings::settings().clear();
      AndroidConfig a;
      a.soStartFolderKey = QStringLiteral( "lastAceDir" );
      a.aToolNames = QStringList { QStringLiteral( "phred" ), QStringLiteral( "phd2fasta" ), QStringLiteral( "phrap" ),
                                   QStringLiteral( "cross_match" ), QStringLiteral( "swat" ) };
      setAndroidConfig_qt( a );
      QCOMPARE( soAndroidProduct_qt(), QStringLiteral( "Consed" ) );
      QCOMPARE( soAndroidFilePrefix_qt(), QStringLiteral( "consed" ) );
      QCOMPARE( soAndroidSharedFolder_qt(), QStringLiteral( "/storage/emulated/0/Consed" ) );
      QCOMPARE( soAndroidVersion_qt(), QStringLiteral( "29.3.0.28" ) );
      QCOMPARE( aAndroidToolNames_qt().size(), 5 );
      QCOMPARE( aAndroidToolNames_qt().at( 3 ), QStringLiteral( "cross_match" ) );
      QCOMPARE( QString::fromStdString( soAndroidUiScaleFile_qt() ), soHome_ + QStringLiteral( "/.consed_ui_scale_qt" ) );
      a.soSharedFolder = QStringLiteral( "/sdcard/Elsewhere" );
      setAndroidConfig_qt( a );
      QCOMPARE( soAndroidSharedFolder_qt(), QStringLiteral( "/sdcard/Elsewhere" ) );
      a.soSharedFolder.clear();
      setAndroidConfig_qt( a );
   }
   // the UI size: 200% when none is kept; kept in the file; only the sizes of the menu
   void uiScaleFile()
   {
      QFile::remove( QString::fromStdString( soAndroidUiScaleFile_qt() ) );
      QCOMPARE( nAndroidUiScalePercent_qt(), 200 );
      QVERIFY( bAndroidSetUiScalePercent_qt( 150 ) );
      QCOMPARE( nAndroidUiScalePercent_qt(), 150 );
      QFile file( QString::fromStdString( soAndroidUiScaleFile_qt() ) );
      QVERIFY( file.open( QIODevice::ReadOnly ) );
      QCOMPARE( file.readAll().trimmed(), QByteArray( "150" ) );
      file.close();
      QVERIFY( bAndroidSetUiScalePercent_qt( 100 ) );   // the rest of the test at one pixel a pixel
      QCOMPARE( nAndroidUiScalePercent_qt(), 100 );
   }
   // the programs out of the APK: a folder stands in for the APK's native-library folder
   void toolsSetUp()
   {
      const QString soLib = soHome_ + QStringLiteral( "/nativelib" );
      QVERIFY( QDir().mkpath( soLib ) );
      for( const char* szTool : { "phred", "phrap" } ) {
         QFile file( soLib + QStringLiteral( "/lib" ) + QLatin1String( szTool ) + QStringLiteral( ".so" ) );
         QVERIFY( file.open( QIODevice::WriteOnly ) );
         file.write( QByteArray( "#!/bin/sh\necho this is " ) + szTool + "\n" );
         file.close();
         QVERIFY( file.setPermissions( QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner ) );
      }
      const QString soAsset = soHome_ + QStringLiteral( "/apk_phredpar.dat" );
      { QFile file( soAsset ); QVERIFY( file.open( QIODevice::WriteOnly ) ); file.write( "parameters\n" ); }
      qunsetenv( "PHRED_PARAMETER_FILE" );
      QList<AndroidConfig::ToolFile> aFiles;
      aFiles << AndroidConfig::ToolFile { soAsset, QStringLiteral( "phredpar.dat" ), "PHRED_PARAMETER_FILE" };
      aFiles << AndroidConfig::ToolFile { soHome_ + QStringLiteral( "/missing.dat" ), QStringLiteral( "missing.dat" ), QByteArray() };
      const QStringList aReport = aAndroidToolsSetUp_qt( soLib, soHome_, aFiles, true );
      const QString soAll = aReport.join( QLatin1Char( '\n' ) );
      // links for the two that are there; the three that are not are said so
      QVERIFY2( QFileInfo( soHome_ + QStringLiteral( "/bin/phred" ) ).isSymLink(), qPrintable( soAll ) );
      QCOMPARE( QFileInfo( soHome_ + QStringLiteral( "/bin/phrap" ) ).symLinkTarget(), soLib + QStringLiteral( "/libphrap.so" ) );
      QVERIFY( !QFileInfo::exists( soHome_ + QStringLiteral( "/bin/swat" ) ) );
      QVERIFY2( soAll.contains( QStringLiteral( "swat: libswat.so NOT in the APK" ) ), qPrintable( soAll ) );
      QVERIFY2( soAll.contains( QStringLiteral( "cross_match: libcross_match.so NOT in the APK" ) ), qPrintable( soAll ) );
      // $HOME/bin first on PATH
      QVERIFY( qgetenv( "PATH" ).startsWith( ( soHome_ + QStringLiteral( "/bin" ) ).toLocal8Bit() ) );
      // the file the programs read: at the place Consed's Android line had it, its variable set
      const QString soPar = soHome_ + QStringLiteral( "/consed_tools/phredpar.dat" );
      QVERIFY2( QFile::exists( soPar ), qPrintable( soAll ) );
      QCOMPARE( QString::fromLocal8Bit( qgetenv( "PHRED_PARAMETER_FILE" ) ), soPar );
      QVERIFY2( soAll.contains( QStringLiteral( "phredpar.dat: " ) + soPar ), qPrintable( soAll ) );
      QVERIFY2( soAll.contains( QStringLiteral( "PHRED_PARAMETER_FILE=" ) + soPar ), qPrintable( soAll ) );
      QVERIFY2( soAll.contains( QStringLiteral( "missing.dat: NOT in the APK" ) ), qPrintable( soAll ) );
      // each one run once, through PATH
      QVERIFY2( soAll.contains( QStringLiteral( "run phred: ran, exit 0: \"this is phred\"" ) ), qPrintable( soAll ) );
      QVERIFY2( soAll.contains( QStringLiteral( "run phrap: ran, exit 0: \"this is phrap\"" ) ), qPrintable( soAll ) );
      // a second time: the links stay, a variable already set is kept
      qputenv( "PHRED_PARAMETER_FILE", "/somewhere/else.dat" );
      const QStringList aAgain = aAndroidToolsSetUp_qt( soLib, soHome_, aFiles, false );
      QCOMPARE( qgetenv( "PHRED_PARAMETER_FILE" ), QByteArray( "/somewhere/else.dat" ) );
      QVERIFY( !aAgain.join( QLatin1Char( '\n' ) ).contains( QStringLiteral( "run phred" ) ) );
      QVERIFY( QFileInfo( soHome_ + QStringLiteral( "/bin/phred" ) ).isSymLink() );
   }
   // the desktop: one window, named after the product, in which each window of the program gets a frame
   void desktopFramesWindows()
   {
      QVERIFY( !pAndroidDesktop_qt() );
      androidDesktopStart_qt();
      QVERIFY( pAndroidDesktop_qt() );
      QVERIFY( pAndroidDesktopArea_qt() );
      QVERIFY( pAndroidDesktopScroll_qt() );
      QCOMPARE( pAndroidDesktop_qt()->windowTitle(), QStringLiteral( "Consed" ) );
      QCOMPARE( pAndroidDesktop_qt()->objectName(), QStringLiteral( "cowkitAndroidDesktop_qt" ) );
      QVERIFY( !bAndroidDesktopCandidate_qt( pAndroidDesktop_qt() ) );

      QPointer<QWidget> pWindow = new QWidget();
      pWindow->setWindowTitle( QStringLiteral( "Aligned Reads" ) );
      pWindow->resize( 300, 200 );
      QVERIFY( bAndroidDesktopCandidate_qt( pWindow ) );
      pWindow->show();
      QTRY_VERIFY( pFrameOf( pWindow ) );
      QMdiSubWindow* pFrame = pFrameOf( pWindow );
      QVERIFY( pAndroidDesktopArea_qt()->subWindowList().contains( pFrame ) );
      QCOMPARE( pFrame->windowTitle(), QStringLiteral( "Aligned Reads" ) );
      pWindow->setWindowTitle( QStringLiteral( "Aligned Reads 2" ) );
      QTRY_COMPARE( pFrame->windowTitle(), QStringLiteral( "Aligned Reads 2" ) );
      QPointer<QMdiSubWindow> pFrameKept = pFrame;
      delete pWindow;
      QTRY_VERIFY( !pFrameKept || !pFrameKept->isVisible() );
   }
   // the picture: in CowKit's resources; the wallpaper takes it without a word
   void wallpaper()
   {
      const QImage image( androidConfig_qt().soWallpaper );
      QVERIFY( !image.isNull() );
      QCOMPARE( image.size(), QSize( 1440, 1440 ) );
      androidWallpaperStart_qt();
      androidWallpaperStart_qt();   // a second call does nothing
   }
   // the touch screen's pointer, the zoom, the middle button's sector, and the two 3dr between them
   void inputZoomMiddleButton()
   {
      QMenuBar* pMenus = pAndroidDesktop_qt()->menuBar();
      const int nMenusBefore = pMenus->actions().size();
      androidInputStart_qt( pMenus );
      androidUiScaleMenu_qt( pMenus );
      androidZoomStart_qt( pMenus );
      androidMiddleButtonStart_qt();
      QVERIFY( pMenus->actions().size() >= nMenusBefore + 3 );   // Touch, UI Size, Zoom
      QVERIFY( bAndroidTouchpadMode_qt() );                       // the touchpad is the default
      QVERIFY( pAndroidPointerWidget_qt() );
      QVERIFY( pAndroidJoystickWidget_qt() );
      QVERIFY( pAndroidMiddleSectorWidget_qt() );

      setAndroidPointer_qt( QPoint( 120, 90 ) );
      QCOMPARE( posAndroidPointer_qt(), QPoint( 120, 90 ) );
      setAndroidTouchpadMode_qt( false );
      QVERIFY( !bAndroidTouchpadMode_qt() );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "androidTouchMode" ) ).toString().isEmpty(), false );
      setAndroidTouchpadMode_qt( true );

      // the zoom, and what the input sees of it through the 3dr
      QCOMPARE( dAndroidZoom_qt(), 1.0 );
      QCOMPARE( AndroidInputAndroidZoom3dr::dPixelRatio(), dAndroidPixelRatio_qt() );
      setAndroidZoom_qt( 2.0 );
      QTRY_COMPARE( dAndroidZoom_qt(), 2.0 );
      QCOMPARE( AndroidInputAndroidZoom3dr::dPixelRatio(), dAndroidPixelRatio_qt() );
      setAndroidZoom_qt( 1.0 );
      QTRY_COMPARE( dAndroidZoom_qt(), 1.0 );

      // the same answers through the 3dr as from the parts themselves
      for( const QPointF& pos : { QPointF( 3, 3 ), QPointF( 400, 300 ), QPointF( 5, 595 ), QPointF( 795, 595 ) } ) {
         QCOMPARE( AndroidInputAndroidZoom3dr::bJoystickAt( pos ), bAndroidJoystickAt_qt( pos ) );
         QCOMPARE( AndroidInputAndroidMiddleButton3dr::bMiddleSectorAt( pos ), bAndroidMiddleSectorAt_qt( pos ) );
      }
      AndroidInputAndroidMiddleButton3dr::setMiddleSectorHeld( true );
      AndroidInputAndroidMiddleButton3dr::setMiddleSectorHeld( false );
      AndroidInputAndroidMiddleButton3dr::hapticClick();   // off Android: nothing
   }
};


int main( int argc, char** argv )
{
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QTemporaryDir dirHome;
   qputenv( "HOME", dirHome.path().toLocal8Bit() );
   qputenv( "XDG_CONFIG_HOME", dirHome.path().toLocal8Bit() );
   QSettings::setDefaultFormat( QSettings::IniFormat );
   QSettings::setPath( QSettings::IniFormat, QSettings::UserScope, dirHome.path() );
   QSettings::setPath( QSettings::NativeFormat, QSettings::UserScope, dirHome.path() );
   QApplication app( argc, argv );
   app.setOrganizationName( QStringLiteral( "CowKitTest" ) );
   app.setApplicationName( QStringLiteral( "Cow Kit-Test 2" ) );
   AndroidPartsTest test;
   test.soHome_ = dirHome.path();
   return QTest::qExec( &test, argc, argv );
}

#include "android_parts_test.moc"
