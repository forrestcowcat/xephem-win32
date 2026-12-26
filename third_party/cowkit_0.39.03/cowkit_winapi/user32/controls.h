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
#pragma once
#include "../core/state.h"

namespace yours {
enum class Kind { Button, Label, Bar, List, Edit, Combo, Table, Header, Tip, Meter, Status, Slide, Tree, Popup };
struct Control {
    std::shared_ptr<struct ListState> list;
    std::shared_ptr<struct EditState> edit;
    std::shared_ptr<struct ComboState> combo;
    std::shared_ptr<struct TableState> table;
    std::shared_ptr<struct TipState> tip;
    std::shared_ptr<struct MeterState> meter;
    std::shared_ptr<struct SlideState> slide;
    std::shared_ptr<struct TreeState> tree;
    std::shared_ptr<struct FootState> foot; // the status bar
    Kind kind{};
    HFONT font{};
    HBITMAP bitmap{};
    HICON icon{};
    bool grey{}; // BST_INDETERMINATE
    std::function<void(HWND, HDC)> draw; // Kind::Popup
    bool checked{}, pressed{}, armed{}, space{};
};
inline RECT client(HWND h) {
    RECT r{};
    GetClientRect(h, &r);
    return r;
}
inline void redraw(HWND h) { InvalidateRect(h, nullptr, FALSE); }
inline void notify(HWND h, int code) {
    if (auto w = get(h); w && !w->dying && w->parent)
        SendMessageW(w->parent, WM_COMMAND, MAKEWPARAM(w->cid, code), LPARAM(h));
}
inline void fill(HDC dc, RECT r, COLORREF color) {
    if (empty(r)) return;
    auto b = CreateSolidBrush(color);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
inline void outline(HDC dc, RECT r, COLORREF color) {
    if (empty(r)) return;
    auto b = CreateSolidBrush(color);
    FrameRect(dc, &r, b);
    DeleteObject(b);
}
inline bool inside(RECT r, int x, int y) {
    return x >= r.left && y >= r.top && x < r.right && y < r.bottom;
}
LRESULT barProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
int scrollLimit(const SCROLLINFO &);
LRESULT listProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT editProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT comboProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT tableProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT headerProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT tipProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT slideProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT treeProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT footProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
LRESULT meterProc(HWND,UINT,WPARAM,LPARAM,Control&,HDC);
HBRUSH listColours(HWND asks, HWND whom, HDC, COLORREF &ink); // WM_CTLCOLORLISTBOX, with Windows' own where nobody says
void bevel(HDC, RECT, bool);
void drawIcon(HDC, int x, int y, HICON);
}
