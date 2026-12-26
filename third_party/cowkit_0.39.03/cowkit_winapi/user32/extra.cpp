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
// What else the original Nestopia asks of USER32 (CowKit 0.38.09): places and states of windows, WH_CBT, the keys as they
// are now and their names, SendInput, the display's modes.
#include "controls.h"
#include <cwctype>
#include <winreg.h>
namespace yours {
namespace {
std::vector<std::pair<HHOOK, HOOKPROC>> makers;
bool down[256]{};
}
HHOOK cbtHook(HOOKPROC f) {
    static uintptr_t serial = 0xd00000;
    if (!f)
        return nullptr;
    makers.push_back({HHOOK(++serial), f});
    return makers.back().first;
}
BOOL cbtUnhook(HHOOK h) {
    auto n = makers.size();
    makers.erase(std::remove_if(makers.begin(), makers.end(), [&](auto &k) { return k.first == h; }), makers.end());
    return n != makers.size();
}
bool cbt(int code, WPARAM a, LPARAM b) {
    auto all = makers;
    for (auto i = all.rbegin(); i != all.rend(); ++i)
        if (i->second(code, a, b))
            return true;
    return false;
}
void physicalKey(UINT vk, bool on, bool right) {
    if (vk >= 256)
        return;
    if (vk >= VK_SHIFT && vk <= VK_MENU) { // two of each: the common one is down while one of them is
        const UINT left = VK_LSHIFT + (vk - VK_SHIFT) * 2;
        down[left + right] = on;
        on = down[left] || down[left + 1];
    }
    down[vk] = on;
}
bool keyIsDown(UINT vk) {
    platform::pump(0); // what has arrived meanwhile counts
    return vk < 256 && down[vk];
}
void physicalNone() { std::fill(std::begin(down), std::end(down), false); }
} // namespace yours
using namespace yours;
// ---- places and states
BOOL GetWindowPlacement(HWND h, WINDOWPLACEMENT *p) {
    auto w = get(h);
    if (!w || !p || p->length != sizeof *p)
        return FALSE;
    const int state = w->parent ? 0 : platform::windowState(h);
    *p = {sizeof *p, 0, UINT(state == 1 ? SW_SHOWMINIMIZED : state == 2 ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL), {-1, -1}, {-1, -1}, w->area};
    if (state && !empty(w->normal))
        p->rcNormalPosition = w->normal;
    return TRUE;
}
BOOL SetWindowPlacement(HWND h, const WINDOWPLACEMENT *p) {
    auto w = get(h);
    if (!w || !p)
        return FALSE;
    auto r = p->rcNormalPosition;
    SetWindowPos(h, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
    if (get(h))
        ShowWindow(h, int(p->showCmd));
    return TRUE;
}
HWND FindWindowW(LPCWSTR cls, LPCWSTR title) { // among this program's own
    for (auto h : roots) {
        auto w = get(h);
        if (w && !w->message && (!cls || (!IS_INTRESOURCE(cls) && !lstrcmpiW(w->cls.c_str(), cls))) && (!title || w->title == title))
            return h;
    }
    return nullptr;
}
HWND GetTopWindow(HWND h) {
    if (h)
        return GetWindow(h, GW_CHILD);
    return roots.empty() ? nullptr : roots.front();
}
DWORD GetWindowThreadProcessId(HWND h, LPDWORD process) {
    if (!get(h))
        return 0;
    if (process)
        *process = GetCurrentProcessId();
    return uiThread();
}
BOOL LockWindowUpdate(HWND) { return TRUE; } // our pictures appear whole anyway
int GetWindowTextLengthA(HWND h) {
    std::vector<wchar_t> t(size_t(GetWindowTextLengthW(h)) + 1);
    GetWindowTextW(h, t.data(), int(t.size()));
    return std::max(0, WideCharToMultiByte(CP_ACP, 0, t.data(), -1, nullptr, 0, nullptr, nullptr) - 1);
}
int GetWindowTextA(HWND h, LPSTR to, int room) {
    std::vector<wchar_t> t(size_t(GetWindowTextLengthW(h)) + 1);
    GetWindowTextW(h, t.data(), int(t.size()));
    std::string u(size_t(GetWindowTextLengthA(h)) + 1, 0);
    WideCharToMultiByte(CP_ACP, 0, t.data(), -1, &u[0], int(u.size()), nullptr, nullptr);
    if (!to || room <= 0)
        return 0;
    const auto n = std::min(size_t(room - 1), u.size() - 1);
    u.copy(to, n);
    to[n] = 0;
    return int(n);
}
BOOL SetWindowTextA(HWND h, LPCSTR s) { return SetWindowTextW(h, s ? wideName(s).c_str() : L""); }
HWND SetActiveWindow(HWND h) {
    auto old = active;
    if (get(h))
        SetForegroundWindow(h);
    return old;
}
BOOL BringWindowToTop(HWND h) { return SetWindowPos(h, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); }
int ShowCursor(BOOL on) {
    static int count = 0;
    count += on ? 1 : -1;
    static HCURSOR kept;
    if (on && !count)
        SetCursor(kept);
    else if (!on && count == -1)
        kept = SetCursor(nullptr);
    return count;
}
BOOL ClipCursor(LPCRECT) {
    missing("ClipCursor");
    return FALSE;
}
BOOL SetCursorPos(int, int) {
    missing("SetCursorPos");
    return FALSE;
}
BOOL WaitMessage() {
    MSG m;
    while (!PeekMessageW(&m, nullptr, 0, 0, PM_NOREMOVE))
        platform::pump(50);
    return TRUE;
}
int MessageBoxA(HWND h, LPCSTR text, LPCSTR title, UINT f) {
    return MessageBoxW(h, text ? wideName(text).c_str() : nullptr, title ? wideName(title).c_str() : nullptr, f);
}
LRESULT CallWindowProcW(WNDPROC f, HWND h, UINT m, WPARAM a, LPARAM b) { return f ? f(h, m, a, b) : 0; }
// ---- the keys.  Virtual keys and the scan codes of an American keyboard, which the names go by
namespace {
struct Key { BYTE vk, scan; bool more; const wchar_t *name; };
const Key keysOf[]{
    {VK_ESCAPE, 1, false, L"Esc"}, {8, 14, false, L"Backspace"}, {VK_TAB, 15, false, L"Tab"}, {VK_RETURN, 28, false, L"Enter"},
    {VK_CONTROL, 29, false, L"Ctrl"}, {VK_LCONTROL, 29, false, L"Ctrl"}, {VK_RCONTROL, 29, true, L"Right Ctrl"}, {VK_SHIFT, 42, false, L"Shift"},
    {VK_LSHIFT, 42, false, L"Shift"}, {VK_RSHIFT, 54, false, L"Right Shift"}, {VK_MENU, 56, false, L"Alt"}, {VK_LMENU, 56, false, L"Alt"},
    {VK_RMENU, 56, true, L"Right Alt"}, {32, 57, false, L"Space"}, {VK_CAPITAL, 58, false, L"Caps Lock"}, {VK_NUMLOCK, 69, true, L"Num Lock"},
    {VK_PAUSE, 69, false, L"Pause"}, {VK_SCROLL, 70, false, L"Scroll Lock"}, {VK_SNAPSHOT, 55, true, L"Prnt Scrn"}, {VK_HOME, 71, true, L"Home"},
    {VK_UP, 72, true, L"Up"}, {VK_PRIOR, 73, true, L"Page Up"}, {VK_LEFT, 75, true, L"Left"}, {VK_RIGHT, 77, true, L"Right"},
    {VK_END, 79, true, L"End"}, {VK_DOWN, 80, true, L"Down"}, {VK_NEXT, 81, true, L"Page Down"}, {VK_INSERT, 82, true, L"Insert"},
    {VK_DELETE, 83, true, L"Delete"}, {VK_LWIN, 91, true, L"Left Windows"}, {VK_RWIN, 92, true, L"Right Windows"}, {VK_APPS, 93, true, L"Application"},
    {VK_NUMPAD0, 82, false, L"Num 0"}, {VK_NUMPAD1, 79, false, L"Num 1"}, {VK_NUMPAD2, 80, false, L"Num 2"}, {VK_NUMPAD3, 81, false, L"Num 3"},
    {VK_NUMPAD4, 75, false, L"Num 4"}, {VK_NUMPAD5, 76, false, L"Num 5"}, {VK_NUMPAD6, 77, false, L"Num 6"}, {VK_NUMPAD7, 71, false, L"Num 7"},
    {VK_NUMPAD8, 72, false, L"Num 8"}, {VK_NUMPAD9, 73, false, L"Num 9"}, {VK_MULTIPLY, 55, false, L"Num *"}, {VK_SUBTRACT, 74, false, L"Num -"},
    {VK_ADD, 78, false, L"Num +"}, {VK_DECIMAL, 83, false, L"Num Del"}, {VK_DIVIDE, 53, true, L"Num /"},
    {VK_F1, 59, false, L"F1"}, {VK_F2, 60, false, L"F2"}, {VK_F3, 61, false, L"F3"}, {VK_F4, 62, false, L"F4"}, {VK_F5, 63, false, L"F5"},
    {VK_F6, 64, false, L"F6"}, {VK_F7, 65, false, L"F7"}, {VK_F8, 66, false, L"F8"}, {VK_F9, 67, false, L"F9"}, {VK_F10, 68, false, L"F10"},
    {VK_F11, 87, false, L"F11"}, {VK_F12, 88, false, L"F12"},
    {VK_OEM_MINUS, 12, false, L"-"}, {VK_OEM_PLUS, 13, false, L"="}, {VK_OEM_4, 26, false, L"["}, {VK_OEM_6, 27, false, L"]"},
    {VK_OEM_1, 39, false, L";"}, {VK_OEM_7, 40, false, L"'"}, {VK_OEM_3, 41, false, L"`"}, {VK_OEM_5, 43, false, L"\\"},
    {VK_OEM_COMMA, 51, false, L","}, {VK_OEM_PERIOD, 52, false, L"."}, {VK_OEM_2, 53, false, L"/"}, {VK_OEM_102, 86, false, L"\\"},
};
const char *const rows = "\x02" "1234567890\x10QWERTYUIOP\x1e" "ASDFGHJKL\x2cZXCVBNM";
BYTE letterScan(UINT vk) {
    BYTE at = 0;
    for (auto p = rows; *p; ++p)
        if (BYTE(*p) < 0x2f && !strchr("1234567890", *p))
            at = BYTE(*p);
        else if (UINT(BYTE(*p)) == vk)
            return at;
        else
            ++at;
    return 0;
}
}
UINT yours::scanCode(UINT vk, bool &more) {
    more = false;
    for (auto &k : keysOf)
        if (k.vk == vk) {
            more = k.more;
            return k.scan;
        }
    return letterScan(vk);
}
const wchar_t *yours::scanName(UINT scan, bool more) {
    for (auto &k : keysOf)
        if (k.scan == scan && k.more == more)
            return k.name;
    static wchar_t one[2]{};
    for (UINT vk = '0'; !more && vk <= 'Z'; ++vk)
        if (letterScan(vk) == scan && scan) {
            one[0] = wchar_t(vk);
            return one;
        }
    return nullptr;
}
SHORT GetAsyncKeyState(int vk) {
    platform::pump(0); // what has arrived meanwhile counts
    auto on = [](int k) { return k >= 0 && k < 256 && down[k]; };
    bool is = on(vk);
    if (vk == VK_SHIFT)
        is = is || on(VK_LSHIFT) || on(VK_RSHIFT);
    if (vk == VK_CONTROL)
        is = is || on(VK_LCONTROL) || on(VK_RCONTROL);
    if (vk == VK_MENU)
        is = is || on(VK_LMENU) || on(VK_RMENU);
    return is ? SHORT(0x8000) : 0;
}
BOOL GetKeyboardState(LPBYTE to) {
    if (!to)
        return FALSE;
    for (int i = 0; i < 256; ++i)
        to[i] = GetKeyState(i) < 0 ? 0x80 : 0;
    return TRUE;
}
UINT MapVirtualKeyW(UINT code, UINT how) {
    bool more;
    if (how == MAPVK_VK_TO_VSC)
        return scanCode(code, more);
    if (how == MAPVK_VSC_TO_VK || how == MAPVK_VSC_TO_VK_EX) {
        for (auto &k : keysOf)
            if (k.scan == code && !k.more)
                return k.vk == VK_LCONTROL ? UINT(VK_CONTROL) : k.vk;
        for (UINT vk = '0'; vk <= 'Z'; ++vk)
            if (letterScan(vk) == code)
                return vk;
        return 0;
    }
    if (how == MAPVK_VK_TO_CHAR) {
        if ((code >= '0' && code <= '9') || (code >= 'A' && code <= 'Z') || code == 32 || code == 8 || code == 9 || code == 13)
            return code;
        for (auto &k : keysOf)
            if (k.vk == code && k.vk >= 0xba)
                return UINT(k.name[0]);
    }
    return 0;
}
int GetKeyNameTextW(LONG l, LPWSTR to, int room) {
    auto name = scanName(UINT(l >> 16 & 255), (l >> 24 & 1) != 0);
    if (!name || !to || room <= 0)
        return 0;
    lstrcpynW(to, name, room);
    return lstrlenW(to);
}
UINT SendInput(UINT n, INPUT *in, int size) { // to the window with the keyboard
    if (!in || size != int(sizeof *in))
        return 0;
    for (UINT i = 0; i < n; ++i) {
        if (in[i].type != INPUT_KEYBOARD) {
            missing("SendInput: the mouse");
            return i;
        }
        const auto &k = in[i].ki;
        const bool up = k.dwFlags & KEYEVENTF_KEYUP;
        if (focused)
            key(focused, up ? WM_KEYUP : WM_KEYDOWN, k.wVk, 0);
    }
    return n;
}
// ---- the display.  Its modes are the system's business: one is told, the present one; no change
BOOL EnumDisplayDevicesW(LPCWSTR of, DWORD i, DISPLAY_DEVICEW *d, DWORD) {
    if (i || of || !d)
        return FALSE;
    lstrcpynW(d->DeviceName, L"\\\\.\\DISPLAY1", 32);
    lstrcpynW(d->DeviceString, L"YOURS", 128);
    d->StateFlags = DISPLAY_DEVICE_ATTACHED_TO_DESKTOP | DISPLAY_DEVICE_PRIMARY_DEVICE;
    return TRUE;
}
BOOL EnumDisplaySettingsW(LPCWSTR, DWORD i, DEVMODEW *d) {
    if (!d || (i && i != DWORD(ENUM_CURRENT_SETTINGS)))
        return FALSE;
    auto r = platform::screenArea();
    d->dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY | DM_POSITION;
    d->dmPosition = {r.left, r.top};
    d->dmBitsPerPel = 32;
    d->dmPelsWidth = DWORD(r.right - r.left);
    d->dmPelsHeight = DWORD(r.bottom - r.top);
    d->dmDisplayFrequency = DWORD(platform::refreshRate());
    return TRUE;
}
LONG ChangeDisplaySettingsExW(LPCWSTR, DEVMODEW *d, HWND, DWORD, LPVOID) {
    DEVMODEW now{};
    EnumDisplaySettingsW(nullptr, 0, &now);
    if (!d || (d->dmPelsWidth == now.dmPelsWidth && d->dmPelsHeight == now.dmPelsHeight))
        return DISP_CHANGE_SUCCESSFUL;
    return -2; // DISP_CHANGE_BADMODE
}
