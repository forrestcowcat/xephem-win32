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
// The few functions of kernel32 (CowKit 0.38.06).  WCHAR is 4 bytes here: one letter is always one WCHAR.
#include "../core/state.h"
#include <chrono>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <mutex>
using namespace yours;
namespace fs = std::filesystem;
namespace {
// CP_ACP is UTF-8 on Linux and Android
bool known(UINT page) {
    if (page == CP_UTF8 || page == CP_ACP || page == 28591 || page == 1252 || page == CP_OEMCP)
        return true;
    missing("code page");
    error = ERROR_INVALID_PARAMETER;
    return false;
}
template<class S, class C> int give(const S &s, C *to, int room) {
    if (!room)
        return int(s.size());
    if (!to || int(s.size()) > room) {
        error = ERROR_INSUFFICIENT_BUFFER;
        return 0;
    }
    std::copy(s.begin(), s.end(), to);
    return int(s.size());
}
} // namespace
int MultiByteToWideChar(UINT page, DWORD, LPCSTR s, int n, LPWSTR to, int room) {
    if (!s || !n || !known(page))
        return 0;
    const size_t size = n < 0 ? std::char_traits<char>::length(s) + 1 : size_t(n); // -1: with the 0 at its end
    std::wstring out;
    for (size_t i = 0; i < size;) {
        auto b = static_cast<unsigned char>(s[i++]);
        if (b < 0x80 || page == 28591 || page == 1252) {
            out += wchar_t(b);
            continue;
        }
        int more = b < 0xc2 ? -1 : b < 0xe0 ? 1 : b < 0xf0 ? 2 : b < 0xf5 ? 3 : -1;
        uint32_t v = more > 0 ? b & (0x3fu >> more) : 0;
        for (int k = 0; k < more; ++k) {
            if (i >= size || (static_cast<unsigned char>(s[i]) & 0xc0) != 0x80) {
                more = -1;
                break;
            }
            v = v << 6 | (static_cast<unsigned char>(s[i++]) & 0x3f);
        }
        bool good = more > 0 && v <= 0x10ffff && !(v >= 0xd800 && v < 0xe000) && v >= (more == 1 ? 0x80u : more == 2 ? 0x800u : 0x10000u);
        out += good ? wchar_t(v) : L'\xfffd';
    }
    return give(out, to, room);
}
int WideCharToMultiByte(UINT page, DWORD, LPCWSTR s, int n, LPSTR to, int room, LPCSTR other, BOOL *used) {
    if (!s || !n || !known(page))
        return 0;
    const size_t size = n < 0 ? std::wcslen(s) + 1 : size_t(n);
    const bool one = page == 28591 || page == 1252;
    std::string out;
    if (used)
        *used = FALSE;
    for (size_t i = 0; i < size; ++i) {
        auto v = uint32_t(s[i]);
        if (one) {
            if (v > 255 && used)
                *used = TRUE;
            out += v < 256 ? char(v) : other ? *other : '?';
            continue;
        }
        if (v > 0x10ffff || (v >= 0xd800 && v < 0xe000))
            v = 0xfffd;
        if (v < 0x80)
            out += char(v);
        else if (v < 0x800) {
            out += char(0xc0 | v >> 6);
            out += char(0x80 | (v & 63));
        } else {
            if (v < 0x10000)
                out += char(0xe0 | v >> 12);
            else {
                out += char(0xf0 | v >> 18);
                out += char(0x80 | (v >> 12 & 63));
            }
            out += char(0x80 | (v >> 6 & 63));
            out += char(0x80 | (v & 63));
        }
    }
    return give(out, to, room);
}
int lstrlenW(LPCWSTR s) { return s ? int(std::wcslen(s)) : 0; }
// The order of a dictionary, as Windows': signs, digits, letters; capitals count only where all else is equal, and then
// the small letter is first (CowKit 0.38.09; before: by the numbers of the letters, "Zebra" before "apple")
int yours::wordOrder(const wchar_t *a, size_t n, const wchar_t *b, size_t m, bool same) {
    auto place = [](wchar_t c) { return (std::iswalpha(wint_t(c)) ? 0x4000000u : std::iswdigit(wint_t(c)) ? 0x2000000u : 0u) + uint32_t(std::towlower(wint_t(c))); };
    int tie = 0;
    for (size_t i = 0; i < n && i < m; ++i) {
        if (a[i] == b[i])
            continue;
        const auto p = place(a[i]), q = place(b[i]);
        if (p != q)
            return p < q ? -1 : 1;
        if (!tie && !same)
            tie = std::iswlower(wint_t(a[i])) ? -1 : 1;
    }
    return n == m ? tie : n < m ? -1 : 1;
}
int lstrcmpW(LPCWSTR a, LPCWSTR b) { return wordOrder(a ? a : L"", a ? std::wcslen(a) : 0, b ? b : L"", b ? std::wcslen(b) : 0, false); }
int lstrcmpiW(LPCWSTR a, LPCWSTR b) { return wordOrder(a ? a : L"", a ? std::wcslen(a) : 0, b ? b : L"", b ? std::wcslen(b) : 0, true); }
LPWSTR lstrcpynW(LPWSTR to, LPCWSTR s, int n) {
    if (!to || !s || n <= 0)
        return nullptr;
    while (--n && *s)
        *to++ = *s++;
    *to = 0;
    return to;
}
int MulDiv(int a, int b, int c) {
    if (!c)
        return -1;
    int64_t p = int64_t(a) * b, d = c;
    if (d < 0) {
        p = -p;
        d = -d;
    }
    auto r = (p + (p < 0 ? -d / 2 : d / 2)) / d;
    return r > INT32_MAX || r < INT32_MIN ? -1 : int(r);
}
DWORD GetCurrentThreadId() {
    static std::mutex lock;
    static DWORD count = 0;
    thread_local DWORD mine = 0;
    if (!mine) {
        std::lock_guard<std::mutex> hold(lock);
        mine = ++count;
    }
    return mine;
}
BOOL QueryPerformanceCounter(LARGE_INTEGER *p) {
    if (p)
        p->QuadPart = std::chrono::duration_cast<std::chrono::nanoseconds>(
                          std::chrono::steady_clock::now().time_since_epoch()).count();
    return p != nullptr;
}
BOOL QueryPerformanceFrequency(LARGE_INTEGER *p) {
    if (p)
        p->QuadPart = 1000000000;
    return p != nullptr;
}
void InitializeCriticalSection(CRITICAL_SECTION *c) { c->lock = new std::recursive_mutex; }
void DeleteCriticalSection(CRITICAL_SECTION *c) {
    delete static_cast<std::recursive_mutex *>(c->lock);
    c->lock = nullptr;
}
void EnterCriticalSection(CRITICAL_SECTION *c) { static_cast<std::recursive_mutex *>(c->lock)->lock(); }
void LeaveCriticalSection(CRITICAL_SECTION *c) { static_cast<std::recursive_mutex *>(c->lock)->unlock(); }
