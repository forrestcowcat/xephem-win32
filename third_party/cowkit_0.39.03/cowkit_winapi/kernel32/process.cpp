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
// The process, its threads, letters by the user's language, and what the C runtime of Windows adds (CowKit 0.38.09)
#include "../core/state.h"
#include <clocale>
#include <cstdarg>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <fstream>
#include <iterator>
#include "../include/msvcrt.h"
#include <process.h>
#include <pthread.h>
#include <sys/resource.h>
#include <system_error>
#include <thread>
#include <unistd.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
using namespace yours;
HANDLE GetCurrentProcess() { return HANDLE(intptr_t(-1)); }
HANDLE GetCurrentThread() { return HANDLE(intptr_t(-2)); }
DWORD GetCurrentProcessId() { return DWORD(::getpid()); }
void ExitProcess(UINT code) { std::exit(int(code)); }
BOOL SetThreadPriority(HANDLE h, int level) {
    if (h != GetCurrentThread()) {
        missing("SetThreadPriority of another thread");
        return FALSE;
    }
#ifdef __linux__
    // Upwards the system seldom lets a user go: no harm done
    ::setpriority(PRIO_PROCESS, id_t(::syscall(SYS_gettid)), std::clamp(-level * 5, -20, 19));
#endif
    return TRUE;
}
void GetSystemInfo(SYSTEM_INFO *s) {
    *s = {};
#if defined(__aarch64__)
    s->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_ARM64;
#elif defined(__x86_64__)
    s->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_AMD64;
#endif
    s->dwPageSize = DWORD(::sysconf(_SC_PAGESIZE));
    s->dwAllocationGranularity = 65536;
    s->dwNumberOfProcessors = std::max(1u, std::thread::hardware_concurrency());
    s->dwActiveProcessorMask = s->dwNumberOfProcessors >= 64 ? ~DWORD_PTR(0) : (DWORD_PTR(1) << s->dwNumberOfProcessors) - 1;
}
BOOL GetVersionExW(OSVERSIONINFOW *v) { // what programs of its time are glad about
    if (!v)
        return FALSE;
    v->dwMajorVersion = 10;
    v->dwMinorVersion = 0;
    v->dwBuildNumber = 19045;
    v->dwPlatformId = 2;
    v->szCSDVersion[0] = 0;
    return TRUE;
}
// By name between programs: NOT PORTED YET, each program is told it is the first
HANDLE CreateMutexW(SECURITY_ATTRIBUTES *, BOOL owned, LPCWSTR) {
    error = 0;
    return CreateEventW(nullptr, FALSE, !owned, nullptr);
}
BOOL ReleaseMutex(HANDLE h) { return SetEvent(h); }
LPWSTR GetCommandLineW() {
    static std::wstring line = [] {
        std::ifstream f("/proc/self/cmdline", std::ios::binary);
        const std::string all(std::istreambuf_iterator<char>(f), {});
        std::wstring s;
        for (size_t at = 0; at < all.size();) {
            auto end = std::min(all.find('\0', at), all.size());
            auto a = wideName(all.substr(at, end - at));
            s += (s.empty() ? L"\"" : L" \"") + a + L"\"";
            at = end + 1;
        }
        return s;
    }();
    return &line[0];
}
LANGID GetUserDefaultLangID() {
    for (auto name : {"LC_ALL", "LC_MESSAGES", "LANG"})
        if (auto v = std::getenv(name); v && *v) {
            const std::string s(v, 0, 2);
            static const std::pair<const char *, WORD> known[]{{"zh", LANG_CHINESE}, {"ja", LANG_JAPANESE}, {"ko", LANG_KOREAN}, {"de", 7}, {"fr", 12}, {"es", 10}, {"it", 16}, {"nl", 19}, {"ru", 25}, {"pt", 22}};
            for (auto &k : known)
                if (s == k.first)
                    return MAKELANGID(k.second, 1);
            break;
        }
    return MAKELANGID(LANG_ENGLISH, 1);
}
void OutputDebugStringW(LPCWSTR s) {
    if (std::getenv("YOURS_DEBUG") && s)
        std::fprintf(stderr, "%ls", s);
}
void OutputDebugStringA(LPCSTR s) {
    if (std::getenv("YOURS_DEBUG") && s)
        std::fputs(s, stderr);
}
// ---- letters
template <class T, class L> static int compare(const T *a, int n, const T *b, int m, L low) {
    if (!a || !b)
        return 0;
    const size_t x = n < 0 ? std::char_traits<T>::length(a) : size_t(n), y = m < 0 ? std::char_traits<T>::length(b) : size_t(m);
    for (size_t i = 0; i < x && i < y; ++i)
        if (auto p = low(a[i]), q = low(b[i]); p != q)
            return p < q ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
    return x == y ? CSTR_EQUAL : x < y ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
}
int CompareStringW(LCID, DWORD how, LPCWSTR a, int n, LPCWSTR b, int m) {
    if (!a || !b)
        return 0;
    return wordOrder(a, n < 0 ? std::wcslen(a) : size_t(n), b, m < 0 ? std::wcslen(b) : size_t(m), how & NORM_IGNORECASE) + CSTR_EQUAL;
}
int CompareStringA(LCID, DWORD how, LPCSTR a, int n, LPCSTR b, int m) {
    return compare(a, n, b, m, [&](char c) { return how & NORM_IGNORECASE && c >= 'A' && c <= 'Z' ? c + 32 : int(BYTE(c)); });
}
DWORD CharUpperBuffW(LPWSTR s, DWORD n) {
    for (DWORD i = 0; s && i < n; ++i)
        s[i] = wchar_t(std::towupper(wint_t(s[i])));
    return n;
}
DWORD CharLowerBuffW(LPWSTR s, DWORD n) {
    for (DWORD i = 0; s && i < n; ++i)
        s[i] = wchar_t(std::towlower(wint_t(s[i])));
    return n;
}
int lstrcmpA(LPCSTR a, LPCSTR b) { return CompareStringA(0, 0, a ? a : "", -1, b ? b : "", -1) - CSTR_EQUAL; }
int lstrcmpiA(LPCSTR a, LPCSTR b) { return CompareStringA(0, NORM_IGNORECASE, a ? a : "", -1, b ? b : "", -1) - CSTR_EQUAL; }
static int print(wchar_t *to, size_t n, const wchar_t *form, va_list v) { // %s is a wide text here
    if (!to)
        return -1;
    std::wstring f;
    for (auto p = form; p && *p; ++p) {
        f += *p;
        if (*p != L'%')
            continue;
        while (p[1] && !std::iswalpha(wint_t(p[1])) && p[1] != L'%')
            f += *++p;
        if (p[1] == L's')
            f += L'l';
        else if (p[1] == L'S') // the other kind
            ++p, f += L's';
        if (p[1] && f.back() != L's')
            f += *++p;
    }
    return std::vswprintf(to, n, f.c_str(), v);
}
#define Y_PRINT(n) \
    va_list v; \
    va_start(v, form); \
    int r = print(to, n, form, v); \
    va_end(v); \
    return r;
