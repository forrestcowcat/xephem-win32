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
/* Fifo_posix.cpp -- see Fifo_win32.h.  CowKit 0.38.08, requested by Forrest Cowcat. */
#include "Fifo_win32.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <thread>

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

namespace cowkit::motif::win32 {

namespace {

const wchar_t cls[] = L"CowKitXmFifo";
const UINT WM_LINE = WM_APP + 1;	/* lParam: a std::string *, for the receiver to delete */
const size_t kLongest = 64*1024;	/* of a line */

std::string
path (const std::wstring &name)
{
	std::string s ((size_t)WideCharToMultiByte (CP_UTF8, 0, name.c_str(), (int)name.size(), NULL, 0, NULL, NULL), 0);

	if (!s.empty())
	    WideCharToMultiByte (CP_UTF8, 0, name.c_str(), (int)name.size(), &s[0], (int)s.size(), NULL, NULL);
	if (s.find ('/') != std::string::npos)
	    return (s);
	for (const char *v : {"XDG_RUNTIME_DIR", "TMPDIR"})
	    if (const char *d = getenv (v))
		if (*d)
		    return (std::string (d) + "/" + s);
	return ("/tmp/" + s);
}

/* ours and a FIFO: in /tmp anybody can put something under that name */
int
openFifo (const std::string &file, int how)
{
	struct stat st;
	int fd = ::open (file.c_str(), how | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);

	if (fd >= 0 && (fstat (fd, &st) < 0 || !S_ISFIFO (st.st_mode) || st.st_uid != geteuid())) {
	    ::close (fd);
	    errno = EACCES;
	    fd = -1;
	}
	return (fd);
}

} // namespace

struct FifoIn::Impl {
    int fd = -1, stop[2] = {-1, -1};
    std::thread thread;
    HWND win = NULL;
    std::function<void (const std::string &)> got;

    static LRESULT CALLBACK proc (HWND w, UINT m, WPARAM wp, LPARAM l);
    void run (void);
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

/* the FIFO is open for writing here too, so that it does not end when a writer goes away */
void
FifoIn::Impl::run (void)
{
	std::string buf;
	struct pollfd f[2] = {{stop[0], POLLIN, 0}, {fd, POLLIN, 0}};

	for (;;) {
	    if (poll (f, 2, -1) < 0) {
		if (errno == EINTR)
		    continue;
		return;
	    }
	    if (f[0].revents || (f[1].revents & (POLLERR | POLLNVAL)))
		return;
	    char b[512];
	    ssize_t n = read (fd, b, sizeof(b));
	    if (n <= 0)
		continue;
	    buf.append (b, (size_t)n);
	    size_t e;
	    while ((e = buf.find ('\n')) != std::string::npos || buf.size() > kLongest) {
		std::string *s = new std::string (buf, 0, e);
		buf.erase (0, e == std::string::npos ? e : e+1);
		while (!s->empty() && (s->back() == '\r' || s->back() == ' '))
		    s->pop_back();
		if (s->empty() || !PostMessageW (win, WM_LINE, 0, reinterpret_cast<LPARAM>(s)))
		    delete s;
	    }
	}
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
	const std::string file = path (name);
	if (mkfifo (file.c_str(), 0600) < 0 && errno != EEXIST)
	    p->fd = -1;
	else
	    p->fd = openFifo (file, O_RDWR);
	if (p->fd >= 0 && pipe (p->stop) == 0) {
	    for (int fd : p->stop)
		fcntl (fd, F_SETFD, FD_CLOEXEC);
	    HINSTANCE inst = GetModuleHandleW (NULL);
	    ZeroMemory (&wc, sizeof(wc));
	    wc.lpfnWndProc = Impl::proc;
	    wc.hInstance = inst;
	    wc.lpszClassName = cls;
	    RegisterClassW (&wc);		/* again: harmless */
	    p->win = CreateWindowExW (0, cls, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, inst, NULL);
	    if (p->win) {
		SetWindowLongPtrW (p->win, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(p.get()));
		p->thread = std::thread (&Impl::run, p.get());
		return (true);
	    }
	}
	close();
	SetLastError (ERROR_ACCESS_DENIED);
	return (false);
}

void
FifoIn::close ()
{
	if (!p)
	    return;
	if (p->thread.joinable()) {
	    char c = 0;
	    while (::write (p->stop[1], &c, 1) < 0 && errno == EINTR)
		;
	    p->thread.join();
	}
	if (p->win) {
	    MSG m;
	    while (PeekMessageW (&m, p->win, WM_LINE, WM_LINE, PM_REMOVE))
		delete reinterpret_cast<std::string *>(m.lParam);
	    DestroyWindow (p->win);
	}
	for (int fd : {p->fd, p->stop[0], p->stop[1]})
	    if (fd >= 0)
		::close (fd);
	p.reset();
}

bool
FifoOut::ready (const std::wstring &name)
{
	if (h < 0)
	    h = openFifo (path (name), O_WRONLY);
	return (h >= 0);
}

bool
FifoOut::write (const std::string &s)
{
	if (h < 0)
	    return (false);
	/* the reader gone: SIGPIPE would end the program */
	struct sigaction off, was;
	memset (&off, 0, sizeof(off));
	off.sa_handler = SIG_IGN;
	sigaction (SIGPIPE, &off, &was);
	const ssize_t n = ::write (h, s.data(), s.size());
	sigaction (SIGPIPE, &was, NULL);
	if (n != (ssize_t)s.size()) {
	    close();
	    return (false);
	}
	return (true);
}

void
FifoOut::close ()
{
	if (h >= 0)
	    ::close (h);
	h = -1;
}

} // namespace cowkit::motif::win32
