/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// XlibInt.cpp -- cowkit_x11 (requested by Forrest Cowcat): XAddConnectionWatch, XFree, XProcessInternalConnection, _XAccessFile, _XAllocScratch, _XAllocTemp, _XCopyEventCookie, _XCreateMutex_fn, _XDefaultWireError, _XFetchEventCookie, _XFopenFile, _XFreeMutex_fn, _XFreeTemp, _XGetHostname, _XGetRequest, _XIsEventCookie, _XLockMutex_fn, _XOpenFile, _XRegisterInternalConnection, _XScreenOfWindow, _XSeqSyncFunction, _XSetLastRequestRead, _XUnknownCopyEventCookie, _XUnknownNativeEvent, _XUnknownWireEvent, _XUnknownWireEventCookie, _XUnlockMutex_fn, _XUnregisterInternalConnection, _XVIDtoVisual, _Xglobal_lock, _Xthread_self_fn, in place of libX11's XlibInt.c.
// libX11's internals other libX11 files call: scratch memory, files, the lock function pointers,
// the event-cookie hooks (no extensions: none), and what would talk to a server (nothing to do).
#include "../core/cowx11.h"

#if defined(WIN32)
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#endif

using namespace cowx11;

// environmentValue: core/state.cpp ([patched] qt3b_m3_01: moved there, now used by several files)

extern "C" {
// set by XInitThreads (libX11's locking.c); NULL: no locking. Declared here, not from locking.h,
// whose Xthreads.h would bring windows.h into this C++ file.
LockInfoPtr _Xglobal_lock = NULL;
void (*_XCreateMutex_fn)(LockInfoPtr) = NULL;
void (*_XFreeMutex_fn)(LockInfoPtr) = NULL;
void (*_XLockMutex_fn)(LockInfoPtr) = NULL;
void (*_XUnlockMutex_fn)(LockInfoPtr) = NULL;
unsigned long (*_Xthread_self_fn)(void) = NULL;   // xthread_t: pthread_t, or DWORD on Windows

void _XSeqSyncFunction(Display* dpy);

int XFree(void* data)
{
    Xfree(data);
    return 1;
}

char* _XAllocScratch(Display* dpy, unsigned long nbytes)
{
    if (nbytes > dpy->scratch_length) {
        Xfree(dpy->scratch_buffer);
        dpy->scratch_buffer = (char*)Xmalloc(nbytes);
        dpy->scratch_length = dpy->scratch_buffer ? nbytes : 0;
    }
    return dpy->scratch_buffer;
}

char* _XAllocTemp(Display* dpy, unsigned long nbytes)
{
    char* buf = _XAllocScratch(dpy, nbytes);
    dpy->scratch_buffer = NULL;
    dpy->scratch_length = 0;
    return buf;
}

void _XFreeTemp(Display* dpy, char* buf, unsigned long nbytes)
{
    Xfree(dpy->scratch_buffer);
    dpy->scratch_buffer = buf;
    dpy->scratch_length = nbytes;
}

// Windows only: elsewhere Xlibint.h makes these open(), fopen() (and access() is not used)
#if defined(WIN32)
int _XOpenFile(const char* path, int flags)
{
    // _sopen_s, shared (not the deprecated _open; and not exclusive, as _s file functions are by default)
    int fd = -1;
    if (_sopen_s(&fd, path, flags, _SH_DENYNO, _S_IREAD | _S_IWRITE) != 0)
        return -1;
    return fd;
}

void* _XFopenFile(const char* path, const char* mode)
{
    return _fsopen(path, mode, _SH_DENYNO);   // shared, as fopen; not the deprecated fopen
}

int _XAccessFile(const char* path)
{
    return path && _access(path, 4) == 0;      // 4: read
}
#endif

int _XGetHostname(char* buf, int maxlen)
{
    if (maxlen <= 0 || !buf)
        return 0;
    std::string h = environmentValue("COMPUTERNAME");
    if (h.empty()) h = environmentValue("HOSTNAME");
    if (h.empty()) h = "localhost";
    size_t n = h.size() < (size_t)maxlen - 1 ? h.size() : (size_t)maxlen - 1;
    memcpy(buf, h.data(), n);
    buf[n] = '\0';
    return (int)n;
}

Bool _XIsEventCookie(Display* dpy, XEvent* ev)
{
    (void)dpy; (void)ev;
    return False;
}

Bool _XFetchEventCookie(Display* dpy, XGenericEventCookie* ev)
{
    (void)dpy; (void)ev;
    return False;
}

Bool _XCopyEventCookie(Display* dpy, XGenericEventCookie* in, XGenericEventCookie* out)
{
    (void)dpy; (void)in; (void)out;
    return False;
}

Bool _XUnknownWireEvent(Display* dpy, XEvent* re, xEvent* event)
{
    (void)dpy; (void)re; (void)event;
    return False;
}

Bool _XUnknownWireEventCookie(Display* dpy, XGenericEventCookie* re, xEvent* event)
{
    (void)dpy; (void)re; (void)event;
    return False;
}

Bool _XUnknownCopyEventCookie(Display* dpy, XGenericEventCookie* in, XGenericEventCookie* out)
{
    (void)dpy; (void)in; (void)out;
    return False;
}

Status _XUnknownNativeEvent(Display* dpy, XEvent* re, xEvent* event)
{
    (void)dpy; (void)re; (void)event;
    return 0;
}

Bool _XDefaultWireError(Display* display, XErrorEvent* he, xError* we)
{
    (void)display; (void)he; (void)we;
    return True;
}

unsigned long _XSetLastRequestRead(Display* dpy, xGenericReply* rep)
{
    (void)rep;
    return dpy->last_request_read;
}

void _XSeqSyncFunction(Display* dpy)
{
    (void)dpy;
}

Status _XRegisterInternalConnection(Display* dpy, int fd, _XInternalConnectionProc callback, XPointer call_data)
{
    (void)dpy; (void)fd; (void)callback; (void)call_data;
    return 0;
}

void _XUnregisterInternalConnection(Display* dpy, int fd)
{
    (void)dpy; (void)fd;
}

Status XAddConnectionWatch(Display* dpy, XConnectionWatchProc callback, XPointer client_data)
{
    (void)dpy; (void)callback; (void)client_data;
    return 1;
}

void XProcessInternalConnection(Display* dpy, int fd)
{
    (void)dpy; (void)fd;
}

Screen* _XScreenOfWindow(Display* dpy, Window w)
{
    (void)w;
    return &dpy->screens[0];
}

Visual* _XVIDtoVisual(Display* dpy, VisualID id)
{
    for (int s = 0; s < dpy->nscreens; ++s) {
        Screen* sp = &dpy->screens[s];
        for (int d = 0; d < sp->ndepths; ++d)
            for (int v = 0; v < sp->depths[d].nvisuals; ++v)
                if (sp->depths[d].visuals[v].visualid == id)
                    return &sp->depths[d].visuals[v];
    }
    return nullptr;
}

// An X protocol request from libX11 code cowkit_x11 compiles as it is: there is no server to
// send it to. Its bytes go into a buffer nobody reads.
void* _XGetRequest(Display* dpy, CARD8 type, size_t len)
{
    COWX11_NOT_PORTED_YET("_XGetRequest (an X protocol request)");
    (void)type;
    static std::vector<char> buf;
    if (buf.size() < len + 16)
        buf.resize(len + 16);
    memset(buf.data(), 0, len);
    dpy->bufptr = dpy->buffer;
    dpy->request++;
    return buf.data();
}

}  // extern "C"
