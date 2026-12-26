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
// The clipboard (one format, Unicode text) and the Global* memory it is handed over in (W6, CowKit 0.38.04).
#include "../core/state.h"
#include <cstdlib>
#include <cstring>
namespace {
using namespace yours;
std::map<HGLOBAL, SIZE_T> blocks;
bool opened{}, emptied{}, fresh{};
HWND opener{}, owner{};
HGLOBAL held{};          // the clipboard's: GetClipboardData's caller only reads it
std::wstring ours, sent; // our last text as the program gave it, and as the system got it
void drop() {
    if (held)
        GlobalFree(held);
    held = nullptr;
}
HGLOBAL block(const std::wstring &s) {
    auto g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * sizeof(wchar_t));
    if (g)
        std::memcpy(GlobalLock(g), s.c_str(), (s.size() + 1) * sizeof(wchar_t));
    return g;
}
} // namespace
// A handle is the memory's own address, movable or not: GlobalLock has nothing to do but to look it up
HGLOBAL GlobalAlloc(UINT flags, SIZE_T n) {
    auto p = flags & GMEM_ZEROINIT ? std::calloc(1, n ? n : 1) : std::malloc(n ? n : 1);
    if (p)
        blocks[HGLOBAL(p)] = n;
    return HGLOBAL(p);
}
HGLOBAL GlobalFree(HGLOBAL g) {
    if (!blocks.erase(g))
        return g;
    std::free(g);
    return nullptr;
}
LPVOID GlobalLock(HGLOBAL g) { return blocks.count(g) ? g : nullptr; }
BOOL GlobalUnlock(HGLOBAL) { return FALSE; } // not locked any more
SIZE_T GlobalSize(HGLOBAL g) {
    auto i = blocks.find(g);
    return i == blocks.end() ? 0 : i->second;
}
BOOL OpenClipboard(HWND h) {
    if (opened && opener != h)
        return FALSE;
    opened = true;
    opener = h;
    return TRUE;
}
BOOL EmptyClipboard() {
    if (!opened)
        return FALSE;
    drop();
    owner = opener;
    ours.clear();
    emptied = fresh = true;
    return TRUE;
}
HANDLE SetClipboardData(UINT format, HANDLE data) {
    if (!opened)
        return nullptr;
    if (format != CF_UNICODETEXT || !data) {
        missing("clipboard format other than Unicode text");
        return nullptr;
    }
    auto p = static_cast<const wchar_t *>(GlobalLock(HGLOBAL(data)));
    if (!p)
        return nullptr;
    auto most = GlobalSize(HGLOBAL(data)) / sizeof(wchar_t), n = SIZE_T(0);
    while (n < most && p[n])
        ++n;
    ours.assign(p, n);
    if (held != HGLOBAL(data))
        drop();
    held = HGLOBAL(data);
    emptied = false;
    fresh = true;
    return data;
}
HANDLE GetClipboardData(UINT format) {
    if (!opened || format != CF_UNICODETEXT)
        return nullptr;
    if (fresh) // set since the clipboard was opened
        return emptied ? nullptr : held;
    auto s = platform::pasteText();
    if (s.empty())
        return nullptr;
    if (s == sent) {
        if (!held)
            held = block(ours);
        return held;
    }
    drop();
    std::wstring t;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\n' && (!i || s[i - 1] != L'\r'))
            t += L'\r';
        t += s[i];
    }
    return held = block(t);
}
BOOL CloseClipboard() {
    if (!opened)
        return FALSE;
    if (fresh) {
        sent.clear();
        for (size_t i = 0; i < ours.size(); ++i)
            if (ours[i] != L'\r' || i + 1 == ours.size() || ours[i + 1] != L'\n')
                sent += ours[i];
        platform::copyText(sent);
    }
    opened = emptied = fresh = false;
    opener = nullptr;
    return TRUE;
}
BOOL IsClipboardFormatAvailable(UINT format) {
    if (format != CF_UNICODETEXT)
        return FALSE;
    return opened && fresh ? !emptied : !platform::pasteText().empty();
}
HWND GetClipboardOwner() { return get(owner) && platform::pasteText() == sent ? owner : nullptr; }
