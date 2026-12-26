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
// CowKit 0.16.8: moved from the Consed Qt port (29.2.5.64, WslRunner.h), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// ---------------------------------------------------------------------
// WslRunner -- real infrastructure for invoking Linux binaries (the
// user's own legitimately-obtained cross_match/phrap/phd2fasta) via
// Windows Subsystem for Linux. This is the foundation other features
// (Add New Reads, Miniassembly, Assembly View's sequence-similarity
// curves -- all of which genuinely depend on cross_match/phrap, not
// something this port can reasonably reimplement) will build on.
//
// NOT reverse-engineering or reimplementing cross_match/phrap
// themselves -- this only shells out to the real, unmodified
// binaries the user already has rights to run, the same way the real
// Consed's own addNewReads.cpp/miniassembly.cpp do on Linux (via
// execvp()/fork(), confirmed by inspecting the user's own compiled
// consed_linux64bit binary) -- just routed through WSL as the
// Windows-side equivalent of "a Unix shell to run these in."
// ---------------------------------------------------------------------
#ifndef COWKIT_ORIGINALS_PROCESS_WSLRUNNER_QT_H
#define COWKIT_ORIGINALS_PROCESS_WSLRUNNER_QT_H

#include <QString>
#include <QStringList>

namespace cowkit::originals {

class WslRunner {
public:
   // CowKit 0.16.8: the folder under the WSL home ($HOME) that every command below finds
   // on its PATH (after the PATH it already has): "/tools" (Consed's ~/tools) unless the
   // program sets another, e.g. setToolsFolder( "/myapp/bin" ).  Not thread-safe: set it
   // once at start.
   static void setToolsFolder( const QString& soFolderUnderHome );
   static QString soToolsFolder();

   // Converts a native Windows path ("C:\Users\x\edit_dir\y.ace") to
   // its real WSL-mounted equivalent ("/mnt/c/Users/x/edit_dir/y.ace")
   // -- the standard, documented WSL convention (drive letter
   // lowercased, prefixed with /mnt/, backslashes to forward slashes).
   // Needed because cross_match/phrap etc. are real Linux binaries
   // that only understand Linux-style paths -- a raw Windows path
   // handed to them would just fail to open.
   static QString soWindowsPathToWsl( const QString& soWindowsPath );

   // True if `wsl.exe` itself launches and responds at all -- this is
   // a check on WSL as a whole, separate from whether any SPECIFIC
   // tool (cross_match etc.) is actually installed/reachable within
   // it (see bCheckToolExists()).
   static bool bIsWslAvailable();

   // True if the named command (e.g. "cross_match", or a full WSL
   // path to a specific copy of it) can actually be found/run inside
   // WSL -- real check, not an assumption. Real Consed's own
   // addNewReads.cpp has an equivalent real check
   // (bCheckThatAllExecutablesExist()) before it ever tries to use
   // these tools; this is the same idea.
   static bool bCheckToolExists( const QString& soCommand );

   // True if a real X11 display is actually reachable inside WSL --
   // distinct from "is some X11 package installed" (that alone
   // doesn't mean a server is running/DISPLAY is configured
   // correctly). Runs a real command that only succeeds with an
   // actual working X connection (`xset q`), not just a package
   // presence check like bCheckToolExists() does.
   //
   // Real, confirmed dependency: `xset` itself is part of the
   // x11-xserver-utils package -- separate from x11-apps (which
   // provides xclock/xeyes etc.). A machine with x11-apps installed
   // and genuinely working X11 will still fail this check if
   // x11-xserver-utils isn't also installed -- not a connectivity
   // problem, just a missing package, confirmed by direct testing.
   static bool bIsX11Available();

   // Runs soCommand with aArgs inside WSL, waiting (up to
   // nTimeoutMs) for it to finish. Returns true only if the process
   // actually launched AND exited with code 0 -- soStdOut/soStdErr
   // are filled with whatever the real tool actually printed, real
   // output, not synthesized.
   static bool bRunCommand( const QString& soCommand, const QStringList& aArgs,
                           QString& soStdOut, QString& soStdErr,
                           int nTimeoutMs = 30000 );

   // Launches soCommand with aArgs inside WSL as a real, detached,
   // long-running GUI process (real ContigWin/Motif windows, meant
   // to stay open indefinitely) -- unlike bRunCommand(), this never
   // waits for the process to finish, since a real GUI app isn't
   // expected to exit on its own. soDisplay is the real X11 DISPLAY
   // value to export before launching -- deliberately an explicit
   // parameter here, not a hardcoded "${DISPLAY:-:0}" default like
   // bRunCommand() uses (that default is specifically WSLg's own
   // convention; a real third-party X server like Xming, running on
   // the Windows side, needs a real, reachable Windows-host address
   // instead, which varies by the user's own WSL networking setup
   // and can't be guessed here). Returns true only if the process
   // genuinely launched (real QProcess::startDetached() success);
   // this says nothing about whether the launched program goes on
   // to run correctly (e.g. a real but wrong DISPLAY value would
   // still "launch successfully" and then fail to show a window).
   static bool bLaunchGuiApp( const QString& soCommand, const QStringList& aArgs,
                             const QString& soDisplay, QString& soErr );
};

}   // namespace cowkit::originals

#endif
