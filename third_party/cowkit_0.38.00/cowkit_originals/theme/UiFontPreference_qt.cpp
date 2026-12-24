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
// UiFontPreference_qt.cpp -- CowKit 0.16.6: see UiFontPreference_qt.h.  The code is Consed's
// (29.2.5.64) with Consed's names taken out: its QSettings -> UiSettings::settings(), its 7x13B
// -> setOriginalFont, CONSED_WIN11_QT -> COWKIT_ORIGINALS_WIN11; the font files are the program's.

#include <cowkit_originals/theme/UiFontPreference_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>
#ifdef COWKIT_ORIGINALS_WIN11
#include <cowkit_originals/window/win11_qt.h>
#endif

#include <QApplication>
#include <QFontDatabase>
#include <QSettings>
#include <QStyle>

namespace cowkit::originals {

namespace {

std::function<QFont()> s_fnOriginalFont_qt;

// Android ("就看着很邪门", Consed 29.3.0.13): Qt for Android's style (made the first time
// QApplication::style() is called) sets Android's own fonts, about 2.5 times a desktop's, for
// widget classes by name (QAbstractScrollArea, QCheckBox, QComboBox, QLineEdit, QListView,
// QPushButton, QWidget ... -- so every widget: Qt looks up a widget's classes upwards), and
// QApplication::setStyle() refills such per-class fonts from the platform theme.
// QApplication::setFont( font ) without a class name clears all of them.  So: the style made
// first, then the UI font set again.  Android only: on the desktops the per-class fonts are the
// system's own choice.
void setFontForThemeClasses_qt( const QFont& font )
{
#ifdef Q_OS_ANDROID
   (void) QApplication::style();
   QApplication::setFont( font );
#else
   (void) font;
#endif
}

}   // namespace

void UiFontPreference::setFontForThemeClasses()
{
   setFontForThemeClasses_qt( fontForUi() );
}

bool UiFontPreference::bIsModernFontEnabled()
{
   return UiSettings::settings().value( QStringLiteral( "useModernUiFont" ), true ).toBool();
}

void UiFontPreference::setOriginalFont( std::function<QFont()> fnOriginalFont )
{
   s_fnOriginalFont_qt = std::move( fnOriginalFont );
}

QFont UiFontPreference::fallbackOriginalFont()
{
   QFont fontFixed = QFontDatabase::systemFont( QFontDatabase::FixedFont );
   fontFixed.setStyleHint( QFont::TypeWriter );
   fontFixed.setBold( true );
   fontFixed.setPixelSize( 13 );
   return fontFixed;
}

QFont UiFontPreference::fontForUi()
{
   if ( !bIsModernFontEnabled() )
      return s_fnOriginalFont_qt ? s_fnOriginalFont_qt() : fallbackOriginalFont();
#ifdef COWKIT_ORIGINALS_WIN11
   // Windows 11's UI font with the Windows 11 look (win11_qt.h); on Windows 10 the system font
   if ( win11LookActive_qt() )
      return win11ModernUiFont_qt( QFontDatabase::systemFont( QFontDatabase::GeneralFont ) );
#endif
#if defined( Q_OS_ANDROID )
   // Android: the system's font (Roboto) at a desktop's size, 15 pixels (Consed 29.3.0.08: the
   // size of the bases' font, so at 100% the UI's text is as large as the bases), not Android's
   // own size for it, which is made for its own apps
   QFont fontAndroid = QFontDatabase::systemFont( QFontDatabase::GeneralFont );
   fontAndroid.setPixelSize( 15 );
   return fontAndroid;
#else
   return QFontDatabase::systemFont( QFontDatabase::GeneralFont );
#endif
}

void UiFontPreference::setModernFontEnabled( bool bOn )
{
   UiSettings::settings().setValue( QStringLiteral( "useModernUiFont" ), bOn );
   // every widget without a font of its own follows the application's font
   QApplication::setFont( fontForUi() );
   setFontForThemeClasses_qt( fontForUi() );
   // with a style sheet (the Glass theme) the widgets it has polished keep their old font
   // (measured in Consed 29.2.5.30: the menu bar, buttons, labels); setting it again polishes them
   UiTheme::reapplyStyleSheet();
}

void UiFontPreference::setUpApplicationFont()
{
   QApplication::setFont( fontForUi() );
   setFontForThemeClasses_qt( fontForUi() );
}

}   // namespace cowkit::originals
