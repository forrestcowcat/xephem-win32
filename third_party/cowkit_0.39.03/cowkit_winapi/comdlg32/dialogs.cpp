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
// The system's file dialog, by GetOpenFileNameW's rules (W8, CowKit 0.38.08); printing.
#include "../core/state.h"
#include <commdlg.h>
using namespace yours;
namespace {
DWORD trouble{};
BOOL ask(OPENFILENAMEW *o, bool save) {
    trouble = 0;
    if (!o || o->lStructSize != sizeof *o) {
        trouble = CDERR_STRUCTSIZE;
        return FALSE;
    }
    if (o->Flags & ~DWORD(OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_OVERWRITEPROMPT | OFN_EXPLORER))
        missing("GetOpenFileNameW flags");
    platform::FileAsk a{};
    a.owner = GetAncestor(o->hwndOwner, GA_ROOT);
    a.title = o->lpstrTitle ? o->lpstrTitle : L"";
    a.folder = o->lpstrInitialDir ? wideName(systemPath(o->lpstrInitialDir)) : L"";
    a.name = o->lpstrFile ? wideName(systemPath(o->lpstrFile)) : L"";
    a.extension = o->lpstrDefExt ? o->lpstrDefExt : L"";
    for (auto p = o->lpstrFilter; p && *p;) {
        std::wstring name = p;
        p += name.size() + 1;
        std::wstring what = p;
        p += what.size() + 1;
        a.filters.push_back({name, what});
    }
    a.filter = std::max(0, std::min(int(o->nFilterIndex), int(a.filters.size())) - 1);
    a.save = save;
    a.overwrite = o->Flags & OFN_OVERWRITEPROMPT;
    std::wstring path;
    // As a dialog of ours: the window it belongs to waits
    auto owner = get(a.owner) && IsWindowEnabled(a.owner) ? a.owner : nullptr;
    auto focus = GetFocus();
    if (owner)
        EnableWindow(owner, FALSE);
    auto r = platform::chooseFile(a, path);
    if (r == platform::Answer::Impossible)
        r = chooseHere(a, path);
    if (get(owner)) {
        EnableWindow(owner, TRUE);
        SetFocus(get(focus) && IsWindowEnabled(focus) ? focus : owner);
    }
    if (r == platform::Answer::Impossible)
        trouble = CDERR_INITIALIZATION;
    if (r != platform::Answer::Chosen)
        return FALSE;
    auto slash = path.rfind(L'/'), dot = path.rfind(L'.');
    size_t at = slash == path.npos ? 0 : slash + 1;
    if (save && !a.extension.empty() && (dot == path.npos || dot < at)) {
        dot = path.size();
        path += L'.' + a.extension;
    }
    if (!o->lpstrFile || path.size() + 2 >= o->nMaxFile) {
        trouble = FNERR_BUFFERTOOSMALL;
        return FALSE;
    }
    {
        int u = WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string s(size_t(u), 0);
        WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, &s[0], u, nullptr, nullptr);
        s.pop_back();
        const auto before = path.size();
        path = shownPath(s); // with a drive where the program wants one
        at += path.size() - before;
        if (dot != path.npos)
            dot += path.size() - before;
    }
    std::copy(path.c_str(), path.c_str() + path.size() + 1, o->lpstrFile);
    o->nFileOffset = WORD(at);
    o->nFileExtension = WORD(dot == path.npos || dot < at ? 0 : dot + 1);
    o->nFilterIndex = DWORD(a.filters.empty() ? 0 : a.filter + 1);
    if (o->lpstrFileTitle && o->nMaxFileTitle)
        lstrcpynW(o->lpstrFileTitle, path.c_str() + at, int(o->nMaxFileTitle));
    return TRUE;
}
int noPrinter() {
    missing("printing");
    error = ERROR_NOT_SUPPORTED;
    return -1;
}
} // namespace
BOOL GetOpenFileNameW(OPENFILENAMEW *o) { return ask(o, false); }
BOOL GetSaveFileNameW(OPENFILENAMEW *o) { return ask(o, true); }
DWORD CommDlgExtendedError() { return trouble; }
BOOL PrintDlgW(PRINTDLGW *) {
    noPrinter();
    trouble = CDERR_INITIALIZATION;
    return FALSE;
}
int StartDocW(HDC, const DOCINFOW *) { return noPrinter(); }
int EndDoc(HDC) { return noPrinter(); }
int AbortDoc(HDC) { return noPrinter(); }
int StartPage(HDC) { return noPrinter(); }
int EndPage(HDC) { return noPrinter(); }
