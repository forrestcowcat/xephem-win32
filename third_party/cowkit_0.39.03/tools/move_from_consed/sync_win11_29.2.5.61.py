#!/usr/bin/env python3
# CowKit 0.16.4 (requested by Forrest Cowcat): brings Consed 29.2.5.61's change to win11_qt into
# cowkit_originals: no separate Windows 11 build any more -- the Windows 11 look is chosen at run
# time (Windows 11: on; Windows 10: off, Qt's own look), and the program no longer stops on
# Windows 10.  The same edits as Consed's 61, with CowKit's UiSettings names (environment
# variable <prefix>WIN11_LOOK, log prefix).  Run once:
#   python3 -I tools/move_from_consed/sync_win11_29.2.5.61.py <cowkit dir>
import sys, os
DST = sys.argv[1]
def edit(rel, pairs):
    p = os.path.join(DST, rel); s = open(p, encoding='utf-8').read()
    for old, new in pairs:
        n = s.count(old)
        if n != 1: sys.exit(f'{rel}: expected 1 match, found {n}: {old[:90]!r}')
        s = s.replace(old, new)
    open(p, 'w', encoding='utf-8').write(s); print('edited', rel)

M = 'CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat)'
edit('cowkit_originals/window/win11_qt.h', [
('''// - Windows 11 only: on an older Windows the program says so and stops
//   (CONSED_WIN11_CHECK=off skips the check); the installer refuses too.
''',
f'''// {M}: no separate Windows 11 build.  It is
// decided at start: on Windows 11 (build 22000 or later) everything below is on; on Windows 10
// none of it is, and the program looks as without it (Qt's own style, the system font).  It
// no longer stops on Windows 10.  The environment variable <prefix>WIN11_LOOK overrides
// (UiSettings: CONSED_WIN11_LOOK in Consed): off = the Windows 10 look on Windows 11 too
// (Qt's "windowsvista" style, no DWM touches); on = the Windows 11 look on Windows 10 too
// (testing only).  <prefix>WIN11_CHECK is gone.
// With the Windows 11 look:
'''),
('''// GuiApp, right after the QApplication is made: false on a Windows before
// Windows 11 (the user was told; the caller stops)
bool win11CheckWindowsVersion_qt();

// GuiApp, before the theme is set up (UiTheme::setUpApplicationTheme): the
// windows11 style as the Classic theme's system style, and the frames of
// every window from now on
void win11SetUpApplication_qt();

// UiTheme, after Glass Theme was switched: the frames of the open windows
void win11ThemeChanged_qt();

// UiFontPreference, Use Modern UI Font on: Segoe UI Variable Text if
// Windows has it; otherwise the font given
QFont win11ModernUiFont_qt( const QFont& fontSystem );
''',
f'''// {M}: true when the Windows 11 look is on
// (Windows 11, or <prefix>WIN11_LOOK=on; not with <prefix>WIN11_LOOK=off).  Decided once, the
// first time it is asked.  (Replaces win11CheckWindowsVersion_qt(), which stopped on Windows 10.)
bool win11LookActive_qt();

// GuiApp, before the theme is set up (UiTheme::setUpApplicationTheme): with the Windows 11 look,
// the windows11 style as the Classic theme's system style, and the frames of every window from
// now on; without it, nothing (on Windows 11 with <prefix>WIN11_LOOK=off: the windowsvista style)
void win11SetUpApplication_qt();

// UiTheme, after Glass Theme was switched: the frames of the open windows (nothing without the
// Windows 11 look)
void win11ThemeChanged_qt();

// UiFontPreference, Use Modern UI Font on, with the Windows 11 look (the caller asks
// win11LookActive_qt()): Segoe UI Variable Text if Windows has it; otherwise the font given
QFont win11ModernUiFont_qt( const QFont& fontSystem );
'''),
])
edit('cowkit_originals/window/win11_qt.cpp', [
('''bool win11CheckWindowsVersion_qt()
{
   const DWORD dwBuild = dwWindowsBuild_qt();
   qInfo( "%s: Windows build %lu (the Windows 11 build)", UiSettings::logPrefix(), (unsigned long) dwBuild );
   if ( qEnvironmentVariable( UiSettings::envName( "WIN11_CHECK" ).constData() ).trimmed().toLower() == QLatin1String( "off" ) )
      return true;
   // 0: the build number could not be read; then go on
   if ( dwBuild == 0 || dwBuild >= dwFirstWindows11Build_qt ) return true;

   const QString soMessage = QStringLiteral(
      "This build of %5 is made for Windows 11 (build %1 or later).\\n"
      "This computer runs Windows build %2.\\n\\n"
      "On Windows 10, use the Windows 10 build of the same version\\n"
      "(%6-%3-%4)." )
      .arg( dwFirstWindows11Build_qt ).arg( dwBuild )
      .arg( UiSettings::config().soVersion )
#if defined( _M_ARM64 ) || defined( __aarch64__ )
      .arg( QStringLiteral( "win_arm64" ) )
#else
      .arg( QStringLiteral( "win_amd64" ) )
#endif
      .arg( UiSettings::productName(), UiSettings::config().soPackagePrefix );
   qWarning( "%s: %s", UiSettings::logPrefix(), qPrintable( soMessage ) );
   QMessageBox::critical( nullptr, UiSettings::productName(), soMessage );
   return false;
}


void win11SetUpApplication_qt()
{
   static bool bSetUp = false;
   if ( bSetUp ) return;
   bSetUp = true;

''',
f'''// {M}: the Windows 11 look is chosen here at run
// time (was: the Windows 11 build stopped on Windows 10)
bool win11LookActive_qt()
{{
   static int nActive = -1;   // -1: not decided yet
   if ( nActive >= 0 ) return nActive == 1;

   const DWORD dwBuild = dwWindowsBuild_qt();
   const bool bWindows11 = dwBuild >= dwFirstWindows11Build_qt;
   const QString soOverride = qEnvironmentVariable( UiSettings::envName( "WIN11_LOOK" ).constData() ).trimmed().toLower();
   bool bActive = bWindows11;
   QByteArray abWhy = bWindows11 ? QByteArray( "Windows 11" ) : QByteArray( "before Windows 11" );
   if ( soOverride == QLatin1String( "off" ) ) {{
      bActive = false;
      abWhy = UiSettings::envName( "WIN11_LOOK" ) + "=off";
   }}
   else if ( soOverride == QLatin1String( "on" ) ) {{
      bActive = true;
      abWhy = UiSettings::envName( "WIN11_LOOK" ) + "=on";
   }}
   // 0: the build number could not be read; then the Windows 10 look
   qInfo( "%s: Windows build %lu: Windows 11 look %s (%s)", UiSettings::logPrefix(),
          (unsigned long) dwBuild, bActive ? "on" : "off", abWhy.constData() );
   nActive = bActive ? 1 : 0;
   return bActive;
}}


void win11SetUpApplication_qt()
{{
   static bool bSetUp = false;
   if ( bSetUp ) return;
   bSetUp = true;

   // {M}: without the Windows 11 look nothing is
   // touched (Windows 10: Qt's own choice); on Windows 11 with <prefix>WIN11_LOOK=off, Qt (6.7+)
   // would pick windows11 by itself, so the Windows 10 style is set, unless the user chose a
   // style with QT_STYLE_OVERRIDE
   if ( !win11LookActive_qt() ) {{
      if ( dwWindowsBuild_qt() >= dwFirstWindows11Build_qt &&
           !qEnvironmentVariableIsSet( "QT_STYLE_OVERRIDE" ) &&
           QApplication::style()->name().compare( QLatin1String( "windows11" ), Qt::CaseInsensitive ) == 0 &&
           QStyleFactory::keys().contains( QStringLiteral( "windowsvista" ), Qt::CaseInsensitive ) ) {{
         if ( QStyle* pStyle = QStyleFactory::create( QStringLiteral( "windowsvista" ) ) )
            QApplication::setStyle( pStyle );
         qInfo( "%s: Windows 10 style %s on Windows 11", UiSettings::logPrefix(),
                qPrintable( QApplication::style()->name() ) );
      }}
      return;
   }}

'''),
('''void win11ThemeChanged_qt()
{
   applyFrameToAllWindows_qt();
}''',
f'''void win11ThemeChanged_qt()
{{
   if ( !win11LookActive_qt() ) return;   // {M}
   applyFrameToAllWindows_qt();
}}'''),
('#include <QMessageBox>\n', ''),
])
edit('CMakeLists.txt', [
('''  # Windows 11's touches (win11_qt): Windows, Qt 6.7 or later; off by default, as Consed's
  # CONFIG+=win11 (with it the program refuses to run on Windows 10).
  option(COWKIT_ORIGINALS_WIN11 "cowkit_originals: the Windows 11 build's touches (Windows, Qt 6.7 or later)" OFF)
''',
f'''  # Windows 11's touches (win11_qt): Windows, Qt 6.7 or later.
  # ({M}: chosen at run
  # time -- the Windows 11 look on Windows 11, nothing on Windows 10 -- so it is on by default on
  # Windows with Qt 6.7 or later; until 0.16.3 off by default, and a program with it stopped on
  # Windows 10.)
  set(_cowkit_win11_default OFF)
  if(WIN32 AND Qt6_VERSION VERSION_GREATER_EQUAL 6.7)
    set(_cowkit_win11_default ON)
  endif()
  option(COWKIT_ORIGINALS_WIN11 "cowkit_originals: the Windows 11 look, chosen at run time (Windows, Qt 6.7 or later)" ${{_cowkit_win11_default}})
'''),
])
edit('cowkit_originals/settings/UiSettings_qt.h', [
("// WIN11_CHECK) are the same as in Consed, so with Consed's configuration",
 "// WIN11_LOOK; until 0.16.3 WIN11_CHECK) are the same as in Consed, so with Consed's configuration"),
])
