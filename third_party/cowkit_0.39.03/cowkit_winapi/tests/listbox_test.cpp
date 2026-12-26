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
    std::ofstream out("listbox.png", std::ios::binary);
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
static int changes,doubles;
static bool badSource,destroyOnSelect;
static LRESULT CALLBACK host(HWND h,UINT m,WPARAM a,LPARAM b) {
    if (m==WM_COMMAND && b && (HIWORD(a)==LBN_SELCHANGE || HIWORD(a)==LBN_DBLCLK)) {
        badSource |= GetDlgItem(h,LOWORD(a))!=HWND(b);
        if (HIWORD(a)==LBN_SELCHANGE) ++changes;
        else ++doubles;
        if (destroyOnSelect) DestroyWindow(HWND(b));
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
static LRESULT send(HWND h,UINT m,WPARAM a=0,LPARAM b=0) { return SendMessageW(h,m,a,b); }
int main(int argc,char **argv) {
    bool hidden=argc>1 && !std::strcmp(argv[1],"--hidden");
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof wc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpfnWndProc=host;
    wc.lpszClassName=L"YoursList";
    wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    CHECK(RegisterClassExW(&wc));
    auto h=CreateWindowExW(0,wc.lpszClassName,L"YOURS W4b",WS_POPUP,20,20,560,210,
                           nullptr,nullptr,wc.hInstance,nullptr);
    CHECK(h);
    auto make=[&](int id,int x,DWORD style) {
        auto k=CreateWindowExW(0,L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|
                               LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|style,x,34,172,164,h,
                               HMENU(intptr_t(id)),wc.hInstance,nullptr);
#ifdef _WIN32
        if (k) SetWindowTheme(k,L"",L"");
#endif
        return k;
    };
    auto single=make(1,10,WS_HSCROLL), multi=make(2,194,LBS_MULTIPLESEL), locked=make(3,378,LBS_NOSEL);
    CHECK(single && multi && locked);
    if (!hidden) ShowWindow(h,SW_SHOW);
    const wchar_t *stars[]={L"Altair",L"Betelgeuse",L"Capella",L"Deneb",L"Fomalhaut",L"Polaris",
                            L"Procyon",L"Regulus",L"Rigel",L"Sirius",L"Spica",L"Vega"};
    for (auto k:{single,multi,locked}) {
        CHECK(send(k,LB_GETCOUNT)==0);
        for (int j=0;j<12;++j) CHECK(send(k,LB_ADDSTRING,0,LPARAM(stars[j]))==j);
        CHECK(send(k,LB_GETCOUNT)==12);
    }
    CHECK(send(single,LB_ADDSTRING,0,LPARAM(L"ALTAIR"))==12);
    CHECK(send(single,LB_FINDSTRINGEXACT,WPARAM(-1),LPARAM(L"aLtAiR"))==0);
    CHECK(send(single,LB_FINDSTRINGEXACT,0,LPARAM(L"altair"))==12);
    CHECK(send(single,LB_FINDSTRINGEXACT,12,LPARAM(L"ALTAIR"))==0);
    CHECK(send(single,LB_FINDSTRINGEXACT,0,LPARAM(L"Alt"))==LB_ERR);
    wchar_t buffer[32]{};
    CHECK(send(single,LB_GETTEXTLEN,1)==10);
    CHECK(send(single,LB_GETTEXT,1,LPARAM(buffer))==10 && !std::wcscmp(buffer,L"Betelgeuse"));
    CHECK(send(single,LB_GETTEXTLEN,99)==LB_ERR);
    std::puts("strings exact wrap OK");
    CHECK(send(single,LB_GETCURSEL)==LB_ERR);
    CHECK(send(single,LB_SETCURSEL,3)==3 && send(single,LB_GETCURSEL)==3);
    CHECK(send(single,LB_SETCURSEL,WPARAM(-1))==LB_ERR && send(single,LB_GETCURSEL)==LB_ERR);
    CHECK(send(multi,LB_SETSEL,TRUE,-1)==0 && send(multi,LB_GETSELCOUNT)==12);
    CHECK(send(multi,LB_SETSEL,FALSE,-1)==0);
    for (int j:{1,3,5}) CHECK(send(multi,LB_SETSEL,TRUE,j)==0);
    int selected[3]{};
    CHECK(send(multi,LB_GETSELITEMS,3,LPARAM(selected))==3);
    CHECK(selected[0]==1 && selected[1]==3 && selected[2]==5);
    CHECK(send(multi,LB_GETSEL,1)>0 && send(multi,LB_GETSEL,2)==0);
    CHECK(changes==0 && doubles==0);
    std::puts("single multiple silent OK");
    send(locked,WM_KEYDOWN,VK_DOWN);
    std::printf("NOSEL current=%lld changes=%d\n",static_cast<long long>(send(locked,LB_GETCURSEL)),changes);
    send(locked,LB_SETTOPINDEX,0);
    send(single,LB_SETHORIZONTALEXTENT,340);
    CHECK(send(single,LB_GETHORIZONTALEXTENT)==340);
    CHECK(send(single,LB_SETTOPINDEX,1)==0 && send(single,LB_GETTOPINDEX)==1);
    send(single,WM_VSCROLL,SB_TOP);
    CHECK(send(single,LB_GETTOPINDEX)==0);
    send(single,WM_VSCROLL,SB_LINEDOWN);
    CHECK(send(single,LB_GETTOPINDEX)==1);
    send(single,WM_VSCROLL,SB_TOP);
    CHECK(send(single,LB_SETCURSEL,2)==2);
    std::puts("top extent scroll OK");
#ifndef _WIN32
    auto click=[](HWND k,int row,WPARAM keys=0) {
        int y=int(send(k,LB_GETITEMHEIGHT))*row+4;
        send(k,WM_LBUTTONDOWN,keys,MAKELPARAM(8,y));
        if (IsWindow(k)) send(k,WM_LBUTTONUP,keys,MAKELPARAM(8,y));
    };
    click(single,1);
    CHECK(changes==1 && send(single,LB_GETCURSEL)==1);
    send(single,WM_LBUTTONDBLCLK,0,MAKELPARAM(8,22));
    CHECK(doubles==1 && !badSource);
    send(single,WM_KEYDOWN,VK_DOWN);
    CHECK(changes==2 && send(single,LB_GETCURSEL)==2);
    click(locked,2);
    send(locked,WM_KEYDOWN,VK_DOWN);
    CHECK(changes==2 && send(locked,LB_GETCURSEL)==LB_ERR);
    send(locked,WM_MOUSEWHEEL,MAKEWPARAM(0,-60));
    CHECK(send(locked,LB_GETTOPINDEX)==0);
    send(locked,WM_MOUSEWHEEL,MAKEWPARAM(0,-60));
    CHECK(send(locked,LB_GETTOPINDEX)==3);
    send(locked,LB_SETTOPINDEX,0);
    click(multi,1);
    CHECK(send(multi,LB_GETSEL,1)==0);
    send(multi,WM_KEYDOWN,VK_SPACE);
    CHECK(send(multi,LB_GETSEL,1)>0);
    int prior=changes;
    send(multi,WM_KEYDOWN,VK_DOWN);
    CHECK(changes==prior+1 && send(multi,LB_GETSELCOUNT)==3);
    send(single,WM_HSCROLL,SB_PAGERIGHT);
    CHECK(GetScrollPos(single,SB_HORZ)>0);
    send(single,WM_HSCROLL,SB_LEFT);
    CHECK(GetScrollPos(single,SB_HORZ)==0);
    SetFocus(single);
#endif
    if (!hidden) {
        UpdateWindow(h);
        auto dc=GetDC(h);
        SetBkMode(dc,TRANSPARENT);
        TextOutW(dc,10,8,L"Single",6);
        TextOutW(dc,194,8,L"Multiple",8);
        TextOutW(dc,378,8,L"No selection",12);
        ReleaseDC(h,dc);
        for (auto k:{single,multi,locked}) {
            InvalidateRect(k,nullptr,TRUE);
            UpdateWindow(k);
        }
        CHECK(snapshot(h));
    }
    if (!hidden) {
        send(single,WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        CHECK(send(single,LB_GETITEMHEIGHT)>0);
    }
    send(single,LB_RESETCONTENT);
    CHECK(send(single,LB_GETCOUNT)==0 && send(single,LB_GETCURSEL)==LB_ERR);
    CHECK(send(single,LB_ADDSTRING,0,LPARAM(L"Orion"))==0);
#ifndef _WIN32
    CHECK(MoveWindow(multi,194,34,172,300,TRUE));
    CHECK(!(GetWindowLongPtrW(multi,GWL_STYLE)&WS_VSCROLL));
    CHECK(MoveWindow(multi,194,34,172,108,TRUE));
    CHECK(GetWindowLongPtrW(multi,GWL_STYLE)&WS_VSCROLL);
    auto ext=make(4,10,LBS_EXTENDEDSEL);
    CHECK(ext);
    for (auto star:stars) send(ext,LB_ADDSTRING,0,LPARAM(star));
    click(ext,1);
    click(ext,3,MK_SHIFT);
    click(ext,5,MK_CONTROL);
    CHECK(send(ext,LB_GETSELCOUNT)==4);
    destroyOnSelect=true;
    click(ext,0);
    CHECK(!IsWindow(ext) && !badSource);
    destroyOnSelect=false;
    if (hidden) {
        for (int j=0;j<70000;++j) send(single,LB_ADDSTRING,0,LPARAM(L"x"));
        RECT r{};
        GetClientRect(single,&r);
        send(single,WM_LBUTTONDOWN,0,MAKELPARAM(r.right+6,19));
        CHECK(GetCapture()==single);
        send(single,WM_MOUSEMOVE,0,MAKELPARAM(r.right+6,r.bottom-18));
        CHECK(send(single,LB_GETTOPINDEX)>65535);
        send(single,WM_LBUTTONUP,0,MAKELPARAM(r.right+6,r.bottom-18));
        CHECK(!GetCapture() && send(single,LB_GETTOPINDEX)>65535);
    }
#endif
    CHECK(DestroyWindow(h));
    std::puts("PASS listbox_test");
    return 0;
}
