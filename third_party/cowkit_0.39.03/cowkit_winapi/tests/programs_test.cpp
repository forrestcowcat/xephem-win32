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
// CowKit 0.38.09: what a whole Windows program of its time asks for (Nestopia 1.40): resources, dialogs from templates,
// files, the registry, the tree, the slider, a list that asks for its texts and is sorted, RIFF files, GUIDs, the order of
// words, menus, windows' states, pictures.  Windows' own answers for all of them (the same file runs on Windows).
#include <windows.h>
#include <commctrl.h>
#include <mmsystem.h>
#include <objbase.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
static void drain() {
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}
static std::string seen;
static int resources() {
    wchar_t t[64]{};
    auto me = GetModuleHandleW(nullptr);
    CHECK(LoadStringW(me, 100, t, 64) == 5 && !std::wcscmp(t, L"Hello"));
    CHECK(LoadStringW(me, 101, t, 64) == 11 && !std::wcscmp(t, L"a tab\tand 1"));
    CHECK(LoadStringW(me, 101, t, 4) == 3 && !std::wcscmp(t, L"a t"));
    CHECK(LoadStringW(me, 999, t, 64) == 0);
    auto r = FindResourceW(me, MAKEINTRESOURCEW(200), reinterpret_cast<LPCWSTR>(RT_RCDATA));
    CHECK(r && SizeofResource(me, r) == 7);
    auto p = static_cast<const BYTE *>(LockResource(LoadResource(me, r)));
    CHECK(p && !std::memcmp(p, "bytes\x34\x12", 7));
    r = FindResourceW(me, L"files", L"thing");
    CHECK(r && SizeofResource(me, r) == 5);
    CHECK(!FindResourceW(me, MAKEINTRESOURCEW(201), reinterpret_cast<LPCWSTR>(RT_RCDATA)));
    // the menu, and entries put in by the number of one that is deeper down
    auto m = LoadMenuW(me, MAKEINTRESOURCEW(300));
    CHECK(m && GetMenuItemCount(m) == 2 && GetMenuItemID(m, 1) == 304);
    auto file = GetSubMenu(m, 0), more = GetSubMenu(file, 3);
    CHECK(GetMenuItemCount(file) == 4 && more && GetMenuItemID(more, 0) == 303);
    CHECK((GetMenuState(m, 302, MF_BYCOMMAND) & MF_GRAYED) && (GetMenuState(m, 303, MF_BYCOMMAND) & MF_CHECKED));
    CHECK(GetMenuStringW(m, 301, t, 64, MF_BYCOMMAND) == 12 && !std::wcscmp(t, L"&Open\tCtrl+O"));
    MENUITEMINFOW i{};
    i.cbSize = sizeof i;
    i.fMask = MIIM_ID | MIIM_STRING;
    i.wID = 305;
    i.dwTypeData = const_cast<LPWSTR>(L"New");
    CHECK(InsertMenuItemW(m, 303, FALSE, &i) && GetMenuItemCount(m) == 2 && GetMenuItemCount(more) == 2 && GetMenuItemID(more, 0) == 305);
    DestroyMenu(m);
    auto a = LoadAcceleratorsW(me, MAKEINTRESOURCEW(400));
    ACCEL e[4]{};
    CHECK(a && CopyAcceleratorTableW(a, nullptr, 0) == 2 && CopyAcceleratorTableW(a, e, 4) == 2);
    CHECK(e[0].key == 'O' && e[0].cmd == 301 && e[0].fVirt == (FVIRTKEY | FCONTROL) && e[1].key == VK_F4 && (e[1].fVirt & 0x7f) == (FVIRTKEY | FALT));
    wchar_t self[600]{};
    CHECK(GetModuleFileNameW(nullptr, self, 600));
    DWORD none = 0, size = GetFileVersionInfoSizeW(self, &none);
    CHECK(size);
    std::vector<BYTE> v(size);
    CHECK(GetFileVersionInfoW(self, 0, size, v.data()));
    VS_FIXEDFILEINFO *f{};
    UINT n = 0;
    CHECK(VerQueryValueW(v.data(), L"\\", reinterpret_cast<void **>(&f), &n) && f->dwFileVersionMS == 0x10028 && f->dwFileVersionLS == 1);
    wchar_t *s{};
    CHECK(VerQueryValueW(v.data(), L"\\StringFileInfo\\040904b0\\ProductName", reinterpret_cast<void **>(&s), &n) && !std::wcscmp(s, L"programs_test"));
    std::puts("PASS resources");
    return 0;
}
static INT_PTR CALLBACK templateProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_INITDIALOG:
        seen += GetDlgCtrlID(HWND(a)) == 501 ? "init" : "INIT?";
        seen += b == 77 ? "+" : "?";
        SetDlgItemTextW(h, 501, L"text");
        PostMessageW(h, WM_APP, 0, 0);
        return TRUE;
    case WM_APP: {
        RECT r{0, 0, 4, 8}, e{};
        MapDialogRect(h, &r);
        GetWindowRect(GetDlgItem(h, IDOK), &e);
        // 50 and 14 dialog units
        seen += std::abs(int(e.right - e.left) - int(50 * r.right / 4)) <= 1 && std::abs(int(e.bottom - e.top) - int(14 * r.bottom / 8)) <= 1 ? "size" : "SIZE?";
        seen += GetNextDlgTabItem(h, GetDlgItem(h, 501), FALSE) == GetDlgItem(h, 502) ? "tab" : "TAB?";
        CheckDlgButton(h, 502, BST_CHECKED);
        SendDlgItemMessageW(h, 503, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendDlgItemMessageW(h, 503, TBM_SETPOS, TRUE, 140);
        seen += SendDlgItemMessageW(h, 503, TBM_GETPOS, 0, 0) == 100 ? "max" : "MAX?";
        SendDlgItemMessageW(h, 503, TBM_SETPOS, TRUE, 50);
        SendDlgItemMessageW(h, 503, WM_KEYDOWN, VK_RIGHT, 0);
        seen += SendDlgItemMessageW(h, 503, TBM_GETPOS, 0, 0) == 51 ? "step" : "STEP?";
        SendDlgItemMessageW(h, 503, WM_KEYDOWN, VK_HOME, 0);
        seen += SendDlgItemMessageW(h, 503, TBM_GETPOS, 0, 0) == 0 ? "home" : "HOME?";
        SendMessageW(GetDlgItem(h, IDOK), BM_CLICK, 0, 0);
        return TRUE;
    }
    case WM_HSCROLL:
        seen += LOWORD(a) == TB_LINEDOWN ? "d" : LOWORD(a) == TB_TOP ? "t" : "";
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(a) == IDOK) {
            wchar_t t[20]{};
            GetDlgItemTextW(h, 501, t, 20);
            EndDialog(h, !std::wcscmp(t, L"text") && IsDlgButtonChecked(h, 502) ? 5 : 6);
        }
        return TRUE;
    }
    return FALSE;
}
static int dialogs() {
    seen.clear();
    CHECK(DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(500), nullptr, templateProc, 77) == 5);
    if (seen != "init+sizetabmaxdsteptthome" && seen != "init+sizetabmaxdstepthome") {
        std::fprintf(stderr, "FAIL dialog: %s\n", seen.c_str());
        return 1;
    }
    std::puts("PASS dialogs");
    return 0;
}
static int files() {
    wchar_t folder[400]{}, name[500]{};
    CHECK(GetTempPathW(400, folder) && GetTempFileNameW(folder, L"yrs", 0, name));
    auto h = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(h != INVALID_HANDLE_VALUE);
    DWORD n = 0;
    CHECK(WriteFile(h, "0123456789", 10, &n, nullptr) && n == 10 && GetFileSize(h, nullptr) == 10);
    CHECK(SetFilePointer(h, -3, nullptr, FILE_END) == 7 && SetEndOfFile(h) && GetFileSize(h, nullptr) == 7);
    CHECK(SetFilePointer(h, 2, nullptr, FILE_BEGIN) == 2);
    char b[20]{};
    CHECK(ReadFile(h, b, 20, &n, nullptr) && n == 5 && !std::memcmp(b, "23456", 5));
    CHECK(ReadFile(h, b, 20, &n, nullptr) && n == 0 && CloseHandle(h));
    CHECK(CreateFileW(name, GENERIC_READ, 0, nullptr, CREATE_NEW, 0, nullptr) == INVALID_HANDLE_VALUE && GetLastError() == ERROR_FILE_EXISTS);
    WIN32_FIND_DATAW d{};
    auto f = FindFirstFileW(name, &d);
    CHECK(f != INVALID_HANDLE_VALUE && d.nFileSizeLow == 7 && !lstrcmpiW(d.cFileName, PathFindFileNameW(name)) && !FindNextFileW(f, &d) && FindClose(f));
    std::wstring dir = std::wstring(folder) + L"yours_dir";
    RemoveDirectoryW(dir.c_str());
    CHECK(CreateDirectoryW(dir.c_str(), nullptr) && !CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() == ERROR_ALREADY_EXISTS);
    CHECK((GetFileAttributesW(dir.c_str()) & FILE_ATTRIBUTE_DIRECTORY) && RemoveDirectoryW(dir.c_str()) && GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES);
    std::wstring other = std::wstring(name) + L"2";
    CHECK(MoveFileW(name, other.c_str()) && !DeleteFileW(name) && GetLastError() == ERROR_FILE_NOT_FOUND && DeleteFileW(other.c_str()));
    // RIFF
    MMIOINFO info{};
    auto w = mmioOpenW(name, &info, MMIO_CREATE | MMIO_WRITE);
    CHECK(w);
    MMCKINFO riff{}, data{};
    riff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    CHECK(!mmioCreateChunk(w, &riff, MMIO_CREATERIFF));
    data.ckid = mmioFOURCC('d', 'a', 't', 'a');
    CHECK(!mmioCreateChunk(w, &data, 0) && mmioWrite(w, "abc", 3) == 3 && !mmioAscend(w, &data, 0) && !mmioAscend(w, &riff, 0) && !mmioClose(w, 0));
    h = CreateFileW(name, GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(ReadFile(h, b, 20, &n, nullptr) && n == 20 && !std::memcmp(b, "RIFF\x10\0\0\0WAVEdata\x3\0\0\0", 20) && GetFileSize(h, nullptr) == 24 && CloseHandle(h));
    CHECK(DeleteFileW(name));
    std::puts("PASS files");
    return 0;
}
static int registry() {
    HKEY k{};
    DWORD how = 0;
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\YoursTest\\Sub");
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\YoursTest");
    CHECK(!RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\YoursTest\\Sub", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &k, &how) && how == REG_CREATED_NEW_KEY);
    CHECK(!RegSetValueExW(k, L"Text", 0, REG_SZ, reinterpret_cast<const BYTE *>(L"héllo"), 6 * sizeof(wchar_t)));
    DWORD v = 7, size = sizeof v, type = 0;
    CHECK(!RegSetValueExW(k, L"N", 0, REG_DWORD, reinterpret_cast<const BYTE *>(&v), 4) && !RegCloseKey(k));
    CHECK(!RegOpenKeyExW(HKEY_CURRENT_USER, L"software\\yourstest\\SUB", 0, KEY_READ, &k));
    v = 0;
    CHECK(!RegQueryValueExW(k, L"n", nullptr, &type, reinterpret_cast<BYTE *>(&v), &size) && v == 7 && type == REG_DWORD && size == 4);
    wchar_t t[20]{};
    size = 4;
    CHECK(RegQueryValueExW(k, L"Text", nullptr, nullptr, reinterpret_cast<BYTE *>(t), &size) == ERROR_MORE_DATA && size == 6 * sizeof(wchar_t));
    size = sizeof t;
    CHECK(!RegQueryValueExW(k, L"Text", nullptr, nullptr, reinterpret_cast<BYTE *>(t), &size) && !std::wcscmp(t, L"héllo"));
    CHECK(RegQueryValueExW(k, L"none", nullptr, nullptr, nullptr, &size) == ERROR_FILE_NOT_FOUND && !RegCloseKey(k));
    CHECK(!RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\YoursTest\\Sub") && !RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\YoursTest"));
    CHECK(RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\YoursTest", 0, KEY_READ, &k) == ERROR_FILE_NOT_FOUND);
    std::puts("PASS registry");
    return 0;
}
static const wchar_t *const words[]{L"pear", L"Apple", L"fig"};
static LRESULT CALLBACK parentProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NOTIFY) {
        auto n = reinterpret_cast<NMHDR *>(b);
        if (n->code == LVN_GETDISPINFOW) {
            auto d = reinterpret_cast<NMLVDISPINFOW *>(b);
            if ((d->item.mask & LVIF_TEXT) && d->item.lParam >= 0 && d->item.lParam < 3)
                d->item.pszText = const_cast<LPWSTR>(d->item.iSubItem ? L"sub" : words[d->item.lParam]);
        }
        if (n->code == TVN_SELCHANGEDW)
            seen += "s" + std::to_string(reinterpret_cast<NMTREEVIEWW *>(b)->itemNew.lParam);
        if (n->code == LVN_KEYDOWN)
            seen += "k" + std::to_string(reinterpret_cast<NMLVKEYDOWN *>(b)->wVKey);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
static int CALLBACK byWord(LPARAM a, LPARAM b, LPARAM way) { return int(way) * lstrcmpW(words[a], words[b]); }
static int lists() {
    WNDCLASSW wc{};
    wc.lpszClassName = L"programs_test";
    wc.lpfnWndProc = parentProc;
    RegisterClassW(&wc);
    auto h = CreateWindowExW(0, L"programs_test", L"", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 20, 20, 500, 400, nullptr, nullptr, nullptr, nullptr);
    auto l = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT, 0, 0, 240, 200, h, HMENU(1), nullptr, nullptr);
    LVCOLUMNW c{};
    c.mask = LVCF_TEXT | LVCF_WIDTH;
    c.pszText = const_cast<LPWSTR>(L"Word");
    c.cx = 90;
    CHECK(ListView_InsertColumn(l, 0, &c) == 0 && ListView_InsertColumn(l, 1, &c) == 1);
    for (int i = 0; i < 3; ++i) {
        LVITEMW x{};
        x.mask = LVIF_TEXT | LVIF_PARAM;
        x.iItem = i;
        x.lParam = i;
        x.pszText = LPSTR_TEXTCALLBACKW;
        CHECK(ListView_InsertItem(l, &x) == i);
    }
    auto text = [&](int i, int k) {
        wchar_t t[40]{};
        ListView_GetItemText(l, i, k, t, 40);
        return std::wstring(t);
    };
    CHECK(text(0, 0) == L"pear" && text(1, 0) == L"Apple" && text(2, 1) == L"sub"); // one never set is asked for too
    ListView_SetItemState(l, 2, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    CHECK(ListView_SortItems(l, byWord, 1) && text(0, 0) == L"Apple" && text(1, 0) == L"fig" && text(2, 0) == L"pear");
    CHECK(ListView_GetNextItem(l, -1, LVNI_SELECTED) == 1);
    CHECK(ListView_SortItems(l, byWord, -1) && text(0, 0) == L"pear" && ListView_GetNextItem(l, -1, LVNI_FOCUSED) == 1);
    seen.clear();
    SendMessageW(l, WM_KEYDOWN, VK_F5, 0);
    CHECK(seen == "k116");
    wchar_t back[20]{};
    c.pszText = back;
    c.cchTextMax = 20;
    c.cx = 0;
    CHECK(ListView_GetColumn(l, 0, &c) && c.cx == 90 && !std::wcscmp(back, L"Word"));
    // the tree
    auto t = CreateWindowExW(0, WC_TREEVIEWW, L"", WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_HASLINES, 240, 0, 200, 200, h, HMENU(2), nullptr, nullptr);
    auto add = [&](HTREEITEM under, LPCWSTR s, LPARAM data) {
        TVINSERTSTRUCTW x{};
        x.hParent = under;
        x.hInsertAfter = TVI_LAST;
        x.item.mask = TVIF_TEXT | TVIF_PARAM;
        x.item.pszText = const_cast<LPWSTR>(s);
        x.item.lParam = data;
        return TreeView_InsertItem(t, &x);
    };
    auto one = add(TVI_ROOT, L"one", 1), two = add(TVI_ROOT, L"two", 2), deep = add(one, L"deep", 3);
    CHECK(one && two && deep && TreeView_GetCount(t) == 3 && TreeView_GetRoot(t) == one && TreeView_GetNextSibling(t, one) == two && TreeView_GetChild(t, one) == deep && TreeView_GetParent(t, deep) == one);
    seen.clear();
    CHECK(TreeView_SelectItem(t, two) && TreeView_GetSelection(t) == two && seen == "s2");
    SendMessageW(t, WM_KEYDOWN, VK_UP, 0);
    CHECK(TreeView_GetSelection(t) == one && seen == "s2s1");
    CHECK(TreeView_Expand(t, one, TVE_EXPAND));
    SendMessageW(t, WM_KEYDOWN, VK_DOWN, 0);
    CHECK(TreeView_GetSelection(t) == deep && seen == "s2s1s3");
    CHECK(TreeView_DeleteItem(t, one) && TreeView_GetCount(t) == 1);
    // the list box: places, numbers of the program's own
    auto b = CreateWindowExW(0, L"ListBox", L"", WS_CHILD | WS_VISIBLE | LBS_HASSTRINGS, 0, 200, 200, 100, h, HMENU(3), nullptr, nullptr);
    CHECK(SendMessageW(b, LB_ADDSTRING, 0, LPARAM(L"b")) == 0 && SendMessageW(b, LB_INSERTSTRING, 0, LPARAM(L"a")) == 0 && SendMessageW(b, LB_INSERTSTRING, WPARAM(-1), LPARAM(L"c")) == 2);
    CHECK(SendMessageW(b, LB_SETITEMDATA, 1, 99) != LB_ERR && SendMessageW(b, LB_DELETESTRING, 0, 0) == 2 && SendMessageW(b, LB_GETITEMDATA, 0, 0) == 99 && SendMessageW(b, LB_DELETESTRING, 5, 0) == LB_ERR);
    drain();
    // a style without a border and its state
    CHECK(!IsZoomed(h) && !IsIconic(h));
    WINDOWPLACEMENT place{};
    place.length = sizeof place;
    CHECK(GetWindowPlacement(h, &place) && place.rcNormalPosition.right - place.rcNormalPosition.left == 500);
    auto old = SetWindowLongPtrW(h, GWLP_WNDPROC, LONG_PTR(DefWindowProcW));
    CHECK(old && WNDPROC(SetWindowLongPtrW(h, GWLP_WNDPROC, old)) == WNDPROC(DefWindowProcW));
    // a child of a disabled window says it is enabled, but can not have the focus
    EnableWindow(h, FALSE);
    CHECK(IsWindowEnabled(b) && !IsWindowEnabled(h));
    SetFocus(b);
    CHECK(GetFocus() != b);
    EnableWindow(h, TRUE);
    SetFocus(b);
    CHECK(GetFocus() == b);
    // a timer whose number is 0 belongs to a window as others do
    CHECK(SetTimer(h, 0, 10, nullptr) && KillTimer(h, 0));
    DestroyWindow(h);
    std::puts("PASS lists");
    return 0;
}
static int small() {
    CHECK(lstrcmpW(L"apple", L"Zebra") < 0 && lstrcmpW(L"a", L"A") < 0 && lstrcmpW(L"A", L"ab") < 0 && lstrcmpiW(L"PEAR", L"pear") == 0 && lstrcmpW(L"1", L"a") < 0 && lstrcmpW(L"_a", L"1") < 0);
    CHECK(CompareStringW(LOCALE_USER_DEFAULT, NORM_IGNORECASE, L"ABC", 3, L"abd", 3) == CSTR_LESS_THAN);
    GUID g{0x12345678, 0x9abc, 0xdef0, {1, 2, 3, 4, 5, 6, 7, 8}}, back{};
    wchar_t t[60]{};
    CHECK(StringFromGUID2(g, t, 60) == 39 && !std::wcscmp(t, L"{12345678-9ABC-DEF0-0102-030405060708}") && CLSIDFromString(t, &back) == S_OK && !std::memcmp(&g, &back, sizeof g));
    CHECK(CLSIDFromString(L"{nonsense}", &back) != S_OK);
    CHECK(MapVirtualKeyW(VK_F1, 0) == 59 && MapVirtualKeyW('A', 0) == 30 && MapVirtualKeyW(VK_RETURN, 0) == 28);
    CHECK(GetKeyNameTextW(59 << 16, t, 60) == 2 && !std::wcscmp(t, L"F1"));
    CHECK(!std::wcscmp(PathFindExtensionW(L"C:\\a.b\\c.nes"), L".nes") && !*PathFindExtensionW(L"C:\\a.b\\c"));
    int n = wsprintfW(t, L"%s=%d/%04X%%", L"wide", -5, 0xab);
    CHECK(n == 13 && !std::wcscmp(t, L"wide=-5/00AB%"));
    LARGE_INTEGER f{}, a{}, b{};
    CHECK(QueryPerformanceFrequency(&f) && f.QuadPart > 0 && QueryPerformanceCounter(&a) && QueryPerformanceCounter(&b) && b.QuadPart >= a.QuadPart);
    SYSTEMTIME s{}, u{};
    s.wYear = 2008, s.wMonth = 6, s.wDay = 14, s.wHour = 12;
    FILETIME ft{};
    CHECK(SystemTimeToFileTime(&s, &ft) && FileTimeToSystemTime(&ft, &u) && u.wYear == 2008 && u.wDay == 14 && u.wHour == 12 && u.wDayOfWeek == 6);
    std::puts("PASS words, keys, clocks");
    return 0;
}
static int pictures() { // written, and looked at with what is certain of the two formats
    wchar_t folder[400]{};
    CHECK(GetTempPathW(400, folder));
    const std::wstring base = std::wstring(folder) + L"yours_picture";
    CHECK(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)));
    std::vector<BYTE> px(61 * 3 * 37);
    for (size_t i = 0; i < px.size(); ++i)
        px[i] = BYTE(i / 7 * 5 ^ i / 183);
    for (int jpeg = 0; jpeg < 2; ++jpeg) {
        const auto file = base + (jpeg ? L".jpg" : L".png");
        IWICImagingFactory *factory{};
        CHECK(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, reinterpret_cast<void **>(&factory))));
        IWICStream *stream{};
        IWICBitmapEncoder *encoder{};
        IWICBitmapFrameEncode *frame{};
        CHECK(SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE)));
        CHECK(SUCCEEDED(factory->CreateEncoder(jpeg ? GUID_ContainerFormatJpeg : GUID_ContainerFormatPng, nullptr, &encoder)) && SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)));
        CHECK(SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(61, 37)));
        WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
        CHECK(SUCCEEDED(frame->SetPixelFormat(&format)) && IsEqualGUID(format, GUID_WICPixelFormat24bppBGR));
        CHECK(SUCCEEDED(frame->WritePixels(37, 61 * 3, UINT(px.size()), px.data())) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit()));
        frame->Release();
        encoder->Release();
        stream->Release();
        factory->Release();
        auto h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        BYTE b[24]{};
        DWORD n = 0;
        CHECK(h != INVALID_HANDLE_VALUE && ReadFile(h, b, 24, &n, nullptr) && n == 24 && CloseHandle(h));
        CHECK(jpeg ? b[0] == 0xff && b[1] == 0xd8 : !std::memcmp(b, "\x89PNG\r\n\x1a\n", 8) && b[19] == 61 && b[23] == 37);
        if (!std::getenv("YOURS_KEEP"))
            DeleteFileW(file.c_str());
    }
    CoUninitialize();
    std::puts("PASS pictures");
    return 0;
}
int main(int, char **) {
    INITCOMMONCONTROLSEX all{sizeof all, ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_TREEVIEW_CLASSES};
    InitCommonControlsEx(&all);
    return resources() || dialogs() || files() || registry() || lists() || small() || pictures() ? 1 : 0;
}
