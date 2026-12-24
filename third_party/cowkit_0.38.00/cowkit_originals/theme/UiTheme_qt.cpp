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
// CowKit 0.3.0: moved from the Consed Qt port (29.2.5.60), where it was the
// port's own code.  The comments still tell of Consed, where it was first
// used: its "CONSED_..." variables, "Consed / QtPort" settings and
// "consed:" log lines are UiSettings' (UiSettings_qt.h) with Consed's
// configuration; with another program's they carry its names.
// UiTheme_qt.cpp -- Qt port only (29.2.5.25): see UiTheme_qt.h
#include <cowkit_originals/theme/UiTheme_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>   // CowKit 0.3.0

#include <QApplication>
#include <QEvent>
#include <QMenu>
#include <QPalette>
#include <QPointer>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QTimer>
#include <QWidget>
#include <QtDebug>
#ifdef COWKIT_ORIGINALS_WIN11
#include <cowkit_originals/window/win11_qt.h>   // [patched] Qt port (29.2.5.51), requested by Forrest Cowcat
#endif

namespace cowkit::originals {

namespace {

bool s_bGlass_qt = false;
bool s_bSetUp_qt = false;
QString s_soClassicStyle_qt;     // the system's style, as Qt chose it
QPalette s_paletteClassic_qt;

// the glass palette: as the performance display's menu (rhiCornerSwitch_qt.cpp)
QPalette glassPalette_qt()
{
   const QColor colorWindow( 22, 27, 36 );
   const QColor colorText( 230, 237, 245 );
   const QColor colorBase( 15, 19, 27 );
   const QColor colorButton( 34, 42, 55 );
   const QColor colorHighlight( 64, 140, 230 );
   const QColor colorDisabledText( 107, 118, 134 );
   QPalette palette;
   palette.setColor( QPalette::Window, colorWindow );
   palette.setColor( QPalette::WindowText, colorText );
   palette.setColor( QPalette::Base, colorBase );
   palette.setColor( QPalette::AlternateBase, QColor( 26, 32, 41 ) );
   palette.setColor( QPalette::ToolTipBase, QColor( 16, 20, 28 ) );
   palette.setColor( QPalette::ToolTipText, colorText );
   palette.setColor( QPalette::PlaceholderText, QColor( 230, 237, 245, 110 ) );
   palette.setColor( QPalette::Text, colorText );
   palette.setColor( QPalette::Button, colorButton );
   palette.setColor( QPalette::ButtonText, colorText );
   palette.setColor( QPalette::BrightText, Qt::white );
   palette.setColor( QPalette::Light, QColor( 58, 69, 86 ) );
   palette.setColor( QPalette::Midlight, QColor( 44, 53, 67 ) );
   palette.setColor( QPalette::Mid, QColor( 28, 35, 46 ) );
   palette.setColor( QPalette::Dark, QColor( 11, 14, 20 ) );
   palette.setColor( QPalette::Shadow, Qt::black );
   palette.setColor( QPalette::Highlight, colorHighlight );
   palette.setColor( QPalette::HighlightedText, Qt::white );
   palette.setColor( QPalette::Link, QColor( 110, 200, 255 ) );
   palette.setColor( QPalette::LinkVisited, QColor( 176, 124, 255 ) );
   for( QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
      palette.setColor( QPalette::Disabled, role, colorDisabledText );
   palette.setColor( QPalette::Disabled, QPalette::Highlight, QColor( 42, 52, 66 ) );
   palette.setColor( QPalette::Disabled, QPalette::Button, QColor( 28, 34, 44 ) );
   return palette;
}

// the style sheet: only widgets that Consed never colors itself (it colors
// text fields, radio boxes, forms and a scroll bar through their palettes;
// a style sheet rule for those would hide those colors)
QString soGlassStyleSheet_qt()
{
   return UiTheme::soGlassMenuStyleSheet() + QStringLiteral(
      "QMenuBar {"
      "  background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1d2430, stop:1 #151a23);"
      "  color: #e6edf5;"
      "  border-bottom: 1px solid rgba(110, 200, 255, 55);"
      "}"
      "QMenuBar::item { background: transparent; padding: 4px 10px; border-radius: 4px; }"
      "QMenuBar::item:disabled { color: rgba(230, 237, 245, 90); }"
      "QMenuBar::item:selected, QMenuBar::item:pressed {"
      "  background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
      "     stop:0 rgba(70, 160, 255, 150), stop:1 rgba(160, 32, 240, 110));"
      "  color: white;"
      "}"
      "QToolTip {"
      "  background-color: rgba(16, 20, 28, 240);"
      "  color: #e6edf5;"
      "  border: 1px solid rgba(110, 200, 255, 140);"
      "  border-radius: 6px;"
      "  padding: 4px 6px;"
      "}"
      "QPushButton {"
      "  color: #e6edf5;"
      "  background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2b3443, stop:1 #1c2330);"
      "  border: 1px solid rgba(110, 200, 255, 75);"
      "  border-radius: 5px;"
      "  padding: 3px 12px;"
      "  min-height: 1.3em;"
      "}"
      "QPushButton:hover {"
      "  background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #334055, stop:1 #222b3a);"
      "  border-color: rgba(110, 200, 255, 170);"
      "}"
      "QPushButton:pressed, QPushButton:checked {"
      "  background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
      "     stop:0 rgba(70, 160, 255, 150), stop:1 rgba(160, 32, 240, 120));"
      "  color: white;"
      "}"
      "QPushButton:default { border-color: rgba(160, 120, 255, 190); }"
      "QPushButton:disabled { color: rgba(230, 237, 245, 90); border-color: rgba(110, 200, 255, 30); }"
      "QProgressBar {"
      "  background-color: #0f131b;"
      "  color: #e6edf5;"
      "  border: 1px solid rgba(110, 200, 255, 90);"
      "  border-radius: 5px;"
      "  text-align: center;"
      "}"
      "QProgressBar::chunk {"
      "  background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #46a0ff, stop:1 #a020f0);"
      "  border-radius: 4px;"
      "}" );
}

// menus and tool tips with rounded corners: windows that can be see-through.
// That is decided when the window is made (measured with Qt 6.12: turning it
// on for a window made before leaves it opaque or blank), so every menu and
// tool tip is made see-through from the start, in either theme (the system's
// styles paint their menus opaque, or see-through themselves: Windows 11's);
// without a drop shadow only in Glass (its square shadow round the rounded
// corners).
void setSeeThrough_qt( QWidget* pWidget )
{
   if ( pWidget->testAttribute( Qt::WA_WState_Created ) ) return;
   pWidget->setAttribute( Qt::WA_TranslucentBackground, true );
   pWidget->setWindowFlag( Qt::NoDropShadowWindowHint, s_bGlass_qt );
}


bool bRoundedWindow_qt( QObject* pObject )
{
   return qobject_cast<QMenu*>( pObject ) || pObject->inherits( "QTipLabel" );
}

class ThemeFilterQt : public QObject {
public:
   bool eventFilter( QObject* pObject, QEvent* pEvent ) override
   {
      if ( pEvent->type() == QEvent::Polish && bRoundedWindow_qt( pObject ) )
         setSeeThrough_qt( static_cast<QWidget*>( pObject ) );
      return false;
   }
};

}   // namespace


QString UiTheme :: soGlassMenuStyleSheet()
{
   return QStringLiteral(
      "QMenu {"
      "  background-color: rgba(16, 20, 28, 238);"
      "  color: #e6edf5;"
      "  border: 1px solid rgba(110, 200, 255, 140);"
      "  border-radius: 8px;"
      "  padding: 6px 4px;"
      "}"
      "QMenu::item {"
      "  padding: 5px 26px 5px 26px;"
      "  border-radius: 4px;"
      "  margin: 1px 2px;"
      "}"
      "QMenu::item:selected {"
      "  background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
      "     stop:0 rgba(70, 160, 255, 150), stop:1 rgba(160, 32, 240, 110));"
      "  color: white;"
      "}"
      "QMenu::item:disabled { color: rgba(230, 237, 245, 95); }"
      "QMenu::separator {"
      "  height: 1px;"
      "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
      "     stop:0 rgba(110, 200, 255, 0), stop:0.5 rgba(110, 200, 255, 120), stop:1 rgba(110, 200, 255, 0));"
      "  margin: 5px 10px;"
      "}"
      "QMenu::indicator { width: 12px; height: 12px; left: 8px; }"
      "QMenu::indicator:checked {"
      "  background-color: rgb(50, 190, 90);"
      "  border: 1px solid rgba(255, 255, 255, 160);"
      "  border-radius: 6px;"
      "}"
      "QMenu::indicator:unchecked {"
      "  border: 1px solid rgba(230, 237, 245, 90);"
      "  border-radius: 6px;"
      "}"
      "QMenu::right-arrow { width: 8px; height: 8px; }" );
}


bool UiTheme :: bIsGlassEnabled()
{
   const QString soEnv = qEnvironmentVariable( UiSettings::envName( "UI_THEME" ).constData() ).trimmed().toLower();
   if ( soEnv == QLatin1String( "glass" ) ) return true;
   if ( soEnv == QLatin1String( "classic" ) ) return false;
   QSettings& settings = UiSettings::settings();
   return settings.value( QStringLiteral( "uiTheme" ) ).toString() == QLatin1String( "glass" );
}


void UiTheme :: setGlassEnabled( bool bOn )
{
   QSettings& settings = UiSettings::settings();
   settings.setValue( QStringLiteral( "uiTheme" ), bOn ? QStringLiteral( "glass" ) : QStringLiteral( "classic" ) );
   settings.sync();   // CowKit 0.37.35.55.04, from Nestopia Qt (kept at once, as Nestopia did)
   // after the menu that was clicked has closed (measured: switching the
   // style while it closes leaves it never shown again)
   QTimer::singleShot( 0, qApp, [bOn]() { apply( bOn ); } );
}


void UiTheme :: setUpApplicationTheme()
{
   if ( s_bSetUp_qt ) return;
   s_bSetUp_qt = true;
   // the system's look, to go back to
#if QT_VERSION >= QT_VERSION_CHECK( 6, 1, 0 )
   s_soClassicStyle_qt = QApplication::style()->name();
#else
   s_soClassicStyle_qt = QApplication::style()->objectName();
#endif
   s_paletteClassic_qt = QApplication::palette();
   qApp->installEventFilter( new ThemeFilterQt );
   if ( bIsGlassEnabled() ) apply( true );
   UiSettings::log( QStringLiteral( "theme %1 (system style %2)" )   // 0.37.35.55.04: UiSettings::log (was qInfo)
                       .arg( bIsGlassEnabled() ? QStringLiteral( "glass" ) : QStringLiteral( "classic" ), s_soClassicStyle_qt ) );
}


void UiTheme :: apply( bool bGlass )
{
   if ( !s_bSetUp_qt ) setUpApplicationTheme();
   if ( bGlass == s_bGlass_qt ) return;   // (Classic at the start: nothing to do)
   s_bGlass_qt = bGlass;
   if ( bGlass ) {
      QApplication::setStyle( QStyleFactory::create( QStringLiteral( "Fusion" ) ) );
      QApplication::setPalette( glassPalette_qt() );
      qApp->setStyleSheet( soGlassStyleSheet_qt() );
   } else {
      qApp->setStyleSheet( QString() );
      if ( QStyle* pStyle = QStyleFactory::create( s_soClassicStyle_qt ) )
         QApplication::setStyle( pStyle );
      QApplication::setPalette( s_paletteClassic_qt );
   }
   // [patched] Qt port (29.3.0.13), requested by Forrest Cowcat: setStyle() and the style
   // sheet gave the widget classes Android's fonts again (UiFontPreference_qt.h)
   UiSettings::afterStyleChange();   // CowKit 0.3.0: was UiFontPreference::setFontForThemeClasses()
#ifdef COWKIT_ORIGINALS_WIN11
   // [patched] Qt port (29.2.5.51), requested by Forrest Cowcat: the open
   // windows' title bars and borders follow (win11_qt.h)
   win11ThemeChanged_qt();
#endif
}


// [patched] Qt port (29.2.5.30)
void UiTheme :: reapplyStyleSheet()
{
   const QString soSheet = qApp->styleSheet();
   if ( soSheet.isEmpty() ) return;
   qApp->setStyleSheet( QString() );
   qApp->setStyleSheet( soSheet );
   UiSettings::afterStyleChange();   // [patched] Qt port (29.3.0.13), requested by Forrest Cowcat: (as in apply()); CowKit 0.3.0: was UiFontPreference::setFontForThemeClasses()
}

}   // namespace cowkit::originals
