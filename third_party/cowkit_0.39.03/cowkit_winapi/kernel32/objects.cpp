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
// Threads and events (W8, CowKit 0.38.08).  One lock for all of them: a program has a handful, and waiting for several
// at once is simple this way.
#include "../core/state.h"
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <system_error>
#include <thread>
using namespace yours;
namespace {
struct Object {
    bool thread{}, manual{true}, signalled{};
    DWORD code{259}; // STILL_ACTIVE
};
struct Kernel {
    std::mutex lock;
    std::condition_variable changed;
    std::map<HANDLE, std::shared_ptr<Object>> open;
    uintptr_t serial{0xa00000};
};
// Never destroyed: a thread that is still at work when the program ends may come by
Kernel &kernel() {
    static auto k = new Kernel;
    return *k;
}
HANDLE keep(Kernel &k, std::shared_ptr<Object> o) {
    auto h = HANDLE(k.serial += 4);
    k.open[h] = std::move(o);
    return h;
}
BOOL signal(HANDLE h, bool on) {
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    auto i = k.open.find(h);
    if (i == k.open.end() || i->second->thread) {
        error = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    i->second->signalled = on;
    if (on)
        k.changed.notify_all();
    return TRUE;
}
} // namespace
HANDLE CreateEventW(SECURITY_ATTRIBUTES *, BOOL manual, BOOL on, LPCWSTR name) {
    if (name)
        missing("events shared by name");
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    auto o = std::make_shared<Object>();
    o->manual = manual;
    o->signalled = on;
    return keep(k, o);
}
BOOL SetEvent(HANDLE h) { return signal(h, true); }
BOOL ResetEvent(HANDLE h) { return signal(h, false); }
HANDLE CreateThread(SECURITY_ATTRIBUTES *, SIZE_T, LPTHREAD_START_ROUTINE f, LPVOID p, DWORD flags, LPDWORD id) {
    if (!f || flags) {
        if (flags)
            missing("CreateThread flags");
        return nullptr;
    }
    auto &k = kernel();
    auto o = std::make_shared<Object>();
    o->thread = true;
    std::unique_lock<std::mutex> hold(k.lock);
    DWORD number = 0;
    try {
        std::thread([&k, o, f, p, &number] {
            {
                std::lock_guard<std::mutex> h(k.lock);
                number = GetCurrentThreadId();
                k.changed.notify_all();
            }
            auto r = f(p);
            std::lock_guard<std::mutex> h(k.lock);
            o->code = r;
            o->signalled = true;
            k.changed.notify_all();
        }).detach();
    } catch (const std::system_error &) {
        return nullptr;
    }
    k.changed.wait(hold, [&] { return number != 0; });
    if (id)
        *id = number;
    return keep(k, o);
}
BOOL GetExitCodeThread(HANDLE h, LPDWORD code) {
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    auto i = k.open.find(h);
    if (i == k.open.end() || !i->second->thread || !code)
        return FALSE;
    *code = i->second->code;
    return TRUE;
}
BOOL QueueUserWorkItem(LPTHREAD_START_ROUTINE f, LPVOID p, ULONG) {
    auto h = CreateThread(nullptr, 0, f, p, 0, nullptr);
    return h && CloseHandle(h);
}
DWORD WaitForMultipleObjects(DWORD n, const HANDLE *h, BOOL all, DWORD ms) {
    auto &k = kernel();
    std::unique_lock<std::mutex> hold(k.lock);
    std::vector<std::shared_ptr<Object>> o;
    for (DWORD i = 0; i < n; ++i) {
        auto at = k.open.find(h[i]);
        if (at == k.open.end()) {
            error = ERROR_INVALID_HANDLE;
            return WAIT_FAILED;
        }
        o.push_back(at->second); // it stays while we wait, whoever closes it
    }
    if (o.empty())
        return WAIT_FAILED;
    size_t first = 0;
    auto ready = [&] {
        size_t on = 0;
        for (size_t i = o.size(); i--;)
            if (o[i]->signalled) {
                ++on;
                first = i;
            }
        return all ? on == o.size() : on > 0;
    };
    if (ms == INFINITE)
        k.changed.wait(hold, ready);
    else if (!k.changed.wait_for(hold, std::chrono::milliseconds(ms), ready))
        return WAIT_TIMEOUT;
    for (size_t i = 0; i < o.size(); ++i) // an automatic event lets one through
        if ((all || i == first) && !o[i]->manual)
            o[i]->signalled = false;
    return all ? WAIT_OBJECT_0 : WAIT_OBJECT_0 + DWORD(first);
}
DWORD WaitForSingleObject(HANDLE h, DWORD ms) { return WaitForMultipleObjects(1, &h, FALSE, ms); }
BOOL CloseHandle(HANDLE h) {
    if (closeFile(h))
        return TRUE;
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    if (k.open.erase(h))
        return TRUE;
    error = ERROR_INVALID_HANDLE;
    return FALSE;
}
DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR to, DWORD room) {
    auto v = name ? std::getenv(name) : nullptr;
    if (!v) {
        error = ERROR_ENVVAR_NOT_FOUND;
        return 0;
    }
    auto n = DWORD(std::char_traits<char>::length(v));
    if (room <= n)
        return n + 1;
    std::copy(v, v + n + 1, to);
    return n;
}
DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR to, DWORD room) {
    char u[512];
    if (!name || !WideCharToMultiByte(CP_UTF8, 0, name, -1, u, sizeof u, nullptr, nullptr))
        return 0;
    auto v = std::getenv(u);
    if (!v) {
        error = ERROR_ENVVAR_NOT_FOUND;
        return 0;
    }
    auto n = DWORD(MultiByteToWideChar(CP_UTF8, 0, v, -1, nullptr, 0));
    if (room < n)
        return n;
    MultiByteToWideChar(CP_UTF8, 0, v, -1, to, int(room));
    return n - 1;
}
// ---- named pipes
static BOOL noPipes() {
    missing("named pipes");
    error = ERROR_NOT_SUPPORTED;
    return FALSE;
}
HANDLE CreateNamedPipeW(LPCWSTR, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, SECURITY_ATTRIBUTES *) {
    noPipes();
    return INVALID_HANDLE_VALUE;
}
BOOL ConnectNamedPipe(HANDLE, LPOVERLAPPED) { return noPipes(); }
BOOL DisconnectNamedPipe(HANDLE) { return noPipes(); }
BOOL SetNamedPipeHandleState(HANDLE, LPDWORD, LPDWORD, LPDWORD) { return noPipes(); }
BOOL GetOverlappedResult(HANDLE, LPOVERLAPPED, LPDWORD, BOOL) { return noPipes(); }
BOOL CancelIo(HANDLE) { return noPipes(); }
