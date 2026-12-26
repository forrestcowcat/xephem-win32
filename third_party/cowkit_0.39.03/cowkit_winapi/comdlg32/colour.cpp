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
// ChooseColorW: a small dialog of ours, three sliders and the sixteen colours of the program (CowKit 0.38.09).
// FindTextW: a modeless one, as Windows' (WS_VISIBLE, the message FINDMSGSTRING to its owner).
#include "../user32/controls.h"
#include <commctrl.h>
#include <commdlg.h>
using namespace yours;
namespace {
struct Pick {
    COLORREF now;
    COLORREF *own;
    int result{-1};
};
enum { SLIDE = 100, NUMBER = 110 };
RECT basic(int i) { return {12 + i % 8 * 26, 12 + i / 8 * 24, 34 + i % 8 * 26, 32 + i / 8 * 24}; }
const RECT sample{232, 12, 300, 104};
COLORREF colour(const Pick &p, int i) {
    static const COLORREF some[]{0, 0x808080, 0x000080, 0x008080, 0x008000, 0x808000, 0x800000, 0x800080, 0xffffff, 0xc0c0c0, 0x0000ff, 0x00ffff, 0x00ff00, 0xffff00, 0xff0000, 0xff00ff};
    return i < 16 ? some[i] : p.own ? p.own[i - 16] : 0xffffff;
}
LRESULT CALLBACK pickProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto p = reinterpret_cast<Pick *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    auto show = [&](bool slides) {
        const int v[]{GetRValue(p->now), GetGValue(p->now), GetBValue(p->now)};
        for (int i = 0; i < 3; ++i) {
            if (slides)
                SendDlgItemMessageW(h, SLIDE + i, TBM_SETPOS, TRUE, v[i]);
            SetDlgItemInt(h, NUMBER + i, UINT(v[i]), FALSE);
        }
        InvalidateRect(h, &sample, FALSE);
    };
    switch (m) {
    case WM_NCCREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW *>(b)->lpCreateParams));
        return TRUE;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        auto d = BeginPaint(h, &ps);
        for (int i = 0; i < 32; ++i) {
            auto r = basic(i);
            fill(d, r, colour(*p, i));
            outline(d, r, colour(*p, i) == p->now ? 0 : 0xa0a0a0);
        }
        fill(d, sample, p->now);
        outline(d, sample, 0x808080);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        for (int i = 0; i < 32; ++i)
            if (inside(basic(i), SHORT(LOWORD(b)), SHORT(HIWORD(b)))) {
                p->now = colour(*p, i);
                show(true);
                InvalidateRect(h, nullptr, TRUE);
            }
        return 0;
    case WM_HSCROLL: {
        auto v = [&](int i) { return BYTE(SendDlgItemMessageW(h, SLIDE + i, TBM_GETPOS, 0, 0)); };
        p->now = RGB(v(0), v(1), v(2));
        show(false);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(a) == IDOK || LOWORD(a) == IDCANCEL)
            p->result = LOWORD(a) == IDOK;
        return 0;
    case WM_CLOSE:
        p->result = 0;
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
void classOf(LPCWSTR name, WNDPROC f) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.lpszClassName = name;
    wc.lpfnWndProc = f;
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc); // again: harmless
}
POINT middle(HWND owner, int w, int h) {
    RECT r{};
    if (!GetWindowRect(owner, &r))
        r = platform::workArea(nullptr);
    return {std::max(0, int(r.left + r.right - w) / 2), std::max(0, int(r.top + r.bottom - h) / 2)};
}
} // namespace
BOOL ChooseColorW(CHOOSECOLORW *c) {
    if (!c || c->lStructSize != sizeof *c)
        return FALSE;
    Pick p{c->Flags & CC_RGBINIT ? c->rgbResult & 0xffffff : 0, c->lpCustColors, -1};
    classOf(L"YOURS.Color", pickProc);
    auto root = c->hwndOwner ? GetAncestor(c->hwndOwner, GA_ROOT) : nullptr;
    auto at = middle(root, 312, 260);
    auto h = CreateWindowExW(WS_EX_DLGMODALFRAME, L"YOURS.Color", L"Color", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, at.x, at.y, 312, 260, root, nullptr, nullptr, &p);
    if (!h)
        return FALSE;
    static const wchar_t *const names[]{L"Red", L"Green", L"Blue"};
    const int v[]{GetRValue(p.now), GetGValue(p.now), GetBValue(p.now)};
    for (int i = 0; i < 3; ++i) {
        const int y = 116 + i * 32;
        CreateWindowExW(0, L"Static", names[i], WS_CHILD | WS_VISIBLE, 12, y + 4, 44, 20, h, nullptr, nullptr, nullptr);
        auto s = CreateWindowExW(0, TRACKBAR_CLASSW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_NOTICKS, 58, y, 200, 28, h, HMENU(intptr_t(SLIDE + i)), nullptr, nullptr);
        SendMessageW(s, TBM_SETRANGE, FALSE, MAKELPARAM(0, 255));
        SendMessageW(s, TBM_SETPOS, TRUE, v[i]);
        CreateWindowExW(0, L"Static", std::to_wstring(v[i]).c_str(), WS_CHILD | WS_VISIBLE | SS_RIGHT, 262, y + 4, 36, 20, h, HMENU(intptr_t(NUMBER + i)), nullptr, nullptr);
    }
    CreateWindowExW(0, L"Button", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 120, 222, 84, 28, h, HMENU(IDOK), nullptr, nullptr);
    CreateWindowExW(0, L"Button", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 214, 222, 84, 28, h, HMENU(IDCANCEL), nullptr, nullptr);
    const bool off = root && IsWindowEnabled(root);
    auto before = GetFocus();
    if (off)
        EnableWindow(root, FALSE);
    ShowWindow(h, SW_SHOW);
    SetFocus(GetDlgItem(h, SLIDE));
    while (p.result < 0 && get(h)) {
        MSG m;
        if (GetMessageW(&m, nullptr, 0, 0) <= 0) {
            PostQuitMessage(int(m.wParam));
            break;
        }
        if (!IsDialogMessageW(h, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (off && get(root))
        EnableWindow(root, TRUE);
    DestroyWindow(h);
    if (get(before) && IsWindowEnabled(before))
        SetFocus(before);
    if (p.result > 0)
        c->rgbResult = p.now;
    return p.result > 0;
}
// ---- Find
static LRESULT CALLBACK findProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto f = reinterpret_cast<FINDREPLACEW *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    auto tell = [&](DWORD what) {
        f->Flags = (f->Flags & ~DWORD(FR_FINDNEXT | FR_DIALOGTERM | FR_DOWN | FR_MATCHCASE | FR_WHOLEWORD)) | what | (IsDlgButtonChecked(h, 13) ? DWORD(FR_DOWN) : 0) |
                   (IsDlgButtonChecked(h, 11) ? DWORD(FR_MATCHCASE) : 0) | (IsDlgButtonChecked(h, 10) ? DWORD(FR_WHOLEWORD) : 0);
        SendMessageW(f->hwndOwner, RegisterWindowMessageW(FINDMSGSTRINGW), 0, LPARAM(f));
    };
    switch (m) {
    case WM_NCCREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW *>(b)->lpCreateParams));
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(a) == IDOK) {
            GetDlgItemTextW(h, 20, f->lpstrFindWhat, f->wFindWhatLen);
            tell(FR_FINDNEXT);
        } else if (LOWORD(a) == IDCANCEL)
            SendMessageW(h, WM_CLOSE, 0, 0);
        else if (LOWORD(a) == 20)
            EnableWindow(GetDlgItem(h, IDOK), GetWindowTextLengthW(GetDlgItem(h, 20)) > 0);
        return 0;
    case WM_CLOSE:
        tell(FR_DIALOGTERM);
        DestroyWindow(h);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
HWND FindTextW(FINDREPLACEW *f) {
    if (!f || f->lStructSize != sizeof *f || !f->lpstrFindWhat || !f->wFindWhatLen || !get(f->hwndOwner))
        return nullptr;
    classOf(L"YOURS.Find", findProc);
    auto at = middle(f->hwndOwner, 400, 122);
    auto h = CreateWindowExW(WS_EX_DLGMODALFRAME, L"YOURS.Find", L"Find", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, at.x, at.y, 400, 122, f->hwndOwner, nullptr, nullptr, f);
    if (!h)
        return nullptr;
    auto add = [&](LPCWSTR cls, LPCWSTR text, DWORD style, int x, int y, int w, int t, int id) {
        return CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, t, h, HMENU(intptr_t(id)), nullptr, nullptr);
    };
    add(L"Static", L"Fi&nd what:", 0, 10, 15, 72, 20, -1);
    auto edit = add(L"Edit", f->lpstrFindWhat, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 84, 12, 210, 24, 20);
    add(L"Button", L"Match &whole word only", BS_AUTOCHECKBOX | WS_TABSTOP, 10, 58, 180, 20, 10);
    add(L"Button", L"Match &case", BS_AUTOCHECKBOX | WS_TABSTOP, 10, 84, 160, 20, 11);
    add(L"Button", L"&Up", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 200, 70, 44, 20, 12);
    add(L"Button", L"&Down", BS_AUTORADIOBUTTON, 244, 70, 60, 20, 13);
    EnableWindow(add(L"Button", L"&Find Next", BS_DEFPUSHBUTTON | WS_GROUP | WS_TABSTOP, 306, 10, 84, 28, IDOK), *f->lpstrFindWhat != 0);
    add(L"Button", L"Cancel", WS_TABSTOP, 306, 44, 84, 28, IDCANCEL);
    CheckDlgButton(h, f->Flags & FR_DOWN ? 13 : 12, 1);
    CheckDlgButton(h, 11, (f->Flags & FR_MATCHCASE) != 0);
    CheckDlgButton(h, 10, (f->Flags & FR_WHOLEWORD) != 0);
    if (f->Flags & FR_ENABLEHOOK && f->lpfnHook)
        f->lpfnHook(h, WM_INITDIALOG, WPARAM(edit), LPARAM(f));
    ShowWindow(h, SW_SHOW);
    SetFocus(edit);
    return h;
}
