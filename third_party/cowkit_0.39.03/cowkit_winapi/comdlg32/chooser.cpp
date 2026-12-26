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
// The choice of a file or a folder drawn by YOURS itself (CowKit 0.38.09): only where the system has no dialog to offer,
// neither zenity nor kdialog on Linux, and on a desktop of our own.
#include "../core/backend.h"
#include "../user32/controls.h"
#include <commctrl.h>
#include <cwctype>
#include <filesystem>
namespace fs = std::filesystem;
namespace yours {
namespace {
enum { PLACE = 100, UP, LIST, NAME, KIND };
struct Choice {
    platform::FileAsk &ask;
    fs::path at, chosen;
    struct Entry { std::wstring name; bool folder; };
    std::vector<Entry> entries;
    int result{-1};
};
bool fits(const wchar_t *p, const wchar_t *s) { // * and ?, capitals or not
    for (; *p; ++p, ++s) {
        if (*p == L'*') {
            while (*p == L'*')
                ++p;
            if (!*p)
                return true;
            for (; *s; ++s)
                if (fits(p, s))
                    return true;
            return false;
        }
        if (!*s || (*p != L'?' && std::towlower(wint_t(*p)) != std::towlower(wint_t(*s))))
            return false;
    }
    return !*s;
}
bool wanted(const Choice &c, const std::wstring &name) {
    if (c.ask.filters.empty())
        return true;
    auto all = c.ask.filters[size_t(c.ask.filter)].second + L';';
    for (size_t from = 0, to; (to = all.find(L';', from)) != all.npos; from = to + 1) {
        auto one = all.substr(from, to - from);
        while (!one.empty() && one[0] == L' ')
            one.erase(0, 1);
        if (one == L"*.*" || (!one.empty() && fits(one.c_str(), name.c_str())))
            return true;
    }
    return false;
}
void fillList(HWND h, Choice &c) {
    c.entries.clear();
    std::error_code e;
    for (fs::directory_iterator i(c.at, fs::directory_options::skip_permission_denied, e), end; !e && i != end; i.increment(e)) {
        std::error_code f;
        auto name = wideName(i->path().filename().string());
        const bool folder = i->is_directory(f);
        if (name.empty() || name[0] == L'.' || (!folder && (c.ask.directory || !wanted(c, name))))
            continue;
        c.entries.push_back({name, folder});
    }
    std::sort(c.entries.begin(), c.entries.end(), [](auto &a, auto &b) {
        const int d = lstrcmpiW(a.name.c_str(), b.name.c_str());
        return a.folder != b.folder ? a.folder : d ? d < 0 : a.name < b.name;
    });
    SetDlgItemTextW(h, PLACE, wideName(c.at.string()).c_str());
    auto list = GetDlgItem(h, LIST);
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (auto &x : c.entries)
        SendMessageW(list, LB_ADDSTRING, 0, LPARAM((x.folder ? L"[" + x.name + L"]" : x.name).c_str()));
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(list, nullptr, TRUE);
}
std::wstring typed(HWND h, int id) {
    std::wstring s(size_t(GetWindowTextLengthW(GetDlgItem(h, id))) + 1, 0);
    s.resize(size_t(GetDlgItemTextW(h, id, &s[0], int(s.size()))));
    return s;
}
void go(HWND h, Choice &c, const fs::path &to) {
    std::error_code e;
    auto p = fs::weakly_canonical(to, e);
    if (e || !fs::is_directory(p, e))
        return;
    c.at = p;
    fillList(h, c);
    SetFocus(GetDlgItem(h, NAME));
}
void accept(HWND h, Choice &c) {
    auto name = typed(h, NAME);
    std::error_code e;
    if (name.empty()) {
        if (c.ask.directory) {
            c.chosen = c.at;
            c.result = 1;
        }
        return;
    }
    const fs::path p = c.at / fs::path(systemPath(name.c_str()));
    if (fs::is_directory(p, e)) {
        SetDlgItemTextW(h, NAME, L"");
        go(h, c, p);
        return;
    }
    if (c.ask.directory)
        return;
    const bool there = fs::exists(p, e);
    if (!c.ask.save && !there) {
        MessageBoxW(h, (name + L"\nFile not found.").c_str(), GetWindowTextLengthW(h) ? typed(h, 0).c_str() : L"Open", MB_OK | MB_ICONWARNING);
        return;
    }
    if (c.ask.save && c.ask.overwrite && there && MessageBoxW(h, (name + L" already exists.\nDo you want to replace it?").c_str(), L"Save As", MB_YESNO | MB_ICONWARNING) != IDYES)
        return;
    c.chosen = p;
    c.result = 1;
}
LRESULT CALLBACK chooseProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto c = reinterpret_cast<Choice *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (m) {
    case WM_NCCREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW *>(b)->lpCreateParams));
        return TRUE;
    case WM_SIZE:
        if (GetDlgItem(h, KIND)) {
            const int w = SHORT(LOWORD(b)), t = SHORT(HIWORD(b));
            MoveWindow(GetDlgItem(h, PLACE), 10, 14, w - 110, 20, TRUE);
            MoveWindow(GetDlgItem(h, UP), w - 90, 9, 80, 28, TRUE);
            MoveWindow(GetDlgItem(h, LIST), 10, 46, w - 20, t - 128, TRUE);
            MoveWindow(GetDlgItem(h, NAME), 10, t - 72, w - 200, 26, TRUE);
            MoveWindow(GetDlgItem(h, KIND), 10, t - 38, w - 200, 200, TRUE);
            MoveWindow(GetDlgItem(h, IDOK), w - 180, t - 74, 170, 30, TRUE);
            MoveWindow(GetDlgItem(h, IDCANCEL), w - 180, t - 38, 170, 30, TRUE);
        }
        return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO *>(b)->ptMinTrackSize = {360, 260};
        return 0;
    case WM_COMMAND: {
        const int at = LOWORD(a) == LIST ? int(SendDlgItemMessageW(h, LIST, LB_GETCURSEL, 0, 0)) : -1;
        const auto e = at >= 0 && at < int(c->entries.size()) ? c->entries[size_t(at)] : Choice::Entry{};
        switch (LOWORD(a)) {
        case IDOK: accept(h, *c); break;
        case IDCANCEL: c->result = 0; break;
        case UP: go(h, *c, c->at.parent_path()); break;
        case LIST:
            if (e.name.empty())
                break;
            if (HIWORD(a) == LBN_SELCHANGE && (!e.folder || c->ask.directory))
                SetDlgItemTextW(h, NAME, e.name.c_str());
            if (HIWORD(a) == LBN_DBLCLK) {
                if (e.folder) {
                    SetDlgItemTextW(h, NAME, L"");
                    go(h, *c, c->at / fs::path(systemPath(e.name.c_str())));
                } else
                    accept(h, *c);
            }
            break;
        case KIND:
            if (HIWORD(a) == CBN_SELCHANGE) {
                c->ask.filter = std::max(0, int(SendDlgItemMessageW(h, KIND, CB_GETCURSEL, 0, 0)));
                fillList(h, *c);
            }
        }
        return 0;
    }
    case WM_CLOSE:
        c->result = 0;
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace
platform::Answer chooseHere(platform::FileAsk &ask, std::wstring &path) {
    static ATOM atom{};
    if (!atom) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof wc;
        wc.lpszClassName = L"YOURS.Files";
        wc.lpfnWndProc = chooseProc;
        wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        atom = RegisterClassExW(&wc);
    }
    Choice c{ask, {}, {}, {}};
    std::error_code e;
    fs::path name = systemPath(ask.name.c_str()), folder = systemPath(ask.folder.c_str());
    if (name.is_absolute())
        folder = name.parent_path();
    c.at = fs::is_directory(folder, e) ? folder : fs::current_path(e);
    const auto screen = platform::workArea(ask.owner);
    const int w = std::min<int>(620, screen.right - screen.left), t = std::min<int>(460, screen.bottom - screen.top);
    auto h = CreateWindowExW(0, L"YOURS.Files", !ask.title.empty() ? ask.title.c_str() : ask.directory ? L"Browse for Folder" : ask.save ? L"Save As" : L"Open",
                             WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN, screen.left + (screen.right - screen.left - w) / 2,
                             screen.top + (screen.bottom - screen.top - t) / 2, w, t, ask.owner, nullptr, nullptr, &c);
    if (!h)
        return platform::Answer::Impossible;
    auto add = [&](LPCWSTR cls, LPCWSTR text, DWORD style, int id) {
        return CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, h, HMENU(intptr_t(id)), nullptr, nullptr);
    };
    add(L"Static", L"", SS_NOPREFIX, PLACE);
    add(L"Button", L"&Up", WS_TABSTOP, UP);
    add(L"ListBox", L"", WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, LIST);
    add(L"Edit", wideName(name.filename().string()).c_str(), WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, NAME);
    add(L"Button", ask.save ? L"&Save" : ask.directory ? L"&OK" : L"&Open", WS_TABSTOP | BS_DEFPUSHBUTTON, IDOK);
    add(L"Button", L"Cancel", WS_TABSTOP, IDCANCEL);
    auto kinds = add(L"ComboBox", L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, KIND);
    for (auto &f : ask.filters)
        SendMessageW(kinds, CB_ADDSTRING, 0, LPARAM(f.first.c_str()));
    SendMessageW(kinds, CB_SETCURSEL, WPARAM(ask.filter), 0);
    if (ask.filters.empty())
        ShowWindow(kinds, SW_HIDE);
    SendMessageW(h, WM_SIZE, 0, clientSize(h));
    fillList(h, c);
    ShowWindow(h, SW_SHOW);
    SetFocus(GetDlgItem(h, NAME));
    while (c.result < 0 && get(h)) {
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
    DestroyWindow(h);
    if (c.result <= 0)
        return platform::Answer::Cancelled;
    path = wideName(c.chosen.string());
    return platform::Answer::Chosen;
}
} // namespace yours
