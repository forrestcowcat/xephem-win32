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
// CowKit 0.16.8: moved from the Consed Qt port (29.2.5.64, WslRunner.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
#include <cowkit_originals/process/WslRunner_qt.h>

#include <QProcess>
#include <QStringList>

namespace cowkit::originals {

namespace {
   // Real fix for a real bug: bRunCommand() invokes "wsl.exe bash -c
   // <command>" -- a non-interactive, non-login bash. Real bash
   // startup-file rules mean THIS specific invocation form never
   // sources ~/.bashrc (that only happens for interactive shells) --
   // so a PATH addition placed there (as this port originally told
   // the user to do) is invisible to every command this class runs,
   // even though it works fine when the user tests the same command
   // by hand in an actual terminal. Fixed by making every command WE
   // issue explicitly extend PATH itself, using $HOME rather than a
   // hardcoded username -- correct regardless of what the user's
   // actual WSL account is named, and doesn't depend on any shell
   // startup file being sourced at all.
   // (CowKit 0.16.8: was const char* WSL_TOOLS_DIR_SUFFIX = "/tools"; now set by setToolsFolder)
   QString WSL_TOOLS_DIR_SUFFIX = QStringLiteral( "/tools" );
}

void WslRunner :: setToolsFolder( const QString& soFolderUnderHome )
{
   WSL_TOOLS_DIR_SUFFIX = soFolderUnderHome;
}

QString WslRunner :: soToolsFolder()
{
   return WSL_TOOLS_DIR_SUFFIX;
}

QString WslRunner :: soWindowsPathToWsl( const QString& soWindowsPath )
{
   QString soPath = soWindowsPath;
   soPath.replace( '\\', '/' );

   // Real feature -- handles a real path picked via a real
   // QFileDialog browsing into WSL's own real filesystem through
   // Windows' own real network-path integration
   // ("\\wsl.localhost\<Distro>\..." or the older
   // "\\wsl$\<Distro>\..." convention) -- strips the real
   // "//wsl.localhost/<Distro>" (or "//wsl$/<Distro>") prefix
   // entirely, since that's not part of the real path inside WSL
   // itself.
   for ( const QString& soPrefix : { QStringLiteral("//wsl.localhost/"),
                                     QStringLiteral("//wsl$/") } ) {
      if ( soPath.startsWith( soPrefix, Qt::CaseInsensitive ) ) {
         const QString soAfterPrefix = soPath.mid( soPrefix.length() );
         const qsizetype nNextSlash = soAfterPrefix.indexOf( '/' );   // (CowKit 0.16.8: was int)
         return ( nNextSlash < 0 ) ? QString( "/" ) : soAfterPrefix.mid( nNextSlash );
      }
   }

   // Expect "C:/..." (or "C:\..." before the replace above) -- if
   // there's no drive-letter-colon pattern at the start, this isn't
   // something we know how to translate; return it unchanged rather
   // than guessing.
   if ( soPath.length() < 2 || soPath[ 1 ] != ':' )
      return soPath;

   const QChar cDrive = soPath[ 0 ].toLower();
   const QString soRest = soPath.mid( 2 ); // everything after "C:"
   return QString( "/mnt/%1%2" ).arg( cDrive ).arg( soRest );
}

bool WslRunner :: bRunCommand( const QString& soCommand, const QStringList& aArgs,
                              QString& soStdOut, QString& soStdErr, int nTimeoutMs )
{
   // Routed through `bash -c "<command line>"` rather than invoking
   // soCommand directly as a raw process -- this is what makes real
   // shell semantics apply (PATH lookup for the command name, shell
   // builtins like "command -v" being usable at all), matching how a
   // user would normally run these tools themselves in a terminal
   // rather than us reimplementing shell-like behavior ourselves.
   //
   // The "export PATH=...;" prefix is the real fix described above --
   // makes the ~/tools directory reachable for THIS command
   // regardless of whether any shell startup file got sourced.
   //
   // Same real class of bug, same real fix, for DISPLAY: every call
   // through this function spins up a brand-new, independent WSL
   // shell -- it does NOT inherit whatever DISPLAY a person may have
   // manually `export`ed in their own separate interactive terminal.
   // ${DISPLAY:-:0} keeps an already-set DISPLAY if this shell
   // somehow has one, and otherwise defaults to :0 -- the real,
   // confirmed-working WSLg convention (not needed for non-X11
   // commands, but harmless to set unconditionally for all of them).
   QString soFullCommand = QString(
      "export PATH=\"$PATH:$HOME%1\"; export DISPLAY=\"${DISPLAY:-:0}\"; " )
      .arg( WSL_TOOLS_DIR_SUFFIX ) + soCommand;
   for ( const QString& soArg : aArgs ) {
      QString soEscaped = soArg;
      // Real, standard shell-safe single-quote escaping: close the
      // quote, emit an escaped literal quote, reopen the quote.
      soEscaped.replace( "'", "'\\''" );
      soFullCommand += " '" + soEscaped + "'";
   }

   // (0.37.5: "--exec".  Without it wsl.exe hands the whole command line to the account's default
   // shell first, which reads the "..." around our command as its own: $HOME and `date` in an
   // argument were replaced there, before bash saw the single quotes.  With --exec wsl.exe splits
   // the line by Windows' rules (CommandLineToArgvW), which are the ones QProcess writes by, and
   // starts bash itself.)
   QProcess process;
   process.start( "wsl.exe", QStringList() << "--exec" << "bash" << "-c" << soFullCommand );

   if ( !process.waitForStarted( 5000 ) ) {
      soStdErr = "Could not start wsl.exe -- is WSL installed on this machine?";
      return false;
   }
   if ( !process.waitForFinished( nTimeoutMs ) ) {
      // Real bug found and fixed here, found via a real user report
      // (Qt's own "QProcess: Destroyed while process is still
      // running" warning): kill() only requests termination -- it
      // doesn't block until the real OS process has actually exited.
      // Without waiting again afterward, this function returned
      // immediately, destroying the local real QProcess object while
      // the real wsl.exe process might still be in the middle of
      // shutting down. A real, bounded second wait gives it a real
      // chance to actually finish before this function returns.
      process.kill();
      process.waitForFinished( 2000 );
      soStdErr = "Command timed out after " + QString::number( nTimeoutMs ) + " ms.";
      return false;
   }

   soStdOut = QString::fromUtf8( process.readAllStandardOutput() );
   soStdErr = QString::fromUtf8( process.readAllStandardError() );
   return process.exitCode() == 0;
}

bool WslRunner :: bIsWslAvailable()
{
   QString soOut, soErr;
   return bRunCommand( "echo", QStringList() << "wsl_ok", soOut, soErr, 5000 )
          && soOut.trimmed() == "wsl_ok";
}

bool WslRunner :: bCheckToolExists( const QString& soCommand )
{
   QString soOut, soErr;
   // "command -v" is the real POSIX-standard way to check whether
   // something is runnable (found via PATH, or a given path is
   // itself executable) -- more portable across shells than relying
   // on a separate `which` binary being installed.
   const bool bOk = bRunCommand( "command", QStringList() << "-v" << soCommand,
                                 soOut, soErr, 5000 );
   return bOk && !soOut.trimmed().isEmpty();
}

bool WslRunner :: bIsX11Available()
{
   QString soOut, soErr;
   // "xset q" (query current X server settings) only succeeds with a
   // real, working connection to an actual X display -- unlike
   // bCheckToolExists("xset"), which would only confirm the xset
   // *binary* is installed, saying nothing about whether any server
   // is actually running or DISPLAY is configured correctly.
   return bRunCommand( "xset", QStringList() << "q", soOut, soErr, 5000 );
}

bool WslRunner :: bLaunchGuiApp( const QString& soCommand, const QStringList& aArgs,
                                const QString& soDisplay, QString& soErr )
{
   // Same real PATH-export reasoning as bRunCommand() above -- see
   // its own real comment. DISPLAY here uses the real, explicit
   // value the caller supplied (Xming's own real Windows-host
   // address, not WSLg's ":0" convention) rather than any default.
   QString soFullCommand = QString(
      "export PATH=\"$PATH:$HOME%1\"; export DISPLAY=\"%2\"; " )
      .arg( WSL_TOOLS_DIR_SUFFIX, soDisplay ) + soCommand;   // (CowKit 0.16.8: one .arg)
   for ( const QString& soArg : aArgs ) {
      QString soEscaped = soArg;
      soEscaped.replace( "'", "'\\''" );
      soFullCommand += " '" + soEscaped + "'";
   }

   // Real, deliberate use of startDetached() rather than start(): a
   // real GUI app's own window is meant to keep running independently
   // of this port's own process, not be tied to it or waited on.
   const bool bOk = QProcess::startDetached(
      "wsl.exe", QStringList() << "--exec" << "bash" << "-c" << soFullCommand );   // (0.37.5: see bRunCommand)
   if ( !bOk )
      soErr = "Could not start wsl.exe -- is WSL installed on this machine?";
   return bOk;
}

}   // namespace cowkit::originals
