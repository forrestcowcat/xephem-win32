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
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>
#include <windows.h>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
// Portable PNG writer: RGB, filter 0, stored deflate blocks. No image library on the reference side.
using Bytes = std::vector<unsigned char>;
static void u32(Bytes &b, uint32_t v) {
    for (int i = 24; i >= 0; i -= 8)
        b.push_back(static_cast<unsigned char>(v >> i));
}
static void chunk(Bytes &png, const char *name, const Bytes &data) {
    u32(png, uint32_t(data.size()));
    auto n = png.size();
    png.insert(png.end(), name, name + 4);
    png.insert(png.end(), data.begin(), data.end());
    uint32_t crc = ~0u;
    for (; n < png.size(); n++) {
        crc ^= png[n];
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    u32(png, ~crc);
}
static bool image(const uint32_t *p, int w, int h) {
    Bytes png{137, 80, 78, 71, 13, 10, 26, 10}, ih, raw, z{120, 1};
    u32(ih, w);
    u32(ih, h);
    ih.insert(ih.end(), {8, 2, 0, 0, 0});
    chunk(png, "IHDR", ih);
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        for (int x = 0; x < w; x++, p++)
            for (int i = 16; i >= 0; i -= 8)
                raw.push_back(BYTE(*p >> i));
    }
    unsigned a = 1, b = 0;
    for (auto v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    for (size_t i = 0; i < raw.size();) {
        auto count = raw.size() - i;
        if (count > 65535)
            count = 65535;
        z.insert(z.end(), {BYTE(i + count == raw.size()), BYTE(count), BYTE(count >> 8), BYTE(~count),
                           BYTE((~count) >> 8)});
        z.insert(z.end(), raw.begin() + i, raw.begin() + i + count);
        i += count;
    }
    u32(z, (b << 16) | a);
    chunk(png, "IDAT", z);
    chunk(png, "IEND", {});
    std::ofstream out("menu.png", std::ios::binary);
    out.write(reinterpret_cast<const char *>(png.data()), png.size());
    out.close();
    return bool(out);
}
#include <cstring>
#include <cwchar>
#include <uxtheme.h>
static bool snapshot(HWND h) {
    RECT r{};
    GetClientRect(h,&r);
    auto src=GetDC(h);
#ifndef _WIN32
    r.bottom+=23;
    SetViewportOrgEx(src,0,-23,nullptr);
#endif
    auto copy=CreateCompatibleDC(src);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=r.right;
    bi.bmiHeader.biHeight=-r.bottom;
    bi.bmiHeader.biPlanes=1;
    bi.bmiHeader.biBitCount=32;
    void *pixels=nullptr;
    auto bmp=CreateDIBSection(src,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    auto prev=SelectObject(copy,bmp);
    bool ok=pixels && BitBlt(copy,0,0,r.right,r.bottom,src,0,0,SRCCOPY);
    GdiFlush();
    if (ok) ok=image(static_cast<uint32_t *>(pixels),r.right,r.bottom);
    SelectObject(copy,prev);
    DeleteObject(bmp);
    DeleteDC(copy);
    ReleaseDC(h,src);
    return ok;
}
static int command,source,opened,closed,selected;
static bool picture;
static LRESULT CALLBACK host(HWND h,UINT m,WPARAM a,LPARAM b) {
    if (m==WM_COMMAND) { command=LOWORD(a); source=HIWORD(a); return 0; }
    if (m==WM_INITMENUPOPUP) ++opened;
    if (m==WM_EXITMENULOOP) ++closed;
    if (m==WM_MENUSELECT && b) ++selected;
    if (m==WM_APP+12) { picture=snapshot(h); return 0; }
    return DefWindowProcW(h,m,a,b);
}
#ifndef _WIN32
static void CALLBACK dismiss(HWND h,UINT,UINT_PTR id,DWORD) {
    KillTimer(h,id);
    PostMessageW(GetFocus(),WM_KEYDOWN,VK_RETURN,0);
}
static void drain() {
    MSG msg{};
    for (int i=0;i<100 && PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++i) DispatchMessageW(&msg);
}
#endif
int main(int argc,char **argv) {
    bool hidden=argc>1 && !std::strcmp(argv[1],"--hidden");
    auto menu=CreateMenu(),file=CreatePopupMenu(),sub=CreatePopupMenu();
    CHECK(menu && file && sub);
    CHECK(AppendMenuW(file,MF_STRING,101,L"&Open...\tCtrl+O"));
    CHECK(AppendMenuW(file,MF_STRING,102,L"&Save"));
    CHECK(AppendMenuW(file,MF_SEPARATOR,0,nullptr));
    CHECK(AppendMenuW(file,MF_STRING,103,L"Equatorial"));
    CHECK(AppendMenuW(file,MF_STRING,104,L"Horizontal"));
    CHECK(AppendMenuW(sub,MF_STRING,105,L"Star chart"));
    CHECK(AppendMenuW(file,MF_POPUP,UINT_PTR(sub),L"More"));
    CHECK(AppendMenuW(menu,MF_POPUP,UINT_PTR(file),L"&File"));
    CHECK(AppendMenuW(menu,MF_STRING,110,L"&Help"));
    CHECK(GetMenuItemCount(menu)==2 && GetSubMenu(menu,0)==file && GetMenuItemID(menu,0)==UINT(-1));
    CHECK(GetMenuItemID(file,1)==102);
    CHECK(CheckMenuItem(file,101,MF_BYCOMMAND|MF_CHECKED)==MF_UNCHECKED);
    CHECK(CheckMenuRadioItem(file,103,104,104,MF_BYCOMMAND));
    CHECK(!(GetMenuState(file,103,0)&MF_CHECKED) && (GetMenuState(file,104,0)&MF_CHECKED));
    CHECK(EnableMenuItem(file,102,MF_GRAYED)==MF_ENABLED);
    MENUITEMINFOW info{};
    info.cbSize=sizeof info;
    info.fMask=MIIM_FTYPE;
    info.fType=MFT_RADIOCHECK;
    CHECK(SetMenuItemInfoW(file,104,FALSE,&info));
    info.fType=0;
    CHECK(GetMenuItemInfoW(file,104,FALSE,&info) && (info.fType&MFT_RADIOCHECK));
    auto temp=CreatePopupMenu();
    CHECK(AppendMenuW(menu,MF_POPUP,UINT_PTR(temp),L"Temp"));
    CHECK(RemoveMenu(menu,2,MF_BYPOSITION) && IsMenu(temp));
    CHECK(AppendMenuW(menu,MF_POPUP,UINT_PTR(temp),L"Temp"));
    CHECK(DeleteMenu(menu,2,MF_BYPOSITION) && !IsMenu(temp));
    std::puts("menu tree state radio OK");
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof wc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=L"YoursMenuTest";
    wc.lpfnWndProc=host;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    CHECK(RegisterClassExW(&wc));
    HWND h=CreateWindowExW(0,wc.lpszClassName,L"YOURS W5",WS_OVERLAPPEDWINDOW,50,50,440,270,
                           nullptr,menu,wc.hInstance,nullptr);
    CHECK(h && GetMenu(h)==menu);
    RECT before{},without{};
    CHECK(GetClientRect(h,&before));
    CHECK(SetMenu(h,nullptr) && IsMenu(menu) && GetClientRect(h,&without) && SetMenu(h,menu));
#ifndef _WIN32
    CHECK(without.bottom==before.bottom+23);
    POINT origin{};
    auto surface=GetDC(h);
    CHECK(GetViewportOrgEx(surface,&origin) && origin.y==0);
    ReleaseDC(h,surface);
#endif
    auto hand=LoadCursorW(nullptr,IDC_HAND);
    CHECK(hand);
    auto previous=SetCursor(hand);
    CHECK(GetCursor()==hand);
    SetCursor(previous);
    ACCEL a[]{ {FVIRTKEY,VK_F1,110},{FVIRTKEY|FCONTROL,'O',101} };
    auto table=CreateAcceleratorTableW(a,2);
    CHECK(table);
    MSG msg{};
    msg.hwnd=h;
    msg.message=WM_KEYDOWN;
    msg.wParam=VK_F1;
    CHECK(TranslateAcceleratorW(h,table,&msg) && command==110 && source==1);
    msg.wParam='O';
    CHECK(!TranslateAcceleratorW(h,table,&msg));
    std::puts("cursor accelerator OK");
    auto add=[&](int id,int x,DWORD style,LPCWSTR title) {
        HWND k=CreateWindowExW(0,L"BUTTON",title,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,
                               x,112,90,28,h,HMENU(intptr_t(id)),wc.hInstance,nullptr);
#ifdef _WIN32
        SetWindowTheme(k,L"",L"");
#endif
        return k;
    };
    auto ok=add(IDOK,208,BS_DEFPUSHBUTTON,L"OK");
    auto disabled=add(10,208,WS_DISABLED,L"Skip");
    auto cancel=add(IDCANCEL,314,0,L"Cancel");
    CHECK(ok && disabled && cancel);
    CHECK(MoveWindow(disabled,208,66,90,28,FALSE));
    if (!hidden) {
        ShowWindow(h,SW_SHOW);
        UpdateWindow(h);
        DrawMenuBar(h);
        SetFocus(ok);
        msg.hwnd=ok;
        msg.wParam=VK_TAB;
        CHECK(IsDialogMessageW(h,&msg) && GetFocus()==cancel);
        msg.hwnd=cancel;
        msg.wParam=VK_ESCAPE;
        CHECK(IsDialogMessageW(h,&msg) && command==IDCANCEL);
        SetFocus(ok);
        msg.hwnd=ok;
        msg.wParam=VK_RETURN;
        CHECK(IsDialogMessageW(h,&msg) && command==IDOK);
        std::puts("dialog tab escape enter OK");
#ifdef _WIN32
        CHECK(snapshot(h));
#else
        drain();
        PostMessageW(h,WM_KEYDOWN,VK_SHIFT,0);
        drain();
        msg.wParam=VK_TAB;
        CHECK(IsDialogMessageW(h,&msg) && GetFocus()==cancel);
        PostMessageW(h,WM_KEYUP,VK_SHIFT,0);
        drain();
        SetFocus(ok);
        PostMessageW(h,WM_KEYDOWN,VK_CONTROL,0);
        drain();
        msg.wParam='O';
        CHECK(TranslateAcceleratorW(h,table,&msg) && command==101);
        PostMessageW(h,WM_KEYUP,VK_CONTROL,0);
        drain();
        PostMessageW(h,WM_KEYDOWN,VK_DOWN,0);
        PostMessageW(h,WM_APP+12,0,0);
        PostMessageW(h,WM_KEYDOWN,VK_RETURN,0);
        POINT at{};
        ClientToScreen(h,&at);
        CHECK(TrackPopupMenu(file,TPM_RETURNCMD,at.x,at.y,0,h,nullptr)==101);
        std::fprintf(stderr,"capture=%d opened=%d selected=%d closed=%d command=%d\n",int(picture),opened,selected,closed,command);
        CHECK(picture && opened==1 && selected==1 && closed==1 && command==101);
        PostMessageW(h,WM_KEYDOWN,VK_ESCAPE,0);
        CHECK(TrackPopupMenu(file,TPM_RETURNCMD,at.x,at.y,0,h,nullptr)==0);
        CHECK(!GetCapture() && closed==2);
        PostMessageW(h,WM_LBUTTONUP,0,MAKELPARAM(15,10));
        CHECK(TrackPopupMenu(file,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,0,h,nullptr)==101);
        CHECK(closed==2);
        PostMessageW(h,WM_KEYDOWN,VK_UP,0);
        PostMessageW(h,WM_KEYDOWN,VK_RIGHT,0);
        PostMessageW(h,WM_KEYDOWN,VK_RETURN,0);
        CHECK(TrackPopupMenu(file,TPM_RETURNCMD,at.x,at.y,0,h,nullptr)==105);
        PostMessageW(h,WM_KEYDOWN,VK_DOWN,0);
        PostMessageW(h,WM_KEYDOWN,VK_DOWN,0);
        PostMessageW(h,WM_KEYDOWN,VK_RETURN,0);
        SendMessageW(h,WM_LBUTTONDOWN,0,MAKELPARAM(6,-9));
        drain();
        CHECK(command==103 && source==0);
        SetFocus(ok);
        CHECK(SetTimer(nullptr,0,30,dismiss));
        CHECK(MessageBoxW(h,L"Continue?",L"YOURS",MB_OKCANCEL|MB_ICONWARNING)==IDOK);
        CHECK(IsWindowEnabled(h) && GetFocus()==ok);
#endif
    }
    CHECK(DestroyAcceleratorTable(table));
    CHECK(DestroyWindow(h));
    CHECK(!IsMenu(menu) && !IsMenu(file) && !IsMenu(sub));
    std::puts("PASS menu_test");
    return 0;
}
