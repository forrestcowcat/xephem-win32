/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// nestopia_parts_test.cpp -- CowKit 0.37.35.55.03 (requested by Forrest Cowcat): the parts that came from Nestopia Qt
// 1.540.102 -- OnsetBeatDetector, DjDeckMidi, RhiHdrBrightnessQt, RhiShaderCacheQt (with COWKIT_ORIGINALS_RHI), and
// PerfFloatWindowQt's bImageInScreenPixels (Qt 6). Nestopia's own tests (T146, T240-T246, the HDR brightness, the
// shader cache) still run the same code through Nestopia.

#include <QtGlobal>
#include <cowkit_originals/audio/OnsetBeatDetector.h>
#include <cowkit_originals/midi/DjDeckMidi.h>
#include <cowkit_originals/rhi/rhiHdrBrightness_qt.h>
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>
#endif
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
#include <cowkit_originals/rhi/rhiPerfOverlay_qt.h>   // 0.37.35.55.04
#include <cowkit_originals/rhi/rhiHdr_qt.h>
#include <QWidget>
#endif
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/settings/PortableSettings_qt.h>   // 0.37.35.55.05
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
#include <cowkit_originals/rhi/rhiSwitchReveal_qt.h>
#include <cowkit_originals/dj/CdjTempoPanel_qt.h>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#endif
#include <QThread>
#include <cowkit_originals/theme/UiTheme_qt.h>
#include <QPainter>
#include <QSettings>
#include <QTemporaryDir>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <deque>
#ifdef COWKIT_ORIGINALS_RHI
#include <cowkit_originals/rhi/rhiShaderCache_qt.h>
#include <rhi/qrhi.h>
#endif

#include <QImage>
#include <QObject>
#include <QTest>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using cowkit::originals::DjDeckMidi;
using cowkit::originals::OnsetBeatDetector;
using cowkit::originals::RhiHdrBrightnessQt;