int wsprintfW(LPWSTR to, LPCWSTR form, ...) { Y_PRINT(1024) }
int swprintf(wchar_t *to, const wchar_t *form, ...) { Y_PRINT(size_t(1) << 20) }
int _snwprintf(wchar_t *to, size_t n, const wchar_t *form, ...) { Y_PRINT(n) }
wchar_t *_itow(int value, wchar_t *to, int base) {
    wchar_t back[40];
    int n = 0, at = 0;
    unsigned v = value < 0 && base == 10 ? 0u - unsigned(value) : unsigned(value);
    do
        back[n++] = L"0123456789abcdefghijklmnopqrstuvwxyz"[v % unsigned(base)];
    while (v /= unsigned(base));
    if (value < 0 && base == 10)
        to[at++] = L'-';
    while (n)
        to[at++] = back[--n];
    to[at] = 0;
    return to;
}
int _wtoi(const wchar_t *s) { return int(std::wcstol(s, nullptr, 10)); }
FILE *_wfopen(const wchar_t *file, const wchar_t *how) {
    return std::fopen(systemPath(file).c_str(), std::string(how, how + std::wcslen(how)).c_str());
}
int _wfopen_s(FILE **out, const wchar_t *file, const wchar_t *how) {
    *out = _wfopen(file, how);
    return *out ? 0 : 2;
}
// ---- <process.h>
uintptr_t _beginthread(void (*f)(void *), unsigned, void *p) {
    try {
        std::thread([f, p] { f(p); }).detach();
    } catch (const std::system_error &) {
        return uintptr_t(-1);
    }
    return 1;
}
uintptr_t _beginthreadex(void *, unsigned, unsigned (*f)(void *), void *p, unsigned flags, unsigned *id) {
    return uintptr_t(CreateThread(nullptr, 0, f, p, flags, id));
}
