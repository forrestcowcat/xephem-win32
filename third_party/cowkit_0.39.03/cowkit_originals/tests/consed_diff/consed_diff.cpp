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
// consed_diff.cpp -- CowKit 0.3.0: Consed's own UiTheme_qt, rhiCornerSwitch_qt
// and rhiPerfOverlay_qt (copied from the Consed tree given to CMake as
// COWKIT_CONSED_DIR; global namespace) and CowKit's (namespace cowkit::originals) in
// one program, with CowKit given Consed's configuration: everything both
// make must be the same, byte for byte, and each must read what the other
// wrote (settings, environment).
//   consed_diff             : prints each difference; exit code = their number
//   consed_diff --negative  : CowKit given another program's names; there
//                             must be differences (exit 0 if there are)

#include "UiTheme_qt.h"
#include "rhiCornerSwitch_qt.h"
#include "rhiPerfOverlay_qt.h"
#include "colorDefaults.h"

#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>
#include <cowkit_originals/rhi/rhiPerfOverlay_qt.h>

#include <QApplication>
#include <QMap>
#include <QSettings>
#include <QStyle>
#include <QTemporaryDir>
#include <climits>
#include <cstdio>

int g_nConsedAfterStyle = 0;

namespace {

int s_nCowKitAfterStyle = 0;
long s_nChecks = 0;
int s_nDiffs = 0;
QStringList s_asLog;
QMap<QByteArray, int> s_mapDiffs;   // each kind printed once, counted

void logHandler( QtMsgType, const QMessageLogContext&, const QString& so ) { s_asLog << so; }

template <class T> void same( const char* szWhat, const T& consed, const T& cowkit )
{
   ++s_nChecks;
   if ( consed == cowkit ) return;
   ++s_nDiffs;
   if ( s_mapDiffs[szWhat]++ == 0 ) std::printf( "DIFF %s\n", szWhat );
}
void sameS( const char* szWhat, const QString& consed, const QString& cowkit )
{
   ++s_nChecks;
   if ( consed == cowkit ) return;
   ++s_nDiffs;
   if ( s_mapDiffs[szWhat]++ == 0 )
      std::printf( "DIFF %s\n  consed: %s\n  cowkit: %s\n", szWhat, qPrintable( consed.left( 200 ) ), qPrintable( cowkit.left( 200 ) ) );
}

QString paletteText( const QPalette& p )
{
   QString so;
   for ( int g = 0; g < QPalette::NColorGroups; ++g )
      for ( int r = 0; r < QPalette::NColorRoles; ++r )
         so += QString::number( p.color( QPalette::ColorGroup( g ), QPalette::ColorRole( r ) ).rgba(), 16 ) + QLatin1Char( ' ' );
   return so;
}

struct ThemeState { QString soSheet, soPalette, soStyleClass, soSaved; int nAfter; };
ThemeState themeState( int nAfter )
{
   QSettings settings( QStringLiteral( "Consed" ), QStringLiteral( "QtPort" ) );
   return { qApp->styleSheet(), paletteText( QApplication::palette() ),
            QString::fromLatin1( QApplication::style()->metaObject()->className() ),
            settings.value( QStringLiteral( "uiTheme" ) ).toString(), nAfter };
}
void sameTheme( const char* szWhat, const ThemeState& a, const ThemeState& b )
{
   const QByteArray ab( szWhat );
   sameS( ab + ": style sheet", a.soSheet, b.soSheet );
   sameS( ab + ": palette", a.soPalette, b.soPalette );
   sameS( ab + ": style", a.soStyleClass, b.soStyleClass );
   sameS( ab + ": saved", a.soSaved, b.soSaved );
   same( ab + ": the font hook called", a.nAfter, b.nAfter );
}

}   // namespace