class NestopiaPartsTest : public QObject {
   Q_OBJECT
private slots:
   // a hit every 24 frames: a beat of 24; nothing before 6 s; every 28 with a weaker hit between and noise: 28, not 14
   void beatDetector()
   {
      OnsetBeatDetector detector;
      for ( unsigned i = 0; i < 720; ++i ) detector.add( ( i % 24 ) < 3 ? 2000.0 * ( 3 - i % 24 ) : 10.0 );
      QVERIFY2( std::abs( detector.framesPerBeat() - 24 ) < 0.3, qPrintable( QString::number( detector.framesPerBeat() ) ) );

      detector.reset();
      detector.add( 5 );
      QCOMPARE( detector.framesPerBeat(), 0.0 );

      unsigned nSeed = 12345;
      for ( unsigned i = 0; i < 720; ++i ) {
         nSeed = nSeed * 1103515245U + 12345U;
         const double dNoise = double( ( nSeed >> 16 ) & 0xFF );
         detector.add( ( ( i % 28 ) == 0 ? 3000.0 : ( i % 14 ) == 0 ? 1500.0 : 200.0 ) + dNoise );
      }
      QVERIFY2( std::abs( detector.framesPerBeat() - 28 ) < 0.5, qPrintable( QString::number( detector.framesPerBeat() ) ) );
   }
   // other numbers: a beat of 10 frames found with a range of 8 to 12, not with the defaults' 20 to 46 (it is its double then)
   void beatDetectorParams()
   {
      OnsetBeatDetector::Params p;
      p.nHistory = 240; p.nMinLag = 8; p.nMaxLag = 12; p.nEvery = 10; p.nMinData = 120;
      OnsetBeatDetector detector( p );
      for ( unsigned i = 0; i < 240; ++i ) detector.add( ( i % 10 ) == 0 ? 3000.0 : 10.0 );
      QVERIFY2( std::abs( detector.framesPerBeat() - 10 ) < 0.3, qPrintable( QString::number( detector.framesPerBeat() ) ) );
   }
   void djDeckMidi()
   {
      DjDeckMidi::Translator t;
      const auto feed = [&t]( unsigned char a, unsigned char b, unsigned char c ) {
         const unsigned char aBytes[3] = { a, b, c };
         return t.Translate( aBytes, 3 );
      };
      QCOMPARE( int( feed( 0xB0, 0x00, 0x40 ).kind ), int( DjDeckMidi::ACTION_NONE ) );
      const DjDeckMidi::Action middle = feed( 0xB0, 0x20, 0x00 );
      QCOMPARE( int( middle.kind ), int( DjDeckMidi::ACTION_TEMPO ) );
      QCOMPARE( middle.position, 0.0 );
      feed( 0xB0, 0x00, 0x7F );
      QVERIFY( std::abs( feed( 0xB0, 0x20, 0x7F ).position - 1.0 ) < 1e-9 );
      t.SetInverted( true );
      feed( 0xB0, 0x00, 0x7F );
      QVERIFY( std::abs( feed( 0xB0, 0x20, 0x7F ).position + 1.0 ) < 1e-9 );
      t.SetInverted( false );
      QCOMPARE( int( feed( 0x90, 0x0B, 0x7F ).kind ), int( DjDeckMidi::ACTION_PLAY ) );
      QCOMPARE( int( feed( 0x91, 0x0B, 0x7F ).kind ), int( DjDeckMidi::ACTION_NONE ) );   // the right deck: not taken
      t.SetDeck( DjDeckMidi::DECK_BOTH );
      QCOMPARE( int( feed( 0x91, 0x0B, 0x7F ).kind ), int( DjDeckMidi::ACTION_PLAY ) );
      const DjDeckMidi::Action pad = feed( 0x98, 0x02, 0x7F );   // deck 1's pads with SHIFT, pad 3
      QCOMPARE( int( pad.kind ), int( DjDeckMidi::ACTION_SAVE_SLOT ) );
      QCOMPARE( pad.value, 3 );
      const DjDeckMidi::Action jog = feed( 0xB1, 0x22, 0x3E );
      QCOMPARE( int( jog.kind ), int( DjDeckMidi::ACTION_JOG ) );
      QCOMPARE( jog.value, -2 );
      QCOMPARE( int( feed( 0x80, 0x36, 0x00 ).kind ), int( DjDeckMidi::ACTION_JOG_RELEASE ) );
      QCOMPARE( int( feed( 0x90, 0x0B, 0x00 ).kind ), int( DjDeckMidi::ACTION_NONE ) );   // let go
   }
   // the brightness kept twice: HDR on puts the HDR one in (the store's), off the HDR-off one back
   void hdrBrightness()
   {
      int nStored = 40, nNow = 13;
      std::vector<std::string> aLog;
      RhiHdrBrightnessQt::reset();
      RhiHdrBrightnessQt::setStore( [&] { return nStored; }, [&]( int n ) { nStored = n; },
                                    [&]( const std::string& s ) { aLog.push_back( s ); } );
      int nOwner = 0;
      RhiHdrBrightnessQt::attach( &nOwner, [&] { return nNow; }, [&]( int n ) { nNow = n; } );
      QCOMPARE( RhiHdrBrightnessQt::nForConfiguration(), 13 );
      RhiHdrBrightnessQt::changed( true );
      QCOMPARE( nNow, 40 );
      QVERIFY( RhiHdrBrightnessQt::bHdr() );
      nNow = -6;                                              // the slider moved, HDR on
      QCOMPARE( RhiHdrBrightnessQt::nForConfiguration(), 13 );  // the HDR-off one for the configuration
      QCOMPARE( nStored, -6 );                                 // the HDR one kept
      RhiHdrBrightnessQt::changed( true );                     // the same: nothing
      QCOMPARE( int( aLog.size() ), 1 );
      RhiHdrBrightnessQt::changed( false );
      QCOMPARE( nNow, 13 );
      QCOMPARE( aLog.back(), std::string( "HDR: brightness for HDR off: 13" ) );
      int nOther = 0;
      RhiHdrBrightnessQt::detach( &nOther );                   // another owner: nothing
      RhiHdrBrightnessQt::changed( true );
      QCOMPARE( nNow, -6 );
      RhiHdrBrightnessQt::detach( &nOwner );
      RhiHdrBrightnessQt::changed( false );                    // detached: only the state
      QCOMPARE( nNow, -6 );
      RhiHdrBrightnessQt::reset();
      RhiHdrBrightnessQt::setStore( nullptr, nullptr );
   }
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // the floating display: an image in screen pixels shown at its size over the device pixel ratio (1 here: the same)
   void floatWindowScreenPixels()
   {
      for ( bool bScreen : { false, true } ) {
         cowkit::originals::PerfFloatWindowQt window( nullptr );
         window.bImageInScreenPixels = bScreen;
         window.fnImage = [] { QImage image( 200, 60, QImage::Format_ARGB32_Premultiplied ); image.fill( Qt::black ); return image; };
         window.refresh();
         const double dRatio = window.devicePixelRatioF();
         const int nWidth = bScreen ? int( std::lround( 200 / dRatio ) ) : 200;
         QVERIFY2( window.width() > nWidth && window.width() < nWidth + 40, qPrintable( QString::number( window.width() ) ) );
      }
   }
#endif
   // 0.37.35.55.04: the program's own QSettings and log (UiSettings' fnSettings, fnLog); afterwards as before
   void uiSettingsProgramOwn()
   {
      using cowkit::originals::UiSettings;
      const UiSettings::Config configBefore = UiSettings::config();
      QTemporaryDir dir;
      QSettings own( dir.filePath( QStringLiteral( "own.ini" ) ), QSettings::IniFormat );
      QStringList aLines;
      UiSettings::Config c = configBefore;
      c.fnSettings = [&own]() -> QSettings& { return own; };
      c.fnLog = [&aLines]( const QString& so ) { aLines << so; };
      c.abEnvPrefix = "CKNPT_";
      UiSettings::setConfig( c );
      QVERIFY( &UiSettings::settings() == &own );
      cowkit::originals::UiTheme::setGlassEnabled( false );
      QCOMPARE( own.value( QStringLiteral( "uiTheme" ) ).toString(), QStringLiteral( "classic" ) );
      UiSettings::log( QStringLiteral( "a line" ) );
      QCOMPARE( aLines.value( 0 ), QStringLiteral( "a line" ) );
      UiSettings::setConfig( configBefore );
      QVERIFY( &UiSettings::settings() != &own );
   }
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // 0.37.35.55.04, from Nestopia Qt: SSAA, the switches' setting, the glass panel
   void rhiUiFromNestopia()
   {
      using cowkit::originals::RhiUiQt;
      QCOMPARE( RhiUiQt::nSsaaGrid( RhiUiQt::aaSsaa9_qt ), 3 );
      QCOMPARE( RhiUiQt::nSsaaGrid( RhiUiQt::aaMsaa_qt ), 1 );
      QCOMPARE( int( RhiUiQt::eSsaa( 4 ) ), int( RhiUiQt::aaSsaa16_qt ) );
      QCOMPARE( int( RhiUiQt::eSsaa( 7 ) ), int( RhiUiQt::aaOff_qt ) );
      const RhiUiQt::AntiAliasingQt eBefore = RhiUiQt::eAntiAliasing();
      RhiUiQt::setAntiAliasing( RhiUiQt::aaSsaa4_qt );
      QCOMPARE( cowkit::originals::UiSettings::settings().value( QStringLiteral( "rhiAntiAliasing" ) ).toString(), QStringLiteral( "ssaa4" ) );
      QCOMPARE( int( RhiUiQt::eAntiAliasing() ), int( RhiUiQt::aaSsaa4_qt ) );
      RhiUiQt::setAntiAliasing( eBefore );
      const int nGeneration = RhiUiQt::nGeneration();
      RhiUiQt::setSwitchesAlways( true );
      QVERIFY( RhiUiQt::bSwitchesAlways() );
      QVERIFY( RhiUiQt::nGeneration() != nGeneration );
      RhiUiQt::setSwitchesAlways( false );
      QVERIFY( !RhiUiQt::bSwitchesAlways() );
      QCOMPARE( cowkit::originals::UiSettings::settings().value( QStringLiteral( "rhiSwitches" ) ).toString(), QStringLiteral( "hover" ) );
      QImage image( 100, 60, QImage::Format_ARGB32_Premultiplied );
      image.fill( Qt::transparent );
      {
         QPainter painter( &image );
         RhiUiQt::paintGlass( painter, QRectF( 1.5, 1.5, 97, 57 ) );
      }
      QVERIFY( qAlpha( image.pixel( 50, 30 ) ) > 200 );   // the glass
      QCOMPARE( qAlpha( image.pixel( 0, 0 ) ), 0 );         // outside the rounded corner
   }
   // 0.37.35.55.04, from Nestopia Qt 1.540.67: 60.1 frames a second is 60, not 61
   void perfFramesPerSecond()
   {
      using cowkit::originals::PerfOverlayQt;
      std::deque<qint64> aTimes;
      for ( int n = 0; n < 200; ++n ) aTimes.push_back( qint64( n * 1e9 / 60.0988 ) );
      QCOMPARE( PerfOverlayQt::nFramesPerSecond( aTimes, aTimes.back() ), 60 );
      QCOMPARE( PerfOverlayQt::nFramesPerSecond( std::deque<qint64>(), 5000000000LL ), 0 );
      QCOMPARE( PerfOverlayQt::nFramesPerSecond( aTimes, aTimes.back() + 3000000000LL ), 0 );   // stopped
   }
   // 0.37.35.55.04, from Nestopia Qt: no HDR; the triangle shown in part, not at all, hovered and not (the same
   // picture again: the hover bug), at once
   void perfOverlayFromNestopia()
   {
      using cowkit::originals::PerfOverlayQt;
      PerfOverlayQt perf;
      perf.setApiName( QStringLiteral( "OpenGL" ) );
      perf.setNoHdr();
      perf.setHdr( true );   // (nothing: no HDR)
      perf.frame();
      bool bChanged = false;
      perf.image( bChanged );
      QVERIFY( perf.soText().startsWith( QLatin1String( "OpenGL  \n" ) ) );
      perf.setModeNow( PerfOverlayQt::modeHidden_qt );
      QCOMPARE( int( perf.mode() ), int( PerfOverlayQt::modeHidden_qt ) );
      QVERIFY( !perf.bAnimatingMode() );
      const QImage imagePlain = perf.image( bChanged );
      QVERIFY( perf.bSetTriangleHover( true ) );
      QVERIFY( perf.bSetTriangleHover( false ) );
      QCOMPARE( perf.image( bChanged ), imagePlain );   // was: a triangle drawn over the triangle
      QVERIFY( perf.bSetTriangleReveal( 0.0 ) );
      const QImage imageNone = perf.image( bChanged );
      const QPoint point = perf.pointTriangle() - perf.pointTriangleCorner() + QPoint( imageNone.width(), 0 );
      QCOMPARE( qAlpha( imageNone.pixel( point ) ), 0 );   // hidden and no triangle: clear
      QVERIFY( qAlpha( imagePlain.pixel( point ) ) > 0 );
      QVERIFY( !perf.bSetTriangleReveal( 0.0 ) );
      QVERIFY( !perf.bNarrow() );
   }
   // 0.37.35.55.04, from Nestopia Qt: decided once, its words, reset; the picture's peak
   void hdrDecisionFromNestopia()
   {
      using cowkit::originals::RhiHdrQt;
      using cowkit::originals::UiSettings;
      const UiSettings::Config configBefore = UiSettings::config();
      UiSettings::Config c = configBefore;
      c.abEnvPrefix = "CKNPT_";
      c.soProductName = QStringLiteral( "Testopia" );
      UiSettings::setConfig( c );
      QString soTitle, soText;
      RhiHdrQt::reset();
      qputenv( "CKNPT_RHI_HDR", "off" );
      RhiHdrQt::decide( true );
      RhiHdrQt::whyNoHdr( RhiHdrQt::bHdrAllowed(), false, soTitle, soText );
      QVERIFY2( soText.contains( QLatin1String( "Testopia (CKNPT_RHI_HDR=off)" ) ), qPrintable( soText ) );
      QVERIFY( RhiHdrQt::soDecision().startsWith( QLatin1String( "off (CKNPT_RHI_HDR=off)" ) ) );
      qputenv( "CKNPT_RHI_HDR", "on" );
      RhiHdrQt::decide( true );   // once: nothing changes
      QVERIFY( !RhiHdrQt::bHdrAllowed() );
      RhiHdrQt::reset();
      QVERIFY( RhiHdrQt::soDecision().isEmpty() );
      RhiHdrQt::decide( false );
      QVERIFY( RhiHdrQt::bHdrAllowed() );
      RhiHdrQt::whyNoHdr( true, true, soTitle, soText );
      QCOMPARE( soText, QStringLiteral( "HDR is available here." ) );
      qunsetenv( "CKNPT_RHI_HDR" );
      RhiHdrQt::reset();
      UiSettings::setConfig( configBefore );
      QCOMPARE( RhiHdrQt::fPicturePeak( 1.0f, 12.0f ), 2.0f );
      QCOMPARE( RhiHdrQt::fPicturePeak( 1.0f, 0.5f ), 1.0f );
      QCOMPARE( RhiHdrQt::fPicturePeak( 1.0f, 1.5f ), 1.5f );
   }
   // 0.37.35.55.04, from Nestopia Qt (the tests): the notice showing, its words; the floating window's triangle
   void noticeAndFloatFromNestopia()
   {
      using cowkit::originals::HdrNoticeQt;
      HdrNoticeQt::showAt( QPoint( 100, 100 ), QStringLiteral( "HDR Unavailable" ), QStringLiteral( "why" ), nullptr );
      QVERIFY( HdrNoticeQt::current() );
      QCOMPARE( HdrNoticeQt::current()->soTitle(), QStringLiteral( "HDR Unavailable" ) );
      QCOMPARE( HdrNoticeQt::current()->soText(), QStringLiteral( "why" ) );
      HdrNoticeQt::current()->close();
      cowkit::originals::PerfFloatWindowQt window( nullptr );
      window.refresh();
      QVERIFY( window.rect().contains( window.pointTriangle() ) );
   }
#endif
   // 0.37.35.55.05, from Nestopia Qt: the folder (the variable wins), the file; not Windows (or the folder moved): an INI there
   void portableSettings()
   {
      using cowkit::originals::PortableSettingsQt;
      QTemporaryDir dir;
      PortableSettingsQt::Config c;
      c.soFileName = QStringLiteral( "port.ini" );
      c.abFolderEnv = "CKPORT_CONFIG_DIR";
      c.soRegistryKey = QStringLiteral( "HKEY_CURRENT_USER\\Software\\CowKit\\PortableTest" );
      PortableSettingsQt::setConfig( c );
      qunsetenv( "CKPORT_CONFIG_DIR" );
      QVERIFY( !PortableSettingsQt::bFolderMoved() );
      QCOMPARE( PortableSettingsQt::soFolder(), QCoreApplication::applicationDirPath() );
      qputenv( "CKPORT_CONFIG_DIR", QFile::encodeName( dir.path() + QStringLiteral( "/sub/.." ) ) );
      QVERIFY( PortableSettingsQt::bFolderMoved() );
      QCOMPARE( PortableSettingsQt::soFolder(), QDir::cleanPath( dir.path() ) );
      QCOMPARE( PortableSettingsQt::soFile(), QDir::cleanPath( dir.path() ) + QStringLiteral( "/port.ini" ) );
      QSettings& settings = PortableSettingsQt::settings();
      QCOMPARE( settings.fileName(), PortableSettingsQt::soFile() );
      QCOMPARE( &PortableSettingsQt::settings(), &settings );   // made once
      settings.setValue( QStringLiteral( "k" ), 1 );
      settings.sync();
      QVERIFY( QFile::exists( PortableSettingsQt::soFile() ) );
      qunsetenv( "CKPORT_CONFIG_DIR" );
   }
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // 0.37.35.55.05, from Nestopia Qt 1.540.54: near or not, fading, always
   void switchReveal()
   {
      using cowkit::originals::RhiSwitchRevealQt;
      using cowkit::originals::RhiUiQt;
      RhiUiQt::setSwitchesAlways( false );
      RhiSwitchRevealQt reveal( 3 );
      QCOMPARE( reveal.dShown( 1 ), 0.0 );
      QVERIFY( reveal.bSetNear( 1, true ) );
      QVERIFY( !reveal.bSetNear( 1, true ) );
      QVERIFY( reveal.bFading( 1 ) );
      QVERIFY( reveal.dShown( 1 ) < 1.0 );
      QThread::msleep( 200 );
      QCOMPARE( reveal.dShown( 1 ), 1.0 );
      QVERIFY( !reveal.bFading( 1 ) );
      QCOMPARE( reveal.dShown( 0 ), 0.0 );
      QVERIFY( RhiSwitchRevealQt::bNear( QPoint( 30, 30 ), QPoint( 0, 0 ), 10 ) );     // 42 < 48
      QVERIFY( !RhiSwitchRevealQt::bNear( QPoint( 40, 40 ), QPoint( 0, 0 ), 10 ) );    // 57 > 48
      QVERIFY( RhiSwitchRevealQt::bNear( QPoint( 50, 0 ), QPoint( 0, 0 ), 14 ) );      // 4 legs: 56
      RhiUiQt::setSwitchesAlways( true );
      QCOMPARE( reveal.dShown( 0 ), 1.0 );
      RhiUiQt::setSwitchesAlways( false );
   }
   // 0.37.35.55.05, from Nestopia Qt: the CDJ tempo window with a fake program behind it
   void cdjTempoPanel()
   {
      using cowkit::originals::CdjTempoPanelQt;
      double dRatio = 1.0;
      int nRange = 0;
      int nTempoAsked = 12345;
      unsigned nTyped = 0, nSong = 0;
      bool bMaster = true, bClosed = false;
      int nResets = 0, nCycles = 0;
      CdjTempoPanelQt panel( nullptr, QStringLiteral( "CkCdj" ), QStringLiteral( "BPM ADJUST" ) );
      panel.fnSpeedRatio = [&] { return dRatio; };
      panel.fnSongBpm = [] { return 128.0; };
      panel.fnSlowestRatio = [] { return 0.5; };
      panel.fnRange = [&] { return nRange; };
      panel.fnSetRange = [&]( int n ) { nRange = n; };
      panel.fnMasterTempo = [&] { return bMaster; };
      panel.fnSetTempo = [&]( int n ) { nTempoAsked = n; };
      panel.fnSetRatio = [&]( unsigned a, unsigned b ) { nTyped = a; nSong = b; };
      panel.fnTempoReset = [&] { ++nResets; };
      panel.fnCycleRange = [&] { ++nCycles; };
      panel.fnSetMasterTempo = [&]( bool b ) { bMaster = b; };
      panel.fnClosed = [&] { bClosed = true; };
      dRatio = 1.08;   // beyond ±6: the range widens to ±10
      panel.refresh();
      QCOMPARE( nRange, 1 );
      QSlider* pSlider = panel.findChild<QSlider*>( QStringLiteral( "CkCdjSlider" ) );
      QVERIFY( pSlider );
      QCOMPARE( pSlider->maximum(), 1000 );
      QCOMPARE( pSlider->value(), 800 );
      QCOMPARE( panel.findChild<QLabel*>( QStringLiteral( "CkCdjSong" ) )->text(), QStringLiteral( "128.0" ) );
      QCOMPARE( panel.findChild<QLabel*>( QStringLiteral( "CkCdjTempo" ) )->text(), QStringLiteral( "+8.00 %" ) );
      QCOMPARE( panel.findChild<QPushButton*>( QStringLiteral( "CkCdjRange" ) )->text(), QString::fromUtf8( "\u00B110%" ) );
      QVERIFY( panel.findChild<QPushButton*>( QStringLiteral( "CkCdjMasterTempo" ) )->isChecked() );
      pSlider->setValue( 300 );
      QCOMPARE( nTempoAsked, 300 );
      panel.findChild<QPushButton*>( QStringLiteral( "CkCdjDouble" ) )->click();
      QCOMPARE( nRange, int( CdjTempoPanelQt::nRangeWide ) );
      QCOMPARE( nTempoAsked, 10000 );
      panel.findChild<QPushButton*>( QStringLiteral( "CkCdjReset" ) )->click();
      panel.findChild<QPushButton*>( QStringLiteral( "CkCdjRange" ) )->click();
      QCOMPARE( nResets, 1 );
      QCOMPARE( nCycles, 1 );
      panel.findChild<QDoubleSpinBox*>( QStringLiteral( "CkCdjTarget" ) )->setValue( 140.0 );
      QCOMPARE( nTyped, 1400u );
      QCOMPARE( nSong, 1280u );
      panel.findChild<QPushButton*>( QStringLiteral( "CkCdjMasterTempo" ) )->click();
      QVERIFY( !bMaster );
      panel.close();
      QVERIFY( bClosed );
      QCOMPARE( panel.objectName(), QStringLiteral( "CkCdjAdjust" ) );
      QCOMPARE( CdjTempoPanelQt::tempoRange( 3 ).nStep, 50 );
   }
#endif
#ifdef COWKIT_ORIGINALS_RHI
   // the Null backend keeps no cache: no file, nothing read or written
   void shaderCacheNull()
   {
      QRhiNullInitParams params;
      std::unique_ptr<QRhi> rhi( QRhi::create( QRhi::Null, &params ) );
      QVERIFY( rhi );
      QVERIFY( cowkit::originals::RhiShaderCacheQt::path( *rhi, QStringLiteral( "/tmp" ), "Null" ).isEmpty() );
      QCOMPARE( cowkit::originals::RhiShaderCacheQt::load( *rhi, QString() ), qsizetype( 0 ) );
      QVERIFY( cowkit::originals::RhiShaderCacheQt::save( *rhi, QString() ) == cowkit::originals::RhiShaderCacheQt::Saved::nothing );
      int nRun = 0;
      const int nSteps = cowkit::originals::RhiShaderCacheQt::warmUp(
         { { QStringLiteral( "one" ), [&] { ++nRun; } }, { QStringLiteral( "two" ), [&] { ++nRun; } } },
         QStringLiteral( "Test" ), QStringLiteral( "Compiling..." ), QStringLiteral( "Saving..." ) );
      QCOMPARE( nRun, 2 );
      QCOMPARE( nSteps, 3 );
   }
#endif
};

int runNestopiaPartsTest( int argc, char** argv )
{
   NestopiaPartsTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "nestopia_parts_test.moc"
