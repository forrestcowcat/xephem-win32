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
// shlwapi (CowKit 0.38.09)
#include "../core/state.h"
#include <cstring>
#include <cwctype>
#include <shlwapi.h>
using namespace yours;
// c:\a\very\long\name.x -> c:\a\...\name.x, at most room letters with the 0
BOOL PathCompactPathExW(LPWSTR to, LPCWSTR from, UINT room, DWORD) {
    if (!to || !from || !room)
        return FALSE;
    std::wstring s = from;
    if (s.size() >= room) {
        auto cut = s.find_last_of(L"\\/");
        auto last = cut == s.npos ? s : s.substr(cut);
        const size_t most = room - 1;
        if (last.size() + 3 >= most) {
            last = cut == s.npos ? s : s.substr(cut + 1);
            s = most > 3 ? last.substr(0, most - 3) + L"..." : std::wstring(most, L'.');
            if (last.size() <= most)
                s = last;
        } else
            s = s.substr(0, most - last.size() - 3) + L"..." + last;
    }
    std::copy_n(s.c_str(), s.size() + 1, to);
    return TRUE;
}
BOOL PathCompactPathExA(LPSTR to, LPCSTR from, UINT room, DWORD f) {
    std::vector<wchar_t> w(room + 1);
    return from && PathCompactPathExW(w.data(), wideName(from).c_str(), room, f) &&
           WideCharToMultiByte(CP_ACP, 0, w.data(), -1, to, int(room), nullptr, nullptr);
}
template <class T, class F> static BOOL trim(T *s, const T *what, F has) {
    if (!s || !what)
        return FALSE;
    size_t n = std::char_traits<T>::length(s), a = 0, b = n;
    while (a < b && has(what, s[a]))
        ++a;
    while (b > a && has(what, s[b - 1]))
        --b;
    std::memmove(s, s + a, (b - a) * sizeof(T));
    s[b - a] = 0;
    return b - a != n;
}
BOOL StrTrimW(LPWSTR s, LPCWSTR what) {
    return trim(s, what, [](const wchar_t *w, wchar_t c) { return std::wcschr(w, c) != nullptr; });
}
BOOL StrTrimA(LPSTR s, LPCSTR what) {
    return trim(s, what, [](const char *w, char c) { return std::strchr(w, c) != nullptr; });
}
int StrCmpW(LPCWSTR a, LPCWSTR b) { return lstrcmpW(a, b); }
int StrCmpIW(LPCWSTR a, LPCWSTR b) { return lstrcmpiW(a, b); }
LPWSTR StrStrW(LPCWSTR s, LPCWSTR what) { return s && what && *what ? const_cast<LPWSTR>(std::wcsstr(s, what)) : nullptr; }
LPWSTR StrStrIW(LPCWSTR s, LPCWSTR what) {
    if (!s || !what || !*what)
        return nullptr;
    const auto n = int(std::wcslen(what));
    for (; *s; ++s)
        if (StrIsIntlEqualW(FALSE, s, what, n))
            return const_cast<LPWSTR>(s);
    return nullptr;
}
BOOL StrIsIntlEqualW(BOOL capitals, LPCWSTR a, LPCWSTR b, int n) {
    for (; n > 0; --n, ++a, ++b) {
        if (capitals ? *a != *b : std::towlower(wint_t(*a)) != std::towlower(wint_t(*b)))
            return FALSE;
        if (!*a)
            break;
    }
    return TRUE;
}
LPWSTR PathFindFileNameW(LPCWSTR s) {
    auto last = s;
    for (auto p = s; p && *p; ++p)
        if ((*p == L'\\' || *p == L'/' || *p == L':') && p[1] && p[1] != L'\\' && p[1] != L'/')
            last = p + 1;
    return const_cast<LPWSTR>(last);
}
LPWSTR PathFindExtensionW(LPCWSTR s) {
    if (!s)
        return nullptr;
    const wchar_t *dot{}, *p = s;
    for (; *p; ++p)
        dot = *p == L'.' ? p : *p == L'\\' || *p == L'/' || *p == L' ' ? nullptr : dot;
    return const_cast<LPWSTR>(dot ? dot : p);
}
