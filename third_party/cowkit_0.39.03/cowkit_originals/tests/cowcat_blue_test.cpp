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

#include <cowkit_originals/theme/CowcatBlue_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>

#include <QApplication>
#include <QSettings>
#include <QObject>
#include <QTest>

namespace CB = cowkit::originals::CowcatBlue;

// Cowcat Blue and the colors Glass (UiTheme_qt.cpp) and the triangles
// (rhiCornerSwitch_qt.h) keep themselves: the shared ones are the same
class CowcatBlueTest : public QObject {
   Q_OBJECT
private slots:
   void glassPalette()
   {
      cowkit::originals::UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.soOrganization = QStringLiteral( "CowcatBlueTest" );
      cowkit::originals::UiSettings::setConfig( c );
      cowkit::originals::UiSettings::settings().clear();
      cowkit::originals::UiTheme::setGlassEnabled( true );
      QCoreApplication::processEvents();
      const QPalette p = QApplication::palette();
      QCOMPARE( p.color( QPalette::Window ).rgba(), CB::rgbPanel );
      QCOMPARE( p.color( QPalette::Base ).rgba(), CB::rgbDeepest );
      QCOMPARE( p.color( QPalette::Text ).rgba(), CB::rgbText );
      QCOMPARE( p.color( QPalette::WindowText ).rgba(), CB::rgbText );
      QCOMPARE( p.color( QPalette::Link ).rgba(), CB::rgbGlow );
      const QString soSheet = qApp->styleSheet().toLower();
      QVERIFY( soSheet.contains( QStringLiteral( "#334055" ) ) );                // rgbHover
      QVERIFY( soSheet.contains( QStringLiteral( "#2b3443" ) ) );                // rgbHoverLow
      QVERIFY( soSheet.contains( QStringLiteral( "rgba(70, 160, 255" ) ) );     // rgbPressed
      QVERIFY( soSheet.contains( QStringLiteral( "#e6edf5" ) ) );                // rgbText
      cowkit::originals::UiTheme::setGlassEnabled( false );
      QCoreApplication::processEvents();
   }
   void triangles()
   {
      QCOMPARE( cowkit::originals::RhiUiQt::colorHdrOn().rgba(), CB::rgbHdrOn );
      QCOMPARE( cowkit::originals::RhiUiQt::colorPerfFloating().rgba(), CB::rgbHdrOn );
      QCOMPARE( cowkit::originals::RhiUiQt::colorPerfShown().rgba(), CB::rgbPerfShown );
      QCOMPARE( cowkit::originals::RhiUiQt::colorPerfHidden().rgba(), CB::rgbPerfHidden );
   }
   void agreedValues()   // Forrest Cowcat, 2026-11-25
   {
      QCOMPARE( CB::rgbButton, QRgb( 0xFF232B39 ) );
      QCOMPARE( CB::rgbMenuBar, QRgb( 0xFF181E28 ) );
      QCOMPARE( CB::rgbTextDisabled, QRgb( 0xFF68707C ) );
      QCOMPARE( CB::rgbNavy, QRgb( 0xFF304057 ) );
      QCOMPARE( CB::rgbWaveform, QRgb( 0xFF41CD52 ) );
      QCOMPARE( CB::rgbSelected, QRgb( 0xFFFFC400 ) );
   }
};

int runCowcatBlueTest( int argc, char** argv )
{
   CowcatBlueTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "cowcat_blue_test.moc"
