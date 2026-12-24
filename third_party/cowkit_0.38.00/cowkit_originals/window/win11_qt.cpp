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
// win11_qt.cpp -- Qt port only (29.2.5.51, requested by Forrest Cowcat):
// see win11_qt.h

// Windows' headers first: the tree's assert.h (the original's, which Qt's
// headers find through "-I .") brings std::byte into the global namespace,
// and then Windows' own "byte" is ambiguous (as in win7_qt.cpp)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>

#include <cowkit_originals/window/win11_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>   // CowKit 0.3.0
#include <cowkit_originals/theme/UiTheme_qt.h>

#include <QApplication>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTimer>
#include <QWidget>
#include <QtDebug>

namespace cowkit::originals {

namespace {

// the DWM window attributes used here, by number (dwmapi.h of the Windows
// 11 SDK, 10.0.22621; older SDKs and MinGW do not name them all)
const DWORD dwDwmUseImmersiveDarkMode_qt = 20;    // DWMWA_USE_IMMERSIVE_DARK_MODE
const DWORD dwDwmWindowCornerPreference_qt = 33;  // DWMWA_WINDOW_CORNER_PREFERENCE
const DWORD dwDwmBorderColor_qt = 34;             // DWMWA_BORDER_COLOR
const DWORD dwDwmSystemBackdropType_qt = 38;      // DWMWA_SYSTEMBACKDROP_TYPE
const int nDwmCornerRound_qt = 2;                 // DWMWCP_ROUND
const int nDwmBackdropMica_qt = 2;                // DWMSBT_MAINWINDOW (Mica)
const COLORREF colorDwmDefault_qt = 0xFFFFFFFF;   // DWMWA_COLOR_DEFAULT
// Glass Theme's border: the glass menus' rgba(110, 200, 255, 140) over
// their dark background, as one opaque color
const COLORREF colorGlassBorder_qt = RGB( 70, 128, 165 );

const DWORD dwFirstWindows11Build_qt = 22000;
const DWORD dwFirstBackdropBuild_qt = 22621;      // 22H2: DWMWA_SYSTEMBACKDROP_TYPE

// the real build number (GetVersionEx answers what the manifest allows)
DWORD dwWindowsBuild_qt()
{
   typedef LONG ( WINAPI *RtlGetVersionFunction_qt )( PRTL_OSVERSIONINFOW );
   static DWORD dwBuild = 0;
   if ( dwBuild != 0 ) return dwBuild;
   HMODULE hNtdll = GetModuleHandleW( L"ntdll.dll" );
   if ( !hNtdll ) return 0;
   RtlGetVersionFunction_qt pRtlGetVersion = reinterpret_cast<RtlGetVersionFunction_qt>(
      reinterpret_cast<void*>( GetProcAddress( hNtdll, "RtlGetVersion" ) ) );
   if ( !pRtlGetVersion ) return 0;
   RTL_OSVERSIONINFOW info;
   ZeroMemory( &info, sizeof( info ) );
   info.dwOSVersionInfoSize = sizeof( info );
   if ( pRtlGetVersion( &info ) != 0 ) return 0;
   dwBuild = info.dwBuildNumber;
   return dwBuild;
}


bool bDarkFrames_qt()
{
   if ( UiTheme::bIsGlassEnabled() ) return true;
   return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}


// windows with a frame of their own: not menus, tool tips, the splash, the
// see-through windows (the glass menus, the performance display's)
bool bFramedWindow_qt( QWidget* pWidget )
{
   if ( !pWidget->isWindow() ) return false;
   switch( pWidget->windowType() ) {
   case Qt::Popup:
   case Qt::ToolTip:
   case Qt::SplashScreen:
   case Qt::SubWindow:
      return false;
   default:
      break;
   }
   if ( pWidget->windowFlags().testFlag( Qt::FramelessWindowHint ) ) return false;
   if ( pWidget->testAttribute( Qt::WA_TranslucentBackground ) ) return false;
   return true;
}


void applyFrame_qt( QWidget* pWidget )
{
   // only a window Windows has made (winId() would make it now)
   if ( !pWidget->testAttribute( Qt::WA_WState_Created ) ) return;
   HWND hWnd = reinterpret_cast<HWND>( pWidget->winId() );
   if ( !hWnd ) return;

   const BOOL bDark = bDarkFrames_qt() ? TRUE : FALSE;
   DwmSetWindowAttribute( hWnd, dwDwmUseImmersiveDarkMode_qt, &bDark, sizeof( bDark ) );

   const int nCorner = nDwmCornerRound_qt;
   DwmSetWindowAttribute( hWnd, dwDwmWindowCornerPreference_qt, &nCorner, sizeof( nCorner ) );

   if ( dwWindowsBuild_qt() >= dwFirstBackdropBuild_qt ) {
      const int nBackdrop = nDwmBackdropMica_qt;
      DwmSetWindowAttribute( hWnd, dwDwmSystemBackdropType_qt, &nBackdrop, sizeof( nBackdrop ) );
   }

   const COLORREF colorBorder = UiTheme::bIsGlassEnabled() ? colorGlassBorder_qt : colorDwmDefault_qt;
   DwmSetWindowAttribute( hWnd, dwDwmBorderColor_qt, &colorBorder, sizeof( colorBorder ) );
}


void applyFrameToAllWindows_qt()
{
   const QWidgetList listWindows = QApplication::topLevelWidgets();
   for( QWidget* pWidget : listWindows ) {
      if ( bFramedWindow_qt( pWidget ) ) applyFrame_qt( pWidget );
   }
}


// every window, when it is shown, or when Windows makes it anew (e.g. the
// drawing area's graphics API switched)
class Win11FrameFilterQt : public QObject {
public:
   bool eventFilter( QObject* pObject, QEvent* pEvent ) override
   {
      const QEvent::Type type = pEvent->type();
      if ( ( type == QEvent::Show || type == QEvent::WinIdChange ) && pObject->isWidgetType() ) {
         QWidget* pWidget = static_cast<QWidget*>( pObject );
         if ( bFramedWindow_qt( pWidget ) ) applyFrame_qt( pWidget );
      }
      return false;
   }
};

}   // namespace


// CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat): the Windows 11 look is chosen here at run
// time (was: the Windows 11 build stopped on Windows 10)
bool win11LookActive_qt()
{
   static int nActive = -1;   // -1: not decided yet
   if ( nActive >= 0 ) return nActive == 1;

   const DWORD dwBuild = dwWindowsBuild_qt();
   const bool bWindows11 = dwBuild >= dwFirstWindows11Build_qt;
   const QString soOverride = qEnvironmentVariable( UiSettings::envName( "WIN11_LOOK" ).constData() ).trimmed().toLower();
   bool bActive = bWindows11;
   QByteArray abWhy = bWindows11 ? QByteArray( "Windows 11" ) : QByteArray( "before Windows 11" );
   if ( soOverride == QLatin1String( "off" ) ) {
      bActive = false;
      abWhy = UiSettings::envName( "WIN11_LOOK" ) + "=off";
   }
   else if ( soOverride == QLatin1String( "on" ) ) {
      bActive = true;
      abWhy = UiSettings::envName( "WIN11_LOOK" ) + "=on";
   }
   // 0: the build number could not be read; then the Windows 10 look
   UiSettings::log( QStringLiteral( "Windows build %1: Windows 11 look %2 (%3)" )   // 0.37.35.55.04: UiSettings::log
                       .arg( (unsigned long) dwBuild ).arg( bActive ? QStringLiteral( "on" ) : QStringLiteral( "off" ),
                             QString::fromLatin1( abWhy ) ) );
   nActive = bActive ? 1 : 0;
   return bActive;
}


void win11SetUpApplication_qt()
{
   static bool bSetUp = false;
   if ( bSetUp ) return;
   bSetUp = true;

   // CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat): without the Windows 11 look nothing is
   // touched (Windows 10: Qt's own choice); on Windows 11 with <prefix>WIN11_LOOK=off, Qt (6.7+)
   // would pick windows11 by itself, so the Windows 10 style is set, unless the user chose a
   // style with QT_STYLE_OVERRIDE
   if ( !win11LookActive_qt() ) {
      if ( dwWindowsBuild_qt() >= dwFirstWindows11Build_qt &&
           !qEnvironmentVariableIsSet( "QT_STYLE_OVERRIDE" ) &&
           QApplication::style()->name().compare( QLatin1String( "windows11" ), Qt::CaseInsensitive ) == 0 &&
           QStyleFactory::keys().contains( QStringLiteral( "windowsvista" ), Qt::CaseInsensitive ) ) {
         if ( QStyle* pStyle = QStyleFactory::create( QStringLiteral( "windowsvista" ) ) )
            QApplication::setStyle( pStyle );
         UiSettings::log( QStringLiteral( "Windows 10 style %1 on Windows 11" ).arg( QApplication::style()->name() ) );
      }
      return;
   }

   // the Classic theme's style: Qt's Windows 11 style (Qt 6.7 and later
   // pick it on Windows 11 by themselves; this makes sure), unless the
   // user chose a style with QT_STYLE_OVERRIDE
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.85: UiSettings' bWin11VistaStyle: Qt's
   // Windows 10 style instead (the Windows 11 style draws the menus itself, on the see-through menu windows UiTheme
   // makes; on a computer updated from Windows 10 to 11 they came out black and empty); the frames below as before
   const QString soStyle = QApplication::style()->name();
   const QString soWanted = UiSettings::config().bWin11VistaStyle ? QStringLiteral( "windowsvista" ) : QStringLiteral( "windows11" );
   if ( !qEnvironmentVariableIsSet( "QT_STYLE_OVERRIDE" ) &&
        soStyle.compare( soWanted, Qt::CaseInsensitive ) != 0 &&
        QStyleFactory::keys().contains( soWanted, Qt::CaseInsensitive ) ) {
      if ( QStyle* pStyle = QStyleFactory::create( soWanted ) )
         QApplication::setStyle( pStyle );
   }
   UiSettings::log( QStringLiteral( "Windows 11 look, style %1 (was %2)" ).arg( QApplication::style()->name(), soStyle ) );

   qApp->installEventFilter( new Win11FrameFilterQt );

   // Windows switched between light and dark: after Qt has set its own
   // title bars (Qt sets them light / dark too; Glass keeps them dark)
   QObject::connect( QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, qApp,
      []( Qt::ColorScheme scheme ) {
         UiSettings::log( QStringLiteral( "Windows color scheme %1" )
                             .arg( scheme == Qt::ColorScheme::Dark ? QStringLiteral( "dark" ) : QStringLiteral( "light" ) ) );
         QTimer::singleShot( 0, qApp, []() { applyFrameToAllWindows_qt(); } );
      } );
}


void win11ThemeChanged_qt()
{
   if ( !win11LookActive_qt() ) return;   // CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat)
   applyFrameToAllWindows_qt();
}


static QFont fontLogged_qt( const QFont& font )
{
   UiSettings::log( QStringLiteral( "Windows 11 UI font %1 %2, %3 pt" )
                       .arg( QFontInfo( font ).family(), QFontInfo( font ).styleName() ).arg( QFontInfo( font ).pointSizeF() ) );
   return font;
}


QFont win11ModernUiFont_qt( const QFont& fontSystem )
{
   const QStringList listFamilies = QFontDatabase::families();
   // GDI names it "Segoe UI Variable Text"; DirectWrite (Qt 6.8 and later)
   // may name the family "Segoe UI Variable" with the style "Text"
   if ( listFamilies.contains( QStringLiteral( "Segoe UI Variable Text" ), Qt::CaseInsensitive ) ) {
      QFont font( fontSystem );
      font.setFamily( QStringLiteral( "Segoe UI Variable Text" ) );
      return fontLogged_qt( font );
   }
   if ( listFamilies.contains( QStringLiteral( "Segoe UI Variable" ), Qt::CaseInsensitive ) ) {
      QFont font( fontSystem );
      font.setFamily( QStringLiteral( "Segoe UI Variable" ) );
      if ( QFontDatabase::styles( QStringLiteral( "Segoe UI Variable" ) )
              .contains( QStringLiteral( "Text" ), Qt::CaseInsensitive ) )
         font.setStyleName( QStringLiteral( "Text" ) );
      return fontLogged_qt( font );
   }
   return fontLogged_qt( fontSystem );
}

}   // namespace cowkit::originals
