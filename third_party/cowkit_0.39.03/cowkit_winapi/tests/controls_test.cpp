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
    std::ofstream out("controls.png", std::ios::binary);
    out.write(reinterpret_cast<const char *>(png.data()), png.size());
    out.close();
    return bool(out);
}
#include <cstring>
#include <cwchar>
#include <uxtheme.h>
#ifndef _WIN32
#include "../core/state.h"
#endif
static int clicks[32], paints[32], colors[32];
static bool badItem, destroyOnClick, selectedDraw;
static LRESULT CALLBACK host(HWND h,UINT m,WPARAM a,LPARAM b) {
    if (m==WM_COMMAND && b) {
        int id=LOWORD(a);
        if (id<32) ++clicks[id];
        std::printf("WM_COMMAND id=%d code=%u source=%d\n",id,unsigned(HIWORD(a)),GetDlgCtrlID(HWND(b)));
        if (destroyOnClick && id==15) DestroyWindow(HWND(b));
        return 0;
    }
    if (m==WM_DRAWITEM) {
        auto &item=*reinterpret_cast<DRAWITEMSTRUCT *>(b);
        if (a<32) ++paints[a];
        if (a==10 && (item.itemState & ODS_SELECTED)) selectedDraw=true;
        badItem |= item.CtlID!=a || !item.hDC || !item.hwndItem ||
                   item.CtlType!=UINT(a==10 ? ODT_BUTTON : ODT_STATIC);
        std::fprintf(stderr,"WM_DRAWITEM id=%u type=%u action=%u state=%u\n",item.CtlID,item.CtlType,
                     item.itemAction,item.itemState);
        FillRect(item.hDC,&item.rcItem,GetSysColorBrush(COLOR_HIGHLIGHT));
        if (IsWindowVisible(item.hwndItem)) {
            SetTextColor(item.hDC,RGB(255,255,255));
            SetBkMode(item.hDC,TRANSPARENT);
            DrawTextW(item.hDC,a==10 ? L"Owner-drawn button" : L"Owner-drawn static",
                      -1,&item.rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        return TRUE;
    }
    if (m==WM_CTLCOLORSTATIC && b) {
        int id=GetDlgCtrlID(HWND(b));
        if (id>=0 && id<32) ++colors[id];
        std::fprintf(stderr,"WM_CTLCOLORSTATIC id=%d\n",id);
        SetTextColor(HDC(a),RGB(0,30,100));
        SetBkMode(HDC(a),TRANSPARENT);
        return LRESULT(GetSysColorBrush(COLOR_BTNFACE));
    }
    return DefWindowProcW(h,m,a,b);
}
static bool snapshot(HWND h) {
    RECT r{};
    GetClientRect(h,&r);
    auto src=GetDC(h);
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
int main(int argc,char **argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    bool hidden=argc==2 && !std::strcmp(argv[1],"--hidden");
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof wc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpfnWndProc=host;
    wc.lpszClassName=L"YoursControls";
    wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    CHECK(RegisterClassExW(&wc));
    auto h=CreateWindowExW(0,wc.lpszClassName,L"YOURS W4",WS_POPUP,30,30,440,280,
                           nullptr,nullptr,wc.hInstance,nullptr);
    CHECK(h);
    std::vector<HWND> children;
    auto make=[&](int id,LPCWSTR cls,LPCWSTR title,DWORD style,int x,int y,int width,int height) {
        auto k=CreateWindowExW(0,cls,title,style|WS_CHILD|WS_VISIBLE,x,y,width,height,h,
                               HMENU(intptr_t(id)),wc.hInstance,nullptr);
#ifdef _WIN32
        if (k) SetWindowTheme(k,L"",L"");
#endif
        children.push_back(k);
        return k;
    };
    auto group=make(1,L"BUTTON",L"Display",BS_GROUPBOX,10,8,420,116);
    auto check=make(2,L"Button",L"Show horizon",BS_AUTOCHECKBOX,22,34,174,24);
    auto first=make(3,L"BUTTON",L"Local",BS_AUTORADIOBUTTON|WS_GROUP,22,68,95,24);
    auto second=make(4,L"button",L"UTC",BS_AUTORADIOBUTTON,126,68,80,24);
    auto other=make(5,L"BUTTON",L"Independent",BS_AUTORADIOBUTTON|WS_GROUP,225,68,175,24);
    auto push=make(6,L"BUTTON",L"Apply",BS_DEFPUSHBUTTON,225,30,182,30);
    auto label=make(7,L"STATIC",L"Status",SS_NOTIFY|SS_CENTERIMAGE|SS_CENTER,12,134,150,32);
    auto plain=make(8,L"Static",L"Long observation site name goes here, longitude and latitude",SS_ENDELLIPSIS|SS_CENTERIMAGE,172,134,255,32);
    auto edge=make(9,L"STATIC",L"",SS_ETCHEDHORZ,12,170,414,2);
    auto own=make(10,L"BUTTON",L"",BS_OWNERDRAW,14,185,175,30);
    auto custom=make(11,L"STATIC",L"",SS_OWNERDRAW,202,185,220,30);
    auto manual=make(12,L"BUTTON",L"Manual",BS_CHECKBOX,15,227,110,30);
    auto multi=make(13,L"BUTTON",L"Two\nlines",BS_PUSHBUTTON|BS_MULTILINE,132,224,132,46);
    auto pic=make(14,L"STATIC",L"",SS_BITMAP|SS_CENTERIMAGE,278,230,26,26);
    auto self=make(15,L"BUTTON",L"Close",BS_PUSHBUTTON,320,230,100,30);
    for (auto k:children) CHECK(k && GetDlgItem(h,GetDlgCtrlID(k))==k);
    CHECK(group && edge && multi && plain && own);
    if (!hidden) ShowWindow(h,SW_SHOW);
    auto send=[](HWND k,UINT m,WPARAM a=0,LPARAM b=0){return SendMessageW(k,m,a,b);};
    auto font=GetStockObject(DEFAULT_GUI_FONT);
    send(label,WM_SETFONT,WPARAM(font),TRUE);
    CHECK(send(label,WM_GETFONT)==LRESULT(font));
    CHECK(SetWindowTextW(label,L"Observer"));
    wchar_t text[32]{};
    CHECK(GetWindowTextW(label,text,32)==8 && !std::wcscmp(text,L"Observer"));
    CHECK(MoveWindow(label,12,134,150,32,FALSE));
    send(check,BM_CLICK);
    CHECK(send(check,BM_GETCHECK)==BST_CHECKED && clicks[2]==1);
    send(manual,BM_CLICK);
    CHECK(!send(manual,BM_GETCHECK));
    send(manual,BM_SETCHECK,BST_CHECKED);
    CHECK(send(manual,BM_GETCHECK)==BST_CHECKED);
    send(other,BM_CLICK); send(first,BM_CLICK); send(second,BM_CLICK);
    CHECK(!send(first,BM_GETCHECK) && send(second,BM_GETCHECK) && send(other,BM_GETCHECK));
    send(push,WM_KEYDOWN,VK_SPACE); send(push,WM_KEYUP,VK_SPACE);
    CHECK(clicks[6]==1);
    send(push,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(4,4));
    send(push,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(-5,-5));
    send(push,WM_LBUTTONUP,0,MAKELPARAM(-5,-5));
    CHECK(clicks[6]==1);
    send(push,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(4,4));
    send(push,WM_LBUTTONUP,0,MAKELPARAM(4,4));
    CHECK(clicks[6]==2);
    send(label,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(3,3));
    send(label,WM_LBUTTONUP,0,MAKELPARAM(3,3));
    CHECK(clicks[7]==1);
#ifndef _WIN32
    CHECK(yours::hitChild(h,{15,136})==label && yours::hitChild(h,{184,140})==h);
    CHECK(yours::hitChild(h,{16,17})==h && yours::hitChild(h,{26,40})==check);
    CHECK(!yours::acceptsPointerFocus(label) && yours::acceptsPointerFocus(push));
    CHECK(yours::pointerMessage(label,WM_LBUTTONDOWN,{2,3})==WM_LBUTTONDOWN);
    CHECK(yours::pointerMessage(label,WM_LBUTTONDOWN,{3,4})==WM_LBUTTONDBLCLK);
    EnableWindow(push,FALSE); send(push,BM_CLICK); CHECK(clicks[6]==2); EnableWindow(push,TRUE);
    send(push,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(4,4));
    SetCapture(check); send(push,WM_LBUTTONUP,0,MAKELPARAM(4,4)); ReleaseCapture();
    CHECK(clicks[6]==2 && !(send(push,BM_GETSTATE)&BST_PUSHED));
#endif
    auto dc=GetDC(h);
    auto bmp=CreateCompatibleBitmap(dc,8,8);
    CHECK(bmp);
    send(pic,STM_SETIMAGE,IMAGE_BITMAP,LPARAM(bmp));
    CHECK(send(pic,STM_GETIMAGE,IMAGE_BITMAP)==LRESULT(bmp));
    ReleaseDC(h,dc);
    if (!hidden) {
        UpdateWindow(h);
        for (auto k:children) { InvalidateRect(k,nullptr,TRUE); UpdateWindow(k); }
        send(own,BM_CLICK);
        CHECK(clicks[10]==1);
        std::fprintf(stderr,"owner-selected=%d\n",int(selectedDraw));
#ifndef _WIN32
        CHECK(selectedDraw);
#endif
        CHECK(colors[7]>0 && paints[10]>0 && paints[11]>0 && !badItem);
        CHECK(snapshot(h));
    } else {
        for (auto k:{edge,own,custom,pic}) {
            InvalidateRect(k,nullptr,TRUE);
            send(k,WM_PAINT);
        }
#ifndef _WIN32
        CHECK(paints[10] && paints[11] && !badItem);
        auto probe=GetDC(custom);
        CHECK(GetPixel(probe,4,4)==GetSysColor(COLOR_HIGHLIGHT));
        ReleaseDC(custom,probe);
#endif
    }
    send(pic,STM_SETIMAGE,IMAGE_BITMAP,0);
    DeleteObject(bmp);
    destroyOnClick=true;
    send(self,BM_CLICK);
    CHECK(!IsWindow(self) && clicks[15]==1);
    CHECK(DestroyWindow(h) && !IsWindow(check));
    std::puts("PASS controls_test");
    return 0;
}
