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
/* Fifo_win32.cpp: see Fifo_win32.h.  CowKit 0.37.35.16, requested by Forrest Cowcat.
 * A thread waits for the writers; what they write goes to the program's thread as messages of a window
 * that is not shown.
 */
#include "Fifo_win32.h"

#include <process.h>

#ifndef PIPE_REJECT_REMOTE_CLIENTS
#define PIPE_REJECT_REMOTE_CLIENTS 0x00000008
#endif

namespace cowkit::motif::win32 {

namespace {

const wchar_t cls[] = L"CowKitXmFifo";
const UINT WM_LINE = WM_APP + 1;	/* lParam: a std::string *, for the receiver to delete */
const size_t kLongest = 64*1024;	/* of a line */

std::wstring
path (const std::wstring &name)
{
	return (L"\\\\.\\pipe\\" + name);
}

} // namespace

struct FifoIn::Impl {
    HANDLE pipe = INVALID_HANDLE_VALUE, stop = NULL, thread = NULL;
    HWND win = NULL;
    std::function<void (const std::string &)> got;

    static LRESULT CALLBACK proc (HWND w, UINT m, WPARAM wp, LPARAM l);
    static unsigned __stdcall run (void *me);
    bool wait (OVERLAPPED &o, DWORD &n);
    void lines (std::string &buf, bool all);
};

LRESULT CALLBACK
FifoIn::Impl::proc (HWND w, UINT m, WPARAM wp, LPARAM l)
{
	if (m == WM_LINE) {
	    std::unique_ptr<std::string> s (reinterpret_cast<std::string *>(l));
	    Impl *me = reinterpret_cast<Impl *>(GetWindowLongPtrW (w, GWLP_USERDATA));
	    if (me && me->got) {
		std::function<void (const std::string &)> f = me->got;	/* it may close us */
		f (*s);
	    }
	    return (0);
	}
	return (DefWindowProcW (w, m, wp, l));
}

/* wait for what was begun; false: failed, or close () */
bool
FifoIn::Impl::wait (OVERLAPPED &o, DWORD &n)
{
	HANDLE h[2] = {stop, o.hEvent};

	if (WaitForMultipleObjects (2, h, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) {
	    CancelIo (pipe);
	    (void) GetOverlappedResult (pipe, &o, &n, TRUE);
	    return (false);
	}
	return (GetOverlappedResult (pipe, &o, &n, FALSE) != 0);
}

/* the whole lines of buf go to the program; all: the rest too */
void
FifoIn::Impl::lines (std::string &buf, bool all)
{
	size_t e;

	while ((e = buf.find ('\n')) != std::string::npos || (all && !buf.empty()) || buf.size() > kLongest) {
	    std::string *s = new std::string (buf, 0, e);
	    buf.erase (0, e == std::string::npos ? e : e+1);
	    while (!s->empty() && (s->back() == '\r' || s->back() == ' '))
		s->pop_back();
	    if (s->empty() || !PostMessageW (win, WM_LINE, 0, reinterpret_cast<LPARAM>(s)))
		delete s;
	}
}

unsigned __stdcall
FifoIn::Impl::run (void *arg)
{
	Impl *me = static_cast<Impl *>(arg);
	OVERLAPPED o;
	char b[512];
	DWORD n = 0;

	ZeroMemory (&o, sizeof(o));
	o.hEvent = CreateEventW (NULL, TRUE, FALSE, NULL);
	while (o.hEvent && WaitForSingleObject (me->stop, 0) == WAIT_TIMEOUT) {
	    /* a writer */
	    std::string buf;
	    ResetEvent (o.hEvent);
	    BOOL ok = ConnectNamedPipe (me->pipe, &o);
	    if (!ok) {
		DWORD e = GetLastError();
		if (e == ERROR_IO_PENDING)
		    ok = me->wait (o, n);
		else if (e == ERROR_PIPE_CONNECTED)
		    ok = TRUE;
		else if (e == ERROR_NO_DATA)	/* came and went */
		    ok = TRUE;
		else if (WaitForSingleObject (me->stop, 200) != WAIT_TIMEOUT)
		    break;
	    }
	    /* what it writes, until it closes */
	    while (ok) {
		ResetEvent (o.hEvent);
		n = 0;
		ok = ReadFile (me->pipe, b, sizeof(b), &n, &o);
		if (!ok && GetLastError() == ERROR_IO_PENDING)
		    ok = me->wait (o, n);
		if (ok) {
		    buf.append (b, n);
		    me->lines (buf, false);
		}
	    }
	    me->lines (buf, true);
	    DisconnectNamedPipe (me->pipe);
	}
	if (o.hEvent)
	    CloseHandle (o.hEvent);
	return (0);
}

FifoIn::FifoIn () = default;

FifoIn::~FifoIn ()
{
	close();
}

bool
FifoIn::open (const std::wstring &name, const std::function<void (const std::string &)> &got)
{
	WNDCLASSW wc;

	if (p)
	    return (true);
	p.reset (new Impl);
	p->got = got;
	p->pipe = CreateNamedPipeW (path (name).c_str(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
	    PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 0, 4096, 0, NULL);
	DWORD e = GetLastError();
	if (p->pipe != INVALID_HANDLE_VALUE) {
	    HINSTANCE inst = GetModuleHandleW (NULL);
	    ZeroMemory (&wc, sizeof(wc));
	    wc.lpfnWndProc = Impl::proc;
	    wc.hInstance = inst;
	    wc.lpszClassName = cls;
	    RegisterClassW (&wc);		/* again: harmless */
	    p->win = CreateWindowExW (0, cls, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, inst, NULL);
	    p->stop = CreateEventW (NULL, TRUE, FALSE, NULL);
	    if (p->win && p->stop) {
		SetWindowLongPtrW (p->win, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(p.get()));
		p->thread = reinterpret_cast<HANDLE>(_beginthreadex (NULL, 0, Impl::run, p.get(), 0, NULL));
	    }
	    e = GetLastError();
	    if (p->thread)
		return (true);
	}
	close();
	SetLastError (e);
	return (false);
}

void
FifoIn::close ()
{
	if (!p)
	    return;
	if (p->thread) {
	    SetEvent (p->stop);
	    WaitForSingleObject (p->thread, INFINITE);
	    CloseHandle (p->thread);
	}
	if (p->win) {
	    MSG m;
	    while (PeekMessageW (&m, p->win, WM_LINE, WM_LINE, PM_REMOVE))
		delete reinterpret_cast<std::string *>(m.lParam);
	    DestroyWindow (p->win);
	}
	if (p->stop)
	    CloseHandle (p->stop);
	if (p->pipe != INVALID_HANDLE_VALUE)
	    CloseHandle (p->pipe);
	p.reset();
}

bool
FifoOut::ready (const std::wstring &name)
{
	if (h == INVALID_HANDLE_VALUE) {
	    h = CreateFileW (path (name).c_str(), GENERIC_WRITE, 0, NULL, OPEN_EXISTING, SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, NULL);
	    if (h != INVALID_HANDLE_VALUE) {
		DWORD mode = PIPE_READMODE_BYTE | PIPE_NOWAIT;	/* a reader that does not read must not stop us */
		(void) SetNamedPipeHandleState (h, &mode, NULL, NULL);
	    }
	}
	return (h != INVALID_HANDLE_VALUE);
}

bool
FifoOut::write (const std::string &s)
{
	DWORD n = 0;

	if (h == INVALID_HANDLE_VALUE)
	    return (false);
	if (!WriteFile (h, s.data(), (DWORD)s.size(), &n, NULL)) {
	    close();
	    return (false);
	}
	return (true);
}

void
FifoOut::close ()
{
	if (h != INVALID_HANDLE_VALUE)
	    CloseHandle (h);
	h = INVALID_HANDLE_VALUE;
}

} // namespace cowkit::motif::win32
