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
// ShellExecuteW, the verb "open" (W8, CowKit 0.38.08).
#include "../core/state.h"
#include <cstdlib>
#include <cstring>
#include <shellapi.h>
#include <shlobj.h>
using namespace yours;
HINSTANCE ShellExecuteW(HWND, LPCWSTR verb, LPCWSTR what, LPCWSTR arguments, LPCWSTR, INT) {
    auto answer = [](uintptr_t n) { return HINSTANCE(n); }; // more than 32: done
    if (!what || !*what)
        return answer(SE_ERR_FNF);
    if ((verb && lstrcmpiW(verb, L"open")) || (arguments && *arguments)) {
        missing("ShellExecuteW with another verb than open, or with arguments");
        return answer(SE_ERR_NOASSOC);
    }
    return answer(platform::openWith(std::wcsstr(what, L"://") ? std::wstring(what) : wideName(systemPath(what))) ? 42 : SE_ERR_NOASSOC);
}
// ---- folders (CowKit 0.38.09).  An ITEMIDLIST of ours is a file name behind the two bytes of its length
static ITEMIDLIST *idOf(const std::wstring &path) {
    const auto n = (path.size() + 1) * sizeof(wchar_t);
    auto p = static_cast<ITEMIDLIST *>(std::malloc(n + 8));
    if (p) {
        p->cb = WORD(std::min<size_t>(n, 65535));
        std::memcpy(reinterpret_cast<char *>(p) + 4, path.c_str(), n);
    }
    return p;
}
LPITEMIDLIST SHBrowseForFolderW(BROWSEINFOW *b) {
    if (!b)
        return nullptr;
    platform::FileAsk a{};
    a.owner = GetAncestor(b->hwndOwner, GA_ROOT);
    a.title = b->lpszTitle ? b->lpszTitle : L"";
    a.directory = true;
    auto owner = get(a.owner) && IsWindowEnabled(a.owner) ? a.owner : nullptr;
    auto focus = GetFocus();
    if (owner)
        EnableWindow(owner, FALSE);
    std::wstring path;
    auto r = platform::chooseFile(a, path);
    if (r == platform::Answer::Impossible)
        r = chooseHere(a, path);
    if (get(owner)) {
        EnableWindow(owner, TRUE);
        SetFocus(get(focus) && IsWindowEnabled(focus) ? focus : owner);
    }
    if (r != platform::Answer::Chosen)
        return nullptr;
    if (b->pszDisplayName)
        lstrcpynW(b->pszDisplayName, path.substr(path.rfind(L'/') + 1).c_str(), 260);
    return idOf(path);
}
BOOL SHGetPathFromIDListW(LPCITEMIDLIST p, LPWSTR to) {
    if (!p || !to)
        return FALSE;
    std::wstring path = reinterpret_cast<const wchar_t *>(reinterpret_cast<const char *>(p) + 4);
    auto shown = shownPath(systemPath(path.c_str()));
    lstrcpynW(to, shown.c_str(), 260);
    return shown.size() < 260;
}
namespace {
struct Malloc final : IMalloc {
    HRESULT QueryInterface(REFIID, void **p) override { return p ? *p = nullptr, E_NOINTERFACE : E_POINTER; }
    ULONG AddRef() override { return 1; }
    ULONG Release() override { return 1; }
    void *Alloc(SIZE_T n) override { return std::malloc(n); }
    void *Realloc(void *p, SIZE_T n) override { return std::realloc(p, n); }
    void Free(void *p) override { std::free(p); }
};
}
HRESULT SHGetMalloc(IMalloc **p) {
    static Malloc one;
    if (!p)
        return E_POINTER;
    *p = &one;
    return S_OK;
}
void SHChangeNotify(LONG, UINT, LPCVOID, LPCVOID) {}
UINT DragQueryFileW(HDROP, UINT, LPWSTR, UINT) { return 0; } // WM_DROPFILES: NOT PORTED YET, it never comes
BOOL DragQueryPoint(HDROP, POINT *) { return FALSE; }
void DragFinish(HDROP) {}
void DragAcceptFiles(HWND, BOOL) { missing("files dropped on a window"); }
