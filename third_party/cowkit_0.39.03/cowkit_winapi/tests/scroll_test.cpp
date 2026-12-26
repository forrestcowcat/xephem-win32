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
        } \
    } while (0)
#include <cstring>
#ifdef _WIN32
#include <uxtheme.h>
#endif
static int last=-1, track=-1, endCount=0;
static HWND source;
static UINT axis;
static LPARAM sizeSeen;
static LRESULT CALLBACK host(HWND h,UINT m,WPARAM a,LPARAM b) {
    if (m==WM_SIZE) sizeSeen=b;
    if (m==WM_HSCROLL || m==WM_VSCROLL) {
        axis=m;
        source=HWND(b);
        if (LOWORD(a)==SB_ENDSCROLL) ++endCount;
        else last=LOWORD(a);
        if (LOWORD(a)==SB_THUMBTRACK || LOWORD(a)==SB_THUMBPOSITION) {
            SCROLLINFO s{};
            s.cbSize=sizeof s;
            s.fMask=SIF_TRACKPOS;
            if (GetScrollInfo(source ? source : h,source ? SB_CTL : m==WM_VSCROLL ? SB_VERT : SB_HORZ,&s))
                track=s.nTrackPos;
        }
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
int main(int argc,char **argv) {
    bool hidden=argc>1 && !std::strcmp(argv[1],"--hidden");
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof wc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpfnWndProc=host;
    wc.lpszClassName=L"YoursScroll";
    CHECK(RegisterClassExW(&wc));
    HWND h=CreateWindowExW(0,wc.lpszClassName,L"YOURS W4a",WS_POPUP|WS_VSCROLL|WS_HSCROLL,
                           30,30,320,240,nullptr,nullptr,wc.hInstance,nullptr);
    CHECK(h);
#ifdef _WIN32
    SetWindowTheme(h,L"",L"");
#endif
    if (!hidden) ShowWindow(h,SW_SHOW);
    RECT r{},outer{};
    CHECK(GetWindowRect(h,&outer) && GetClientRect(h,&r));
    CHECK(r.right<outer.right-outer.left && r.bottom<outer.bottom-outer.top);
    SCROLLINFO s{sizeof(s),SIF_RANGE|SIF_PAGE|SIF_POS,-5,200000,100,300000,0};
    CHECK(SetScrollInfo(h,SB_VERT,&s,TRUE)==199901);
    SCROLLINFO q{};
    q.cbSize=sizeof q;
    q.fMask=SIF_ALL;
    CHECK(GetScrollInfo(h,SB_VERT,&q) && q.nMin==-5 && q.nMax==200000 && q.nPage==100 && q.nPos==199901);
    CHECK(SetScrollPos(h,SB_VERT,-15,TRUE)==199901 && GetScrollPos(h,SB_VERT)==-5);
    s.nPos=77;
    CHECK(SetScrollInfo(h,SB_HORZ,&s,TRUE)==77 && GetScrollPos(h,SB_VERT)==-5);
    s.nPage=400000;
    SetScrollInfo(h,SB_HORZ,&s,TRUE);
    CHECK(GetClientRect(h,&outer) && outer.bottom>r.bottom && outer.right==r.right);
    CHECK(GetScrollInfo(h,SB_HORZ,&q) && q.nPage==200006);
    s.fMask|=SIF_DISABLENOSCROLL;
    SetScrollInfo(h,SB_HORZ,&s,TRUE);
    ShowScrollBar(h,SB_HORZ,TRUE);
    CHECK(GetClientRect(h,&outer) && outer.bottom==r.bottom);
    s.nPage=100;
    SetScrollInfo(h,SB_HORZ,&s,TRUE);
    std::puts("range page position geometry OK");
    UpdateWindow(h);
#ifndef _WIN32
    // Inject frame coordinates only into YOURS. Native nonclient tracking
    // enters a modal loop, so it needs a real pointer for comparison.
    auto mouse=[&](UINT m,int x,int y){SendMessageW(h,m,0,MAKELPARAM(x,y));};
    mouse(WM_LBUTTONDOWN,r.right+4,22);
    CHECK(last==SB_THUMBTRACK && !source && axis==WM_VSCROLL && GetCapture()==h);
    mouse(WM_MOUSEMOVE,r.right+4,160);
    CHECK(track>65535 && GetScrollPos(h,SB_VERT)==-5);
    mouse(WM_LBUTTONUP,r.right+4,160);
    CHECK(last==SB_THUMBPOSITION && endCount==1 && !GetCapture());
    mouse(WM_LBUTTONDOWN,4,r.bottom+4);
    CHECK(last==SB_LINELEFT && axis==WM_HSCROLL);
    mouse(WM_LBUTTONUP,4,r.bottom+4);
    CHECK(endCount==2);
    mouse(WM_LBUTTONDOWN,130,r.bottom+4);
    CHECK(last==SB_PAGERIGHT);
    SendMessageW(h,WM_CANCELMODE,0,0);
    CHECK(!GetCapture() && endCount==3);
    CHECK(MoveWindow(h,20,20,330,250,TRUE));
    CHECK(GetClientRect(h,&r) && sizeSeen==MAKELPARAM(r.right,r.bottom));
#endif
    HWND k=CreateWindowExW(0,L"SCROLLBAR",L"",WS_VISIBLE|WS_CHILD|SBS_VERT,90,60,17,110,
                            h,HMENU(12),wc.hInstance,nullptr);
    CHECK(k);
#ifdef _WIN32
    SetWindowTheme(k,L"",L"");
#endif
    CHECK(SetScrollInfo(k,SB_CTL,&s,TRUE)==77 && GetScrollPos(k,SB_CTL)==77);
    CHECK(GetScrollPos(h,SB_VERT)==-5);
#ifndef _WIN32
    SendMessageW(k,WM_KEYDOWN,VK_NEXT,0);
    CHECK(last==SB_PAGEDOWN && source==k && axis==WM_VSCROLL);
    SendMessageW(k,WM_LBUTTONDOWN,0,MAKELPARAM(6,4));
    CHECK(source==k && last==SB_LINEUP);
    SendMessageW(k,WM_LBUTTONUP,0,MAKELPARAM(6,4));
#endif
    std::puts("standalone OK");
    UpdateWindow(h);
    RECT sub{2,2,42,42},u{};
    auto dc=GetDC(h);
    CHECK(dc && SetPixelV(dc,4,5,RGB(25,75,125)));
    ReleaseDC(h,dc);
    CHECK(ScrollWindowEx(h,3,0,&sub,nullptr,nullptr,&u,SW_INVALIDATE|SW_ERASE)==SIMPLEREGION);
    CHECK(u.left==2 && u.right==5 && u.top==2 && u.bottom==42);
    dc=GetDC(h);
    CHECK(GetPixel(dc,7,5)==RGB(25,75,125));
    ReleaseDC(h,dc);
    UpdateWindow(h);
    RECT clip{10,10,20,20};
    CHECK(ScrollWindowEx(h,0,-50,&sub,&clip,nullptr,&u,0)==SIMPLEREGION);
    CHECK(u.left==10 && u.top==10 && u.right==20 && u.bottom==20);
    auto region=CreateRectRgn(0,0,0,0);
    CHECK(ScrollWindowEx(h,-2,4,&sub,nullptr,region,&u,0)==COMPLEXREGION);
    dc=GetDC(h);
    CHECK(SelectClipRgn(dc,region)==COMPLEXREGION);
    CHECK(GetPixel(dc,10,12)==CLR_INVALID && GetPixel(dc,40,12)!=CLR_INVALID);
    ReleaseDC(h,dc);
    DeleteObject(region);
    CHECK(ScrollWindowEx(h,0,0,nullptr,nullptr,nullptr,&u,0)==NULLREGION);
    RECT before{},after{};
    GetWindowRect(k,&before);
    ScrollWindowEx(h,7,5,nullptr,nullptr,nullptr,nullptr,SW_SCROLLCHILDREN|SW_INVALIDATE);
    GetWindowRect(k,&after);
    CHECK(after.left==before.left+7 && after.top==before.top+5);
    CHECK(DestroyWindow(h));
    std::puts("PASS scroll_test");
    return 0;
}
