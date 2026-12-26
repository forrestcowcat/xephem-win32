/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
/* Fifo_win32.h: what a Motif program does with a FIFO and XtAppAddInput, for a native Windows program,
 * which has no FIFOs in the file system: named pipes, \\.\pipe\NAME.  CowKit 0.37.35.16, requested by
 * Forrest Cowcat.
 *
 * In: other programs write lines to the pipe, for instance  echo RA:1 Dec:0.5 > \\.\pipe\NAME  in a command
 * window, one after the other; the program is told each line in its own thread, from its message loop.
 * Out: as a FIFO opened with O_WRONLY|O_NONBLOCK, it can only be opened while someone reads: the reading
 * program makes the pipe.  Only from this computer.
 *
 * 0.38.08, requested by Forrest Cowcat: Linux and Android (on YOURS) have the FIFOs themselves, Fifo_posix.cpp.  A NAME
 * with a / in it is the file; others are in $XDG_RUNTIME_DIR (else $TMPDIR, /tmp).  In makes the file if it is not there.
 */
#ifndef COWKIT_MOTIF_XM_FIFO_WIN32_H
#define COWKIT_MOTIF_XM_FIFO_WIN32_H

#include <windows.h>

#include <functional>
#include <memory>
#include <string>

namespace cowkit::motif::win32 {

class FifoIn
{
    public:
	FifoIn ();
	~FifoIn ();
	FifoIn (const FifoIn &) = delete;
	FifoIn &operator= (const FifoIn &) = delete;

	/* start listening.  false: another program has this pipe (GetLastError) */
	bool open (const std::wstring &name, const std::function<void (const std::string &line)> &got);
	void close (void);
	bool isOpen (void) const { return (p != nullptr); }

    private:
	struct Impl;
	std::unique_ptr<Impl> p;
};

class FifoOut
{
    public:
	FifoOut () = default;
	~FifoOut () { close(); }
	FifoOut (const FifoOut &) = delete;
	FifoOut &operator= (const FifoOut &) = delete;

	/* true: someone reads; stays open, harmless if it is already */
	bool ready (const std::wstring &name);
	/* false: the reader has gone; closed then */
	bool write (const std::string &s);
	void close (void);

    private:
#ifdef _WIN32
	HANDLE h = INVALID_HANDLE_VALUE;
#else
	int h = -1;
#endif
};

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_FIFO_WIN32_H */
