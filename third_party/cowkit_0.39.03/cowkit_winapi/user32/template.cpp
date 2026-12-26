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
// Dialogs made from a template (CowKit 0.38.09): DIALOG and DIALOGEX, the class "#32770" with its DefDlgProcW, modal and
// modeless.  Dialog units come from the font the template asks for, as Windows does it.
#include "../kernel32/resources.h"
#include "controls.h"
#include <commctrl.h>
namespace yours {
namespace {
struct Dialog {
    DLGPROC proc{};
    HFONT font{};
    int unitX = 6, unitY = 13;
    INT_PTR result{};
    bool modal{}, ended{};
    WORD standard{}; // DM_SETDEFID
};
std::map<HWND, std::shared_ptr<Dialog>> dialogs;
std::shared_ptr<Dialog> dialog(HWND h) {
    auto i = dialogs.find(h);
    return i == dialogs.end() ? nullptr : i->second;
}
void units(Dialog &d) { // the mean width of the letters and the height of the line
    auto dc = GetDC(nullptr);
    auto old = d.font ? SelectObject(dc, d.font) : nullptr;
    TEXTMETRICW t{};
    SIZE z{};
    static const wchar_t all[] = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    if (GetTextMetricsW(dc, &t) && GetTextExtentPoint32W(dc, all, 52, &z)) {
        d.unitX = std::max(1, (int(z.cx) / 26 + 1) / 2);
        d.unitY = std::max(1, int(t.tmHeight));
    }
    if (old)
        SelectObject(dc, old);
    DeleteDC(dc);
}
bool answersItself(UINT m) { // the dialog procedure's answer is the message's
    return (m >= 0x132 && m <= 0x138) || m == WM_COMPAREITEM || m == WM_VKEYTOITEM || m == WM_CHARTOITEM || m == WM_QUERYDRAGICON ||
           m == WM_INITDIALOG;
}
LRESULT CALLBACK dialogClass(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto d = dialog(h);
    if (!d || !d->proc)
        return DefWindowProcW(h, m, a, b);
    SetWindowLongPtrW(h, DWLP_MSGRESULT, 0);
    auto r = d->proc(h, m, a, b);
    if (!get(h))
        return r;
    if (answersItself(m) && r)
        return r;
    if (r)
        return GetWindowLongPtrW(h, DWLP_MSGRESULT);
    return DefDlgProcW(h, 0x10000 | m, a, b); // it has been asked already
}
void needClass() {
    static bool done = false;
    if (done)
        return;
    done = true;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.lpszClassName = L"#32770";
    wc.lpfnWndProc = dialogClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.style = CS_DBLCLKS;
    RegisterClassExW(&wc);
}
HWND make(Reader r, HWND owner, DLGPROC proc, LPARAM param, bool modal) {
    needClass();
    DWORD style = r.dword(), ex, help = 0;
    const bool more = (style >> 16) == 0xffff && (style & 0xffff) == 1;
    if (more) {
        help = r.dword();
        ex = r.dword();
        style = r.dword();
    } else
        ex = r.dword();
    (void)help;
    const int count = int(r.word());
    int x = r.coord(), y = r.coord(), cx = r.coord(), cy = r.coord();
    uint32_t n = 0;
    std::wstring menu, cls, face;
    const bool byNumber = r.id(n, menu) && n;
    if (byNumber || !menu.empty())
        missing("dialog template with a menu");
    n = 0;
    if (r.id(n, cls) || !cls.empty())
        missing("dialog template with a class of its own");
    auto title = r.text();
    auto d = std::make_shared<Dialog>();
    if (style & DS_SETFONT) {
        const int points = int(r.word());
        int weight = FW_NORMAL;
        bool slant = false;
        if (more) {
            weight = int(r.word());
            auto w = r.word();
            slant = w & 255;
        }
        face = r.text();
        // MS Shell Dlg is a name for "the system's font for dialogs": here too
        const bool any = !lstrcmpiW(face.c_str(), L"MS Shell Dlg") || !lstrcmpiW(face.c_str(), L"MS Shell Dlg 2");
        d->font = CreateFontW(-MulDiv(points, 96, 72), 0, 0, 0, weight ? weight : FW_NORMAL, slant, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, 0, 0,
                              any ? L"" : face.c_str());
    }
    units(*d);
    auto X = [&](int v) { return MulDiv(v, d->unitX, 4); };
    auto Y = [&](int v) { return MulDiv(v, d->unitY, 8); };
    d->proc = proc;
    d->modal = modal;
    style |= WS_CLIPSIBLINGS;
    const bool child = style & WS_CHILD, shown = style & WS_VISIBLE;
    RECT box{0, 0, X(cx), Y(cy)};
    AdjustWindowRectEx(&box, style, FALSE, ex);
    const int wide = box.right - box.left, tall = box.bottom - box.top;
    POINT at{X(x), Y(y)};
    if (!child) {
        owner = owner ? GetAncestor(owner, GA_ROOT) : nullptr;
        if (owner && !(style & (DS_CENTER | DS_ABSALIGN)))
            ClientToScreen(owner, &at);
        auto all = platform::workArea(owner);
        if (style & DS_CENTER)
            at = {(all.left + all.right - wide) / 2, (all.top + all.bottom - tall) / 2};
        at.x = std::max(all.left, std::min(at.x, LONG(all.right - wide)));
        at.y = std::max(all.top, std::min(at.y, LONG(all.bottom - tall)));
    }
    auto h = CreateWindowExW(ex, L"#32770", title.c_str(), style & ~DWORD(WS_VISIBLE), at.x, at.y, wide, tall, owner, nullptr, HINSTANCE(1), nullptr);
    if (!h) {
        if (d->font)
            DeleteObject(d->font);
        return nullptr;
    }
    dialogs[h] = d; // the messages of CreateWindowExW have gone to DefWindowProcW: the procedure hears of WM_INITDIALOG first
    for (int i = 0; i < count && !r.done(); ++i) {
        r.align();
        DWORD s, e;
        if (more) {
            r.dword(); // its help
            e = r.dword();
            s = r.dword();
        } else {
            s = r.dword();
            e = r.dword();
        }
        int l = r.coord(), t = r.coord(), w = r.coord(), k = r.coord();
        uint32_t id = more ? r.dword() : r.word(), number = 0, picture = 0;
        std::wstring kind, text;
        if (r.id(number, kind)) {
            static const wchar_t *const known[]{L"Button", L"Edit", L"Static", L"ListBox", L"ScrollBar", L"ComboBox"};
            if (number < 0x80 || number > 0x85)
                continue;
            kind = known[number - 0x80];
        }
        const bool numbered = r.id(picture, text);
        auto extra = r.word();
        r.p += std::min<size_t>(extra, size_t(r.end - r.p));
        if (!get(h))
            break;
        auto c = CreateWindowExW(e | WS_EX_NOPARENTNOTIFY, kind.c_str(), numbered ? L"" : text.c_str(), s | WS_CHILD, X(l), Y(t), X(w), Y(k), h,
                                 HMENU(intptr_t(int32_t(more ? id : uint32_t(int16_t(id))))), HINSTANCE(1), nullptr);
        if (!c) {
            std::fprintf(stderr, "YOURS: a dialog wants a control of the class %ls\n", kind.c_str());
            continue;
        }
        if (d->font)
            SendMessageW(c, WM_SETFONT, WPARAM(d->font), FALSE);
        if (numbered && !lstrcmpiW(kind.c_str(), L"Static"))
            if (auto icon = LoadIconW(HINSTANCE(1), MAKEINTRESOURCEW(picture)))
                SendMessageW(c, STM_SETIMAGE, IMAGE_ICON, LPARAM(icon));
    }
    if (!get(h))
        return nullptr;
    auto first = nextTab(h, nullptr, false);
    const bool focus = proc && SendMessageW(h, WM_INITDIALOG, WPARAM(first), param);
    if (!get(h))
        return modal ? h : nullptr;
    if (!d->ended && (shown || modal))
        ShowWindow(h, SW_SHOW);
    if (get(h) && !d->ended && focus && !child) {
        first = nextTab(h, nullptr, false); // the program may have enabled others
        if (first) {
            SetFocus(first);
            if (SendMessageW(first, WM_GETDLGCODE, 0, 0) & DLGC_HASSETSEL)
                SendMessageW(first, EM_SETSEL, 0, -1);
        }
    }
    return h;
}
INT_PTR run(Reader r, HWND owner, DLGPROC proc, LPARAM param) {
    auto root = owner ? GetAncestor(owner, GA_ROOT) : nullptr;
    auto before = GetFocus();
    const bool off = root && IsWindowEnabled(root);
    if (GetCapture())
        ReleaseCapture();
    if (off)
        EnableWindow(root, FALSE);
    auto h = make(r, owner, proc, param, true);
    auto d = dialog(h);
    if (!h) {
        if (off)
            EnableWindow(root, TRUE);
        return -1;
    }
    bool quit = false;
    int code = 0;
    while (d && !d->ended && get(h)) {
        MSG m;
        auto got = GetMessageW(&m, nullptr, 0, 0);
        if (got <= 0) {
            quit = !got;
            code = int(m.wParam);
            break;
        }
        if (!IsDialogMessageW(h, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (off && get(root)) // before the dialog goes: or another program's window would come up
        EnableWindow(root, TRUE);
    auto result = d ? d->result : 0;
    if (get(h))
        DestroyWindow(h);
    if (before && get(before) && IsWindowVisible(before) && IsWindowEnabled(before))
        SetFocus(before);
    if (quit)
        PostQuitMessage(code);
    return result;
}
} // namespace
void dialogGone(HWND h) {
    auto i = dialogs.find(h);
    if (i == dialogs.end())
        return;
    if (i->second->font)
        DeleteObject(i->second->font);
    dialogs.erase(i);
}
} // namespace yours
using namespace yours;
LRESULT DefDlgProcW(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto d = dialog(h);
    const bool asked = m & 0x10000;
    m &= 0xffff;
    if (!asked && d && d->proc)
        return SendMessageW(h, m, a, b);
    switch (m) {
    case WM_ERASEBKGND: {
        auto brush = d && d->proc ? HBRUSH(d->proc(h, WM_CTLCOLORDLG, a, LPARAM(h))) : nullptr;
        RECT r{};
        GetClientRect(h, &r);
        FillRect(HDC(a), &r, brush ? brush : GetSysColorBrush(COLOR_BTNFACE));
        return TRUE;
    }
    case DM_GETDEFID:
        return d && d->standard ? MAKELRESULT(d->standard, DC_HASDEFID) : 0;
    case DM_SETDEFID:
        if (d)
            d->standard = WORD(a);
        return TRUE;
    case WM_CLOSE: // the X is Cancel
        if (auto c = GetDlgItem(h, IDCANCEL); c && !IsWindowEnabled(c)) {
            MessageBeep(0);
            return 0;
        }
        PostMessageW(h, WM_COMMAND, MAKEWPARAM(IDCANCEL, BN_CLICKED), LPARAM(GetDlgItem(h, IDCANCEL)));
        return 0;
    case WM_NEXTDLGCTL:
        if (b)
            SetFocus(HWND(a));
        else if (auto to = nextTab(h, GetFocus(), a != 0))
            SetFocus(to);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
HWND CreateDialogParamW(HINSTANCE m, LPCWSTR name, HWND owner, DLGPROC proc, LPARAM param) {
    auto r = resource(m, name, RT_DIALOG);
    return r ? make(Reader(*r), owner, proc, param, false) : nullptr;
}
INT_PTR DialogBoxParamW(HINSTANCE m, LPCWSTR name, HWND owner, DLGPROC proc, LPARAM param) {
    auto r = resource(m, name, RT_DIALOG);
    return r ? run(Reader(*r), owner, proc, param) : -1;
}
// a template in memory has no length; what is read is what its counts say
HWND CreateDialogIndirectParamW(HINSTANCE, const void *t, HWND owner, DLGPROC proc, LPARAM param) {
    return t ? make(Reader(t, 0x100000), owner, proc, param, false) : nullptr;
}
INT_PTR DialogBoxIndirectParamW(HINSTANCE, const void *t, HWND owner, DLGPROC proc, LPARAM param) {
    return t ? run(Reader(t, 0x100000), owner, proc, param) : -1;
}
BOOL EndDialog(HWND h, INT_PTR result) {
    auto d = dialog(h);
    if (!d)
        return FALSE;
    d->ended = true;
    d->result = result;
    if (IsWindowVisible(h)) {
        if (auto o = GetWindow(h, GW_OWNER); d->modal && o)
            EnableWindow(o, TRUE);
        ShowWindow(h, SW_HIDE);
    }
    PostMessageW(h, WM_NULL, 0, 0); // wakes the loop up
    return TRUE;
}
BOOL MapDialogRect(HWND h, LPRECT r) {
    auto d = dialog(h);
    if (!d || !r)
        return FALSE;
    *r = {MulDiv(r->left, d->unitX, 4), MulDiv(r->top, d->unitY, 8), MulDiv(r->right, d->unitX, 4), MulDiv(r->bottom, d->unitY, 8)};
    return TRUE;
}
LRESULT SendDlgItemMessageW(HWND h, int id, UINT m, WPARAM a, LPARAM b) {
    auto c = GetDlgItem(h, id);
    return c ? SendMessageW(c, m, a, b) : 0;
}
BOOL SetDlgItemTextW(HWND h, int id, LPCWSTR s) { return SetWindowTextW(GetDlgItem(h, id), s); }
UINT GetDlgItemTextW(HWND h, int id, LPWSTR to, int room) { return UINT(GetWindowTextW(GetDlgItem(h, id), to, room)); }
BOOL SetDlgItemInt(HWND h, int id, UINT v, BOOL sign) { return SetDlgItemTextW(h, id, (sign ? std::to_wstring(int(v)) : std::to_wstring(v)).c_str()); }
UINT GetDlgItemInt(HWND h, int id, BOOL *good, BOOL sign) {
    wchar_t t[40]{}, *end = t;
    GetDlgItemTextW(h, id, t, 40);
    auto v = std::wcstoll(t, &end, 10);
    bool ok = end != t && !*end && (sign ? v >= INT32_MIN && v <= INT32_MAX : v >= 0 && v <= UINT32_MAX);
    if (good)
        *good = ok;
    return ok ? UINT(v) : 0;
}
BOOL CheckDlgButton(HWND h, int id, UINT on) { return SendDlgItemMessageW(h, id, BM_SETCHECK, on, 0), GetDlgItem(h, id) != nullptr; }
UINT IsDlgButtonChecked(HWND h, int id) { return UINT(SendDlgItemMessageW(h, id, BM_GETCHECK, 0, 0)); }
BOOL CheckRadioButton(HWND h, int first, int last, int one) {
    for (int i = first; i <= last; ++i)
        CheckDlgButton(h, i, i == one);
    return TRUE;
}
HWND GetNextDlgTabItem(HWND h, HWND from, BOOL back) { return yours::nextTab(h, from, back != 0); }