int main( int argc, char** argv )
{
   const bool bNegative = argc > 1 && QByteArray( argv[1] ) == "--negative";
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QTemporaryDir dirSettings;
   qputenv( "XDG_CONFIG_HOME", dirSettings.path().toLocal8Bit() );
   QSettings::setPath( QSettings::NativeFormat, QSettings::UserScope, dirSettings.path() );
   QSettings::setPath( QSettings::IniFormat, QSettings::UserScope, dirSettings.path() );
   // the environment, set before the first call (both read it once)
   qputenv( "CONSED_RHI_AA", "fxaa" );
   qputenv( "CONSED_RHI_VSYNC", "off" );
   qputenv( "CONSED_RHI_OVERLAY", "off" );
   QApplication app( argc, argv );

   cowkit::originals::UiSettings::Config config;
   config.soOrganization = QStringLiteral( "Consed" );
   config.soApplication = QStringLiteral( "QtPort" );
   config.abEnvPrefix = "CONSED_";
   config.abLogPrefix = "consed";
   config.soProductName = QStringLiteral( "Consed" );
   config.soPackagePrefix = QStringLiteral( "consed_qt6" );
   config.colorNoticeTitle = QColor( QString::fromLatin1( ColorDefaults::pGetColorDefaults()->soColorScale_ ) );
   config.fnAfterStyleChange = []() { ++s_nCowKitAfterStyle; };
   if ( bNegative ) {   // another program's names
      config.soOrganization = QStringLiteral( "Other" );
      config.abEnvPrefix = "OTHER_";
      config.abLogPrefix = "other";
   }
   cowkit::originals::UiSettings::setConfig( config );

   // --- the theme ---
   sameS( "glass menu style sheet", UiTheme::soGlassMenuStyleSheet(), cowkit::originals::UiTheme::soGlassMenuStyleSheet() );
   QtMessageHandler old = qInstallMessageHandler( logHandler );
   UiTheme::setUpApplicationTheme();
   cowkit::originals::UiTheme::setUpApplicationTheme();
   qInstallMessageHandler( old );
   same( "set up: log lines", int( s_asLog.size() ), 2 );
   if ( s_asLog.size() == 2 ) sameS( "set up: log line", s_asLog[0], s_asLog[1] );
   const ThemeState classic0 = themeState( 0 );

   int n0 = g_nConsedAfterStyle;
   UiTheme::setGlassEnabled( true );
   QCoreApplication::processEvents();
   const ThemeState glassConsed = themeState( g_nConsedAfterStyle - n0 );
   same( "cowkit reads consed's glass", UiTheme::bIsGlassEnabled(), cowkit::originals::UiTheme::bIsGlassEnabled() );
   n0 = g_nConsedAfterStyle;
   UiTheme::setGlassEnabled( false );
   QCoreApplication::processEvents();
   const ThemeState classicConsed = themeState( g_nConsedAfterStyle - n0 );
   same( "cowkit reads consed's classic", UiTheme::bIsGlassEnabled(), cowkit::originals::UiTheme::bIsGlassEnabled() );
   sameTheme( "back to classic (consed)", classic0, ThemeState{ classicConsed.soSheet, classicConsed.soPalette, classicConsed.soStyleClass, classic0.soSaved, 0 } );

   n0 = s_nCowKitAfterStyle;
   cowkit::originals::UiTheme::setGlassEnabled( true );
   QCoreApplication::processEvents();
   const ThemeState glassCowKit = themeState( s_nCowKitAfterStyle - n0 );
   same( "consed reads cowkit's glass", cowkit::originals::UiTheme::bIsGlassEnabled(), UiTheme::bIsGlassEnabled() );
   n0 = s_nCowKitAfterStyle;
   cowkit::originals::UiTheme::setGlassEnabled( false );
   QCoreApplication::processEvents();
   const ThemeState classicCowKit = themeState( s_nCowKitAfterStyle - n0 );
   sameTheme( "glass", glassConsed, glassCowKit );
   sameTheme( "classic", classicConsed, classicCowKit );

   for ( const char* sz : { "glass", "classic", " GLASS ", "Classic", "other", "" } ) {
      qputenv( "CONSED_UI_THEME", sz );
      same( "CONSED_UI_THEME", UiTheme::bIsGlassEnabled(), cowkit::originals::UiTheme::bIsGlassEnabled() );
   }
   qunsetenv( "CONSED_UI_THEME" );

   // --- the triangles ---
   for ( int nPass = 0; nPass < 2; ++nPass ) {   // Classic, then Glass (colorHdrOff follows the palette)
      same( "colorHdrOff", RhiUiQt::colorHdrOff(), cowkit::originals::RhiUiQt::colorHdrOff() );
      for ( int nLeg : { 1, 4, 7, 10, 13, 17, 24, 40 } )
         for ( bool bTopRight : { false, true } )
            for ( const QColor& color : { RhiUiQt::colorHdrOn(), RhiUiQt::colorHdrOff(), RhiUiQt::colorPerfShown(),
                                          RhiUiQt::colorPerfHidden(), QColor( 10, 20, 30, 128 ) } )
               for ( double dHover : { 0.0, 0.25, 0.5, 1.0 } )
                  for ( double dSweep : { -1.0, 0.0, 0.2, 0.5, 0.8, 1.0 } )
                     for ( bool bShadow : { false, true } ) {
                        const double dHoverCowKit = bNegative && nLeg == 17 ? dHover + 0.01 : dHover;
                        same( "cornerImage", RhiUiQt::cornerImage( nLeg, bTopRight, color, dHover, dSweep, bShadow ),
                              cowkit::originals::RhiUiQt::cornerImage( nLeg, bTopRight, color, dHoverCowKit, dSweep, bShadow ) );
                     }
      if ( nPass == 0 ) { UiTheme::setGlassEnabled( true ); QCoreApplication::processEvents(); }
   }
   UiTheme::setGlassEnabled( false );
   QCoreApplication::processEvents();
   for ( int nLeg = -2; nLeg <= 80; ++nLeg ) same( "nShadowPad", RhiUiQt::nShadowPad( nLeg ), cowkit::originals::RhiUiQt::nShadowPad( nLeg ) );
   for ( qint64 n = -50; n <= 1100; n += 7 )
      for ( qint64 nNs : { qint64( 0 ), qint64( 1 ), qint64( 333 ), qint64( 1000 ) } )
         same( "dEase", RhiUiQt::dEase( n, nNs ), cowkit::originals::RhiUiQt::dEase( n, nNs ) );
   for ( double d = -0.5; d <= 1.5; d += 0.03125 )
      same( "mix", RhiUiQt::mix( QColor( 10, 200, 30, 40 ), QColor( 250, 5, 99, 255 ), d ),
            cowkit::originals::RhiUiQt::mix( QColor( 10, 200, 30, 40 ), QColor( 250, 5, 99, 255 ), d ) );
   for ( bool bTopRight : { false, true } )
      for ( double x = -4; x <= 30; x += 0.5 )
         for ( double y = -4; y <= 30; y += 0.5 ) {
            const QPointF corner( bTopRight ? 25 : 0, bTopRight ? 0 : 25 );
            same( "bInCorner", RhiUiQt::bInCorner( QPointF( x, y ), corner, 17.5, bTopRight ),
                  cowkit::originals::RhiUiQt::bInCorner( QPointF( x, y ), corner, 17.5, bTopRight ) );
         }
   // the settings each writes, the other reads (each reads its cache once)
   RhiUiQt::setShadows( false );
   same( "rhiCornerShadows", RhiUiQt::bShadows(), cowkit::originals::RhiUiQt::bShadows() );
   cowkit::originals::RhiUiQt::setSavedBackend( QStringLiteral( "Vulkan" ) );
   sameS( "rhiBackend", RhiUiQt::soSavedBackend(), cowkit::originals::RhiUiQt::soSavedBackend() );
   RhiUiQt::setVsyncSaved( false );
   same( "rhiVsync saved", RhiUiQt::bVsyncSaved(), cowkit::originals::RhiUiQt::bVsyncSaved() );
   // the environment
   same( "CONSED_RHI_AA", int( RhiUiQt::eAntiAliasing() ), int( cowkit::originals::RhiUiQt::eAntiAliasing() ) );
   for ( const char* sz : { "fxaa", "MSAA4", " off ", "none", "0", "x", "" } ) {
      qputenv( "CONSED_RHI_AA", sz );
      same( "CONSED_RHI_AA set", RhiUiQt::bAntiAliasingFromEnv(), cowkit::originals::RhiUiQt::bAntiAliasingFromEnv() );
   }
   same( "CONSED_RHI_VSYNC", RhiUiQt::bVsync(), cowkit::originals::RhiUiQt::bVsync() );

   // --- the performance display ---
   same( "CONSED_RHI_OVERLAY", PerfOverlayQt::bEnabled(), cowkit::originals::PerfOverlayQt::bEnabled() );
   for ( int nSize : { 6, 9, 12, 15, 20 } )
      for ( int nLines : { 1, 2, 4 } ) {
         QFont font = QApplication::font();
         font.setPixelSize( nSize );
         same( "nCornerAreaHeight", PerfOverlayQt::nCornerAreaHeight( font, nLines ),
               cowkit::originals::PerfOverlayQt::nCornerAreaHeight( font, nLines ) );
      }
   // the first picture (no frames yet: nothing that depends on the time)
   for ( const QSize& size : { QSize( 800, 600 ), QSize( 400, 40 ), QSize( 300, 25 ) } )
      for ( bool bHdr : { false, true } ) {
         PerfOverlayQt overlay;
         cowkit::originals::PerfOverlayQt overlayCowKit;
         overlay.setApiName( QStringLiteral( "Direct3D 12" ) );
         overlayCowKit.setApiName( QStringLiteral( "Direct3D 12" ) );
         overlay.setHdr( bHdr );
         overlayCowKit.setHdr( bHdr );
         overlay.setAreaSize( size );
         overlayCowKit.setAreaSize( size );
         bool b;
         same( "the performance display's picture", overlay.image( b ), overlayCowKit.image( b ) );
         same( "imageFloat", overlay.imageFloat(), overlayCowKit.imageFloat() );
         for ( int x = 0; x < size.width(); x += 3 )
            for ( int y = 0; y < std::min( size.height(), 120 ); y += 3 ) {
               same( "bTriangleContains", overlay.bTriangleContains( QPoint( x, y ) ), overlayCowKit.bTriangleContains( QPoint( x, y ) ) );
               same( "bDisplayContains", overlay.bDisplayContains( QPoint( x, y ) ), overlayCowKit.bDisplayContains( QPoint( x, y ) ) );
            }
      }

   for ( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it )
      std::printf( "%6d  %s\n", it.value(), it.key().constData() );
   std::printf( "%ld checks, %d differences%s\n", s_nChecks, s_nDiffs, bNegative ? " (--negative: there must be some)" : "" );
   if ( bNegative ) return s_nDiffs > 0 ? 0 : 1;
   return s_nDiffs;
}
