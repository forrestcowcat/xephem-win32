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

#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>

#include <QApplication>
#include <QObject>
#include <QSettings>
#include <QSurfaceFormat>
#include <QTest>
#include <QWidget>

using cowkit::originals::RhiUiQt;
using cowkit::originals::UiSettings;

class CornerSwitchTest : public QObject {
   Q_OBJECT
private slots:
   void initTestCase()
   {
      UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.soOrganization = QStringLiteral( "CornerTest" );
      c.abEnvPrefix = "CKCORNER_";
      UiSettings::setConfig( c );
      UiSettings::settings().clear();
   }
   void cornerImageSize()
   {
      for ( int nLeg : { 1, 4, 10, 17, 30 } ) {
         const int nUsed = std::max( 4, nLeg );
         const QImage image = RhiUiQt::cornerImage( nLeg, true, Qt::green, 0.0, -1.0, true );
         QCOMPARE( image.width(), nUsed + RhiUiQt::nShadowPad( nUsed ) );
         QCOMPARE( image.height(), image.width() );
      }
      QCOMPARE( RhiUiQt::nShadowPad( 3 ), 4 );
      QCOMPARE( RhiUiQt::nShadowPad( 30 ), 10 );
   }
   // the right angle at the top right (bTopRight) or the bottom left; the far corner empty
   void cornerImageWhere()
   {
      const QImage imageTr = RhiUiQt::cornerImage( 20, true, QColor( 50, 190, 90 ), 0.0, -1.0, false );
      QVERIFY( qAlpha( imageTr.pixel( imageTr.width() - 2, 1 ) ) > 200 );
      QCOMPARE( qAlpha( imageTr.pixel( 0, imageTr.height() - 1 ) ), 0 );
      const QImage imageBl = RhiUiQt::cornerImage( 20, false, QColor( 50, 190, 90 ), 0.0, -1.0, false );
      QVERIFY( qAlpha( imageBl.pixel( 1, imageBl.height() - 2 ) ) > 200 );
      QCOMPARE( qAlpha( imageBl.pixel( imageBl.width() - 1, 0 ) ), 0 );
      // the hover lightens; the shadow adds pixels
      const QImage imageHover = RhiUiQt::cornerImage( 20, true, QColor( 50, 190, 90 ), 1.0, -1.0, false );
      QVERIFY( imageHover != imageTr );
      const QImage imageShadow = RhiUiQt::cornerImage( 20, true, QColor( 50, 190, 90 ), 0.0, -1.0, true );
      QVERIFY( imageShadow != imageTr );
   }
   void inCorner()
   {
      const QPointF corner( 100, 0 );   // top right
      QVERIFY( RhiUiQt::bInCorner( QPointF( 99, 1 ), corner, 10, true ) );
      QVERIFY( RhiUiQt::bInCorner( QPointF( 95, 6 ), corner, 10, true ) );     // 5 + 6 <= 12
      QVERIFY( !RhiUiQt::bInCorner( QPointF( 92, 6 ), corner, 10, true ) );    // 8 + 6 > 12
      QVERIFY( !RhiUiQt::bInCorner( QPointF( 102, 1 ), corner, 10, true ) );   // outside the leg
      const QPointF cornerBl( 0, 100 );
      QVERIFY( RhiUiQt::bInCorner( QPointF( 1, 99 ), cornerBl, 10, false ) );
      QVERIFY( !RhiUiQt::bInCorner( QPointF( 5, 95 ), cornerBl, 10, true ) );   // the other corner's way
      QVERIFY( RhiUiQt::bInCorner( QPointF( 5, 95 ), cornerBl, 10, false ) );
      QVERIFY( RhiUiQt::bInCorner( QPointF( -1, 101 ), cornerBl, 10, false ) );   // 1 pixel of slack
      QVERIFY( !RhiUiQt::bInCorner( QPointF( -2, 99 ), cornerBl, 10, false ) );
   }
   void easeAndMix()
   {
      QCOMPARE( RhiUiQt::dEase( -5, 100 ), 0.0 );
      QCOMPARE( RhiUiQt::dEase( 50, 100 ), 0.5 );
      QCOMPARE( RhiUiQt::dEase( 500, 100 ), 1.0 );
      QCOMPARE( RhiUiQt::dEase( 1, 0 ), 1.0 );
      QCOMPARE( RhiUiQt::mix( Qt::black, Qt::white, 2.0 ), QColor( Qt::white ) );
      QCOMPARE( RhiUiQt::mix( Qt::black, Qt::white, -1.0 ), QColor( Qt::black ) );
      QCOMPARE( RhiUiQt::mix( QColor( 0, 0, 0 ), QColor( 200, 100, 50 ), 0.5 ), QColor( 100, 50, 25 ) );
   }
   void shadowsKept()
   {
      QVERIFY( RhiUiQt::bShadows() );   // the default
      const int nGeneration = RhiUiQt::nGeneration();
      RhiUiQt::setShadows( false );
      QVERIFY( !RhiUiQt::bShadows() );
      QVERIFY( RhiUiQt::nGeneration() != nGeneration );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "rhiCornerShadows" ) ).toBool(), false );
      RhiUiQt::setShadows( true );
   }
   void backendKept()
   {
      QCOMPARE( RhiUiQt::soSavedBackend(), QString() );
      RhiUiQt::setSavedBackend( QStringLiteral( "D3D12" ) );
      QCOMPARE( RhiUiQt::soSavedBackend(), QStringLiteral( "d3d12" ) );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "rhiBackend" ) ).toString(), QStringLiteral( "D3D12" ) );
      RhiUiQt::setSavedBackend( QString() );
   }
   // the environment (with this program's prefix) wins over the setting
   void antiAliasing()
   {
      UiSettings::settings().setValue( QStringLiteral( "rhiAntiAliasing" ), QStringLiteral( "msaa" ) );
      qputenv( "CKCORNER_RHI_AA", "FXAA" );
      QVERIFY( RhiUiQt::bAntiAliasingFromEnv() );
      QCOMPARE( RhiUiQt::eAntiAliasing(), RhiUiQt::aaFxaa_qt );
      qunsetenv( "CKCORNER_RHI_AA" );
      QVERIFY( !RhiUiQt::bAntiAliasingFromEnv() );
      RhiUiQt::setAntiAliasing( RhiUiQt::aaMsaa_qt );
      QCOMPARE( RhiUiQt::eAntiAliasing(), RhiUiQt::aaMsaa_qt );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "rhiAntiAliasing" ) ).toString(), QStringLiteral( "msaa" ) );
   }
   void vsync()
   {
      RhiUiQt::setVsyncSaved( true );
      qputenv( "CKCORNER_RHI_VSYNC", "off" );
      QVERIFY( !RhiUiQt::bVsync() );   // this start: the environment
      QVERIFY( RhiUiQt::bVsyncSaved() );
      QCOMPARE( QSurfaceFormat::defaultFormat().swapInterval(), 0 );
      qunsetenv( "CKCORNER_RHI_VSYNC" );
      RhiUiQt::setVsyncSaved( false );
      QVERIFY( !RhiUiQt::bVsyncSaved() );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "rhiVsync" ) ).toBool(), false );
   }
   void hdrNoticeColors()
   {
      QCOMPARE( RhiUiQt::colorHdrOff().isValid(), true );
      QWidget widget;
      widget.resize( 200, 100 );
      widget.show();
      cowkit::originals::HdrNoticeQt::showAt( QPoint( 50, 50 ), QStringLiteral( "HDR Unavailable" ),
                                   QStringLiteral( "A sentence or two." ), &widget );
      QTest::qWait( 400 );   // fades in
      bool bShown = false;
      for ( QWidget* p : QApplication::topLevelWidgets() )
         if ( p != &widget && p->isVisible() ) bShown = true;
      QVERIFY( bShown );
   }
};

int runCornerSwitchTest( int argc, char** argv )
{
   CornerSwitchTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "corner_switch_test.moc"
