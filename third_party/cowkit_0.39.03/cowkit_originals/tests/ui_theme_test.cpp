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

#include <QApplication>
#include <QMenu>
#include <QObject>
#include <QSettings>
#include <QStyle>
#include <QTest>

using cowkit::originals::UiSettings;
using cowkit::originals::UiTheme;

namespace {
QStringList s_asLog;
void logHandler( QtMsgType, const QMessageLogContext&, const QString& so ) { s_asLog << so; }
}

class UiThemeTest : public QObject {
   Q_OBJECT
   int nAfter_ = 0;
private slots:
   void initTestCase()
   {
      UiSettings::Config c;
      c.format = QSettings::IniFormat;   // never the registry
      c.soOrganization = QStringLiteral( "ThemeTest" );
      c.abEnvPrefix = "CKTEST_";
      c.abLogPrefix = "cktest";
      c.fnAfterStyleChange = [this]() { ++nAfter_; };
      UiSettings::setConfig( c );
      UiSettings::settings().clear();
      qunsetenv( "CKTEST_UI_THEME" );
   }
   void setUpLogsWithPrefix()
   {
      s_asLog.clear();
      QtMessageHandler old = qInstallMessageHandler( logHandler );
      UiTheme::setUpApplicationTheme();
      qInstallMessageHandler( old );
      QCOMPARE( s_asLog.size(), 1 );
      QVERIFY2( s_asLog[0].startsWith( QStringLiteral( "cktest: theme classic (system style " ) ), qPrintable( s_asLog[0] ) );
      QVERIFY( !UiTheme::bIsGlassEnabled() );
      QVERIFY( qApp->styleSheet().isEmpty() );
   }
   // (0.16.15: Qt 5 has no QStyle::name(); its objectName, as UiTheme_qt.cpp reads it)
   static QString soStyleName()
   {
#if QT_VERSION >= QT_VERSION_CHECK( 6, 1, 0 )
      return QApplication::style()->name();
#else
      return QApplication::style()->objectName();
#endif
   }
   void glassOnAndOff()
   {
      const QString soClassic = soStyleName();
      const QPalette paletteClassic = QApplication::palette();
      const int nAfter = nAfter_;
      UiTheme::setGlassEnabled( true );
      // switched after the event loop ran (the menu that was clicked closes first)
      QVERIFY( qApp->styleSheet().isEmpty() );
      QCoreApplication::processEvents();
      QVERIFY( UiTheme::bIsGlassEnabled() );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "uiTheme" ) ).toString(), QStringLiteral( "glass" ) );
      // with a style sheet, Qt wraps the style (QStyleSheetStyle, whose name is empty)
      QCOMPARE( QByteArray( QApplication::style()->metaObject()->className() ), QByteArray( "QStyleSheetStyle" ) );
      QCOMPARE( QApplication::palette().color( QPalette::Window ).rgba(), cowkit::originals::CowcatBlue::rgbPanel );
      QVERIFY( qApp->styleSheet().contains( UiTheme::soGlassMenuStyleSheet() ) );
      QCOMPARE( nAfter_, nAfter + 1 );
      UiTheme::setGlassEnabled( false );
      QCoreApplication::processEvents();
      QVERIFY( !UiTheme::bIsGlassEnabled() );
      QCOMPARE( UiSettings::settings().value( QStringLiteral( "uiTheme" ) ).toString(), QStringLiteral( "classic" ) );
      QCOMPARE( soStyleName(), soClassic );
      QCOMPARE( QApplication::palette(), paletteClassic );
      QVERIFY( qApp->styleSheet().isEmpty() );
      QCOMPARE( nAfter_, nAfter + 2 );
   }
   void environmentWins()
   {
      UiSettings::settings().setValue( QStringLiteral( "uiTheme" ), QStringLiteral( "glass" ) );
      qputenv( "CKTEST_UI_THEME", "Classic " );
      QVERIFY( !UiTheme::bIsGlassEnabled() );
      UiSettings::settings().setValue( QStringLiteral( "uiTheme" ), QStringLiteral( "classic" ) );
      qputenv( "CKTEST_UI_THEME", "glass" );
      QVERIFY( UiTheme::bIsGlassEnabled() );
      qputenv( "CKTEST_UI_THEME", "something" );
      QVERIFY( !UiTheme::bIsGlassEnabled() );   // not known: the setting
      qunsetenv( "CKTEST_UI_THEME" );
   }
   // the style sheet set again (the font changed): the same sheet; nothing with Classic
   void reapply()
   {
      int nAfter = nAfter_;
      UiTheme::reapplyStyleSheet();
      QCOMPARE( nAfter_, nAfter );   // Classic: no sheet, nothing done
      UiTheme::setGlassEnabled( true );
      QCoreApplication::processEvents();
      const QString so = qApp->styleSheet();
      nAfter = nAfter_;
      UiTheme::reapplyStyleSheet();
      QCOMPARE( qApp->styleSheet(), so );
      QCOMPARE( nAfter_, nAfter + 1 );
      UiTheme::setGlassEnabled( false );
      QCoreApplication::processEvents();
   }
   // menus made see-through when they are made (Polish), for the rounded corners
   void menuSeeThrough()
   {
      QMenu menu;
      menu.ensurePolished();
      QVERIFY( menu.testAttribute( Qt::WA_TranslucentBackground ) );
   }
};

int runUiThemeTest( int argc, char** argv )
{
   UiThemeTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "ui_theme_test.moc"
