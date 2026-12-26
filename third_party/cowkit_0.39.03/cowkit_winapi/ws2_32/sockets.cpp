/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
// Winsock's part that is not the system's own (W8, CowKit 0.38.08): WSAAsyncSelect, a message when a socket has something.
#include "../core/state.h"
#include <cerrno>
#include <fcntl.h>
#include <poll.h>
#include <winsock2.h>
#include <sys/ioctl.h>
int ioctlsocket(int fd, long what, unsigned long *value) { // u_long is 32 bits on Windows, ours is not
    int v = value ? int(*value) : 0, r = ::ioctl(fd, (unsigned long)what, &v);
    if (!r && value && what == long(FIONREAD))
        *value = (unsigned long)v;
    return r;
}
using namespace yours;
namespace {
struct Watch {
    int fd;
    HWND h;
    UINT m;
    long events;
    bool listening{}, closed{};
    int told{};     // bytes there when the last FD_READ went out ...
    uint64_t at{};  // ... and when.  The same number again: most likely the program left them there, and Windows would
                    // not say it twice; but they can be new ones just as many, so it is said again, after a while
};
std::vector<Watch> watches;
constexpr int awhile = 100;
bool quiet(const Watch &w) { // it was told, and nothing seems to have changed
    int n = 0;
    if (w.listening) // the program may leave a caller waiting
        return w.told && GetTickCount64() < w.at + awhile;
    return w.told && GetTickCount64() < w.at + awhile && !::ioctl(w.fd, FIONREAD, &n) && n == w.told;
}
} // namespace
int WSAStartup(WORD version, WSADATA *d) {
    if (d) {
        *d = {};
        d->wVersion = d->wHighVersion = version;
    }
    return 0;
}
int WSACleanup() { return 0; }
int WSAGetLastError() { return errno; }
void WSASetLastError(int e) { errno = e; }
int WSAAsyncSelect(SOCKET s, HWND h, UINT m, long events) {
    watches.erase(std::remove_if(watches.begin(), watches.end(), [&](const Watch &w) { return w.fd == s; }), watches.end());
    if (!events)
        return 0;
    if (!get(h)) {
        errno = EINVAL;
        return SOCKET_ERROR;
    }
    if (events & ~long(FD_READ | FD_ACCEPT | FD_CLOSE))
        missing("WSAAsyncSelect: FD_CONNECT, FD_WRITE");
    int flags = fcntl(s, F_GETFL);
    if (flags < 0 || fcntl(s, F_SETFL, flags | O_NONBLOCK) < 0) // as Windows does
        return SOCKET_ERROR;
    int on = 0;
    socklen_t n = sizeof on;
    getsockopt(s, SOL_SOCKET, SO_ACCEPTCONN, &on, &n);
    watches.push_back({s, h, m, events, on != 0});
    return 0;
}
std::vector<int> yours::socketFds() {
    std::vector<int> v;
    for (auto &w : watches)
        if (!w.closed && !quiet(w) && !waiting(w.h, w.m, WPARAM(w.fd)))
            v.push_back(w.fd);
    return v;
}
int yours::socketWait() {
    for (auto &w : watches)
        if (!w.closed && quiet(w))
            return awhile;
    return -1;
}
void yours::postSockets() {
    if (watches.empty())
        return;
    watches.erase(std::remove_if(watches.begin(), watches.end(), [](const Watch &w) { return !get(w.h); }), watches.end());
    for (auto &w : watches) {
        if (w.closed || waiting(w.h, w.m, WPARAM(w.fd)))
            continue;
        pollfd p{w.fd, POLLIN, 0};
        if (::poll(&p, 1, 0) <= 0)
            continue;
        if (p.revents & POLLNVAL) { // closed by the program without a word to us
            w.closed = true;
            continue;
        }
        if (w.listening) {
            if (quiet(w))
                continue;
            if (w.events & FD_ACCEPT)
                post(w.h, w.m, WPARAM(w.fd), MAKELPARAM(FD_ACCEPT, 0));
            w.told = 1;
            w.at = GetTickCount64();
            continue;
        }
        int n = 0;
        ::ioctl(w.fd, FIONREAD, &n);
        if (n > 0) {
            if (quiet(w))
                continue;
            if (w.events & FD_READ)
                post(w.h, w.m, WPARAM(w.fd), MAKELPARAM(FD_READ, 0));
            w.told = n;
            w.at = GetTickCount64();
            continue;
        }
        w.told = 0;
        // readable with nothing to read: the other side has closed it, or broken it off
        char c;
        auto got = ::recv(w.fd, &c, 1, MSG_PEEK | MSG_DONTWAIT);
        if (got > 0 || (got < 0 && (errno == EAGAIN || errno == EINTR)))
            continue;
        w.closed = true;
        if (w.events & FD_CLOSE)
            post(w.h, w.m, WPARAM(w.fd), MAKELPARAM(FD_CLOSE, got < 0 ? errno : 0));
    }
}
