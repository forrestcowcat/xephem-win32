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

#include <QObject>
#include <QSettings>
#include <QTest>

using cowkit::originals::UiSettings;

class UiSettingsTest : public QObject {
   Q_OBJECT
private slots:
   void defaults()
   {
      UiSettings::setConfig( UiSettings::Config() );   // (only read: nothing written)
      QCOMPARE( UiSettings::config().format, QSettings::NativeFormat );
      QCOMPARE( UiSettings::settings().format(), QSettings::NativeFormat );
      QCOMPARE( UiSettings::envName( "UI_THEME" ), QByteArray( "COWKIT_UI_THEME" ) );
      QCOMPARE( QByteArray( UiSettings::logPrefix() ), QByteArray( "cowkit" ) );
      QCOMPARE( UiSettings::settings().organizationName(), QStringLiteral( "CowKitTest" ) );
      QCOMPARE( UiSettings::settings().applicationName(), QStringLiteral( "cowkit_originals_tests" ) );
      QCOMPARE( UiSettings::productName(), QStringLiteral( "cowkit_originals_tests" ) );
      QCOMPARE( UiSettings::config().soPackagePrefix, QStringLiteral( "cowkit_originals_tests" ) );
      QCOMPARE( UiSettings::colorNoticeTitle(), QColor( 255, 214, 120 ) );
   }
   void consedConfig()
   {
      UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.soOrganization = QStringLiteral( "Consed" );
      c.soApplication = QStringLiteral( "QtPort" );
      c.abEnvPrefix = "CONSED_";
      c.abLogPrefix = "consed";
      c.soProductName = QStringLiteral( "Consed" );
      c.soPackagePrefix = QStringLiteral( "consed_qt6" );
      c.colorNoticeTitle = QColor( 1, 2, 3 );
      UiSettings::setConfig( c );
      QCOMPARE( UiSettings::settings().format(), QSettings::IniFormat );
      QCOMPARE( UiSettings::envName( "RHI_HDR" ), QByteArray( "CONSED_RHI_HDR" ) );
      QCOMPARE( QByteArray( UiSettings::logPrefix() ), QByteArray( "consed" ) );
      QCOMPARE( UiSettings::settings().organizationName(), QStringLiteral( "Consed" ) );
      QCOMPARE( UiSettings::settings().applicationName(), QStringLiteral( "QtPort" ) );
      QCOMPARE( UiSettings::productName(), QStringLiteral( "Consed" ) );
      QCOMPARE( UiSettings::colorNoticeTitle(), QColor( 1, 2, 3 ) );
   }
   // a new configuration makes a new QSettings (another place)
   void configChangesSettings()
   {
      UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.soOrganization = QStringLiteral( "A" );
      UiSettings::setConfig( c );
      UiSettings::settings().setValue( QStringLiteral( "k" ), 1 );
      c.soOrganization = QStringLiteral( "B" );
      UiSettings::setConfig( c );
      QCOMPARE( UiSettings::settings().organizationName(), QStringLiteral( "B" ) );
      QVERIFY( !UiSettings::settings().contains( QStringLiteral( "k" ) ) );
   }
   void afterStyleChange()
   {
      int n = 0;
      UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.fnAfterStyleChange = [&n]() { ++n; };
      UiSettings::setConfig( c );
      UiSettings::afterStyleChange();
      QCOMPARE( n, 1 );
      UiSettings::Config cNone;
      cNone.format = QSettings::IniFormat;
      UiSettings::setConfig( cNone );
      UiSettings::afterStyleChange();   // none: nothing happens
      QCOMPARE( n, 1 );
   }
};

int runUiSettingsTest( int argc, char** argv )
{
   UiSettingsTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "ui_settings_test.moc"
