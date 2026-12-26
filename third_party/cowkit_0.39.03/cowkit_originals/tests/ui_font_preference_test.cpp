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
// ui_font_preference_test.cpp -- CowKit 0.16.6: UiFontPreference (Use Modern UI Font)

#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/theme/UiFontPreference_qt.h>

#include <QApplication>
#include <QFontDatabase>
#include <QObject>
#include <QSettings>
#include <QTest>

using cowkit::originals::UiFontPreference;
using cowkit::originals::UiSettings;

class UiFontPreferenceTest : public QObject {
   Q_OBJECT
   QFont fontAppBefore_;
private slots:
   void initTestCase()
   {
      fontAppBefore_ = QApplication::font();
      UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.soOrganization = QStringLiteral( "FontTest" );
      UiSettings::setConfig( c );
      UiSettings::settings().clear();
   }
   void cleanupTestCase()
   {
      UiFontPreference::setOriginalFont( nullptr );
      QApplication::setFont( fontAppBefore_ );
   }
   void modernByDefault()
   {
      QVERIFY( UiFontPreference::bIsModernFontEnabled() );
      QCOMPARE( UiFontPreference::fontForUi(), QFontDatabase::systemFont( QFontDatabase::GeneralFont ) );
   }
   void original()
   {
      UiFontPreference::setModernFontEnabled( false );
      QVERIFY( !UiFontPreference::bIsModernFontEnabled() );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "useModernUiFont" ) ).toBool(), false );
      // no original font set: the fallback, the fixed font bold 13 px
      const QFont fallback = UiFontPreference::fallbackOriginalFont();
      QVERIFY( fallback.bold() );
      QCOMPARE( fallback.pixelSize(), 13 );
      QCOMPARE( fallback.styleHint(), QFont::TypeWriter );
      QCOMPARE( UiFontPreference::fontForUi(), fallback );
      QCOMPARE( QApplication::font(), fallback );   // given to the application at once
      // the program's
      QFont mine( QStringLiteral( "Mine" ) );
      mine.setPixelSize( 17 );
      UiFontPreference::setOriginalFont( [mine]() { return mine; } );
      QCOMPARE( UiFontPreference::fontForUi(), mine );
      UiFontPreference::setUpApplicationFont();
      QCOMPARE( QApplication::font().pixelSize(), 17 );
      UiFontPreference::setModernFontEnabled( true );
      QCOMPARE( QApplication::font(), QFontDatabase::systemFont( QFontDatabase::GeneralFont ) );
      UiFontPreference::setFontForThemeClasses();   // (nothing on the desktop)
      QCOMPARE( QApplication::font(), QFontDatabase::systemFont( QFontDatabase::GeneralFont ) );
   }
};

int runUiFontPreferenceTest( int argc, char** argv )
{
   UiFontPreferenceTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "ui_font_preference_test.moc"
