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
#include <cstddef>
#include <cstdint>
#define WINAPI
#define CALLBACK
#define APIENTRY
#define TRUE 1
#define FALSE 0
#define LOWORD(x) ((WORD)((DWORD_PTR)(x) & 65535))
#define HIWORD(x) ((WORD)(((DWORD_PTR)(x) >> 16) & 65535))
#define MAKELONG(a, b) ((LONG)((WORD)(a) | ((DWORD)(WORD)(b) << 16)))
#define MAKELPARAM(a, b) ((LPARAM)(DWORD)MAKELONG(a, b))
#define MAKEWPARAM(a, b) ((WPARAM)(DWORD)MAKELONG(a, b))
#define MAKEINTRESOURCEW(i) ((LPWSTR)(uintptr_t)(WORD)(i))
using LONG = int;
using INT = int;
using BOOL = int;
using DWORD = unsigned;
using UINT = unsigned;
using ULONG = unsigned;
using COLORREF = unsigned;
using WORD = unsigned short;
using ATOM = WORD;
using BYTE = unsigned char;
using SHORT = short;
using WCHAR = wchar_t;
using LPWSTR = WCHAR *;
using LPCWSTR = const WCHAR *;
using LPCSTR = const char *;
using LPSTR = char *;
using LONG_PTR = intptr_t;
using LPARAM = intptr_t;
using LRESULT = intptr_t;
using ULONG_PTR = uintptr_t;
using DWORD_PTR = uintptr_t;
using UINT_PTR = uintptr_t;
using WPARAM = uintptr_t;
using HANDLE = void *;
using LPVOID = void *;
using HGDIOBJ = HANDLE;
using LPBYTE = BYTE *;
#define Y_HANDLE(t) using t = struct t##__ *
Y_HANDLE(HWND);
Y_HANDLE(HDC);
Y_HANDLE(HINSTANCE);
Y_HANDLE(HMENU);
Y_HANDLE(HICON);
Y_HANDLE(HBRUSH);
Y_HANDLE(HPEN);
Y_HANDLE(HFONT);
Y_HANDLE(HBITMAP);
Y_HANDLE(HRGN);
Y_HANDLE(HMONITOR);
Y_HANDLE(HIMAGELIST);
Y_HANDLE(HGLOBAL);
#undef Y_HANDLE
using HMODULE = HINSTANCE;
using HCURSOR = HICON;
struct RECT {
    LONG left, top, right, bottom;
};
using LPRECT = RECT *;
using LPCRECT = const RECT *;
struct POINT {
    LONG x, y;
};
using LPPOINT = POINT *;
struct SIZE {
    LONG cx, cy;
};
using WNDPROC = LRESULT(CALLBACK *)(HWND, UINT, WPARAM, LPARAM);
using TIMERPROC = void(CALLBACK *)(HWND, UINT, UINT_PTR, DWORD);
struct MSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
    DWORD lPrivate;
};
using LPMSG = MSG *;
struct WNDCLASSEXW {
    UINT cbSize, style;
    WNDPROC lpfnWndProc;
    int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCWSTR lpszMenuName, lpszClassName;
    HICON hIconSm;
};
struct CREATESTRUCTW {
    void *lpCreateParams;
    HINSTANCE hInstance;
    HMENU hMenu;
    HWND hwndParent;
    int cy, cx, y, x;
    LONG style;
    LPCWSTR lpszName, lpszClass;
    DWORD dwExStyle;
};
struct WINDOWPOS {
    HWND hwnd, hwndInsertAfter;
    int x, y, cx, cy;
    UINT flags;
};
struct PAINTSTRUCT {
    HDC hdc;
    BOOL fErase;
    RECT rcPaint;
    BOOL fRestore, fIncUpdate;
    BYTE rgbReserved[32];
};
#include "constants.h"

#define PM_REMOVE 1
#define PM_NOREMOVE 0
#define WM_QUIT 18
#define WM_MOVE 3
#define WM_KILLFOCUS 8
#define WM_ENABLE 10
#define WM_GETTEXT 13
#define WM_SETTEXT 12
#define WM_GETTEXTLENGTH 14
#define WM_KEYUP 257
#define WS_DISABLED 0x08000000
#define SWP_HIDEWINDOW 128
#define SWP_NOREDRAW 8
#define SWP_NOSENDCHANGING 1024
#define WM_USER 1024
#define CS_HREDRAW 2
#define CS_VREDRAW 1
#define IDC_ARROW MAKEINTRESOURCEW(32512)
#define CreateWindowW(c, t, s, x, y, w, h, p, m, i, d) CreateWindowExW(0, c, t, s, x, y, w, h, p, m, i, d)
using WNDENUMPROC = BOOL(CALLBACK *)(HWND, LPARAM);
ATOM RegisterClassExW(const WNDCLASSEXW *);
HWND CreateWindowExW(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
BOOL DestroyWindow(HWND);
BOOL IsWindow(HWND);
BOOL IsChild(HWND, HWND);
HWND GetParent(HWND);
HWND GetAncestor(HWND, UINT);
HWND GetWindow(HWND, UINT);
HWND GetDlgItem(HWND, int);
BOOL EnumChildWindows(HWND, WNDENUMPROC, LPARAM);
BOOL ShowWindow(HWND, int);
BOOL IsWindowVisible(HWND);
BOOL IsWindowEnabled(HWND);
BOOL EnableWindow(HWND, BOOL);
BOOL SetWindowPos(HWND, HWND, int, int, int, int, UINT);
BOOL GetClientRect(HWND, LPRECT);
BOOL GetWindowRect(HWND, LPRECT);
BOOL ClientToScreen(HWND, POINT *);
BOOL ScreenToClient(HWND, POINT *);
BOOL SetPropW(HWND, LPCWSTR, HANDLE);
HANDLE GetPropW(HWND, LPCWSTR);
HANDLE RemovePropW(HWND, LPCWSTR);
LONG_PTR SetWindowLongPtrW(HWND, int, LONG_PTR);
LONG_PTR GetWindowLongPtrW(HWND, int);
int GetClassNameW(HWND, LPWSTR, int);
int GetWindowTextW(HWND, LPWSTR, int);
int GetWindowTextLengthW(HWND);
BOOL SetWindowTextW(HWND, LPCWSTR);
HWND GetFocus();
HWND SetFocus(HWND);
HWND SetCapture(HWND);
HWND GetCapture();
BOOL ReleaseCapture();
HWND GetActiveWindow();
LRESULT DefWindowProcW(HWND, UINT, WPARAM, LPARAM);
LRESULT SendMessageW(HWND, UINT, WPARAM, LPARAM);
BOOL PostMessageW(HWND, UINT, WPARAM, LPARAM);
void PostQuitMessage(int);
BOOL GetMessageW(MSG *, HWND, UINT, UINT);
BOOL PeekMessageW(MSG *, HWND, UINT, UINT, UINT);
BOOL TranslateMessage(const MSG *);
LRESULT DispatchMessageW(const MSG *);
LONG GetMessageTime();
UINT_PTR SetTimer(HWND, UINT_PTR, UINT, TIMERPROC);
BOOL KillTimer(HWND, UINT_PTR);
BOOL InvalidateRect(HWND, LPCRECT, BOOL);
BOOL UpdateWindow(HWND);
HDC BeginPaint(HWND, PAINTSTRUCT *);
BOOL EndPaint(HWND, const PAINTSTRUCT *);
DWORD GetTickCount();
uint64_t GetTickCount64();
void Sleep(DWORD);
HMODULE GetModuleHandleW(LPCWSTR);
DWORD GetLastError();
#define RGB(r, g, b) ((COLORREF)((BYTE)(r) | ((WORD)(BYTE)(g) << 8) | ((DWORD)(BYTE)(b) << 16)))
#define CLR_INVALID 0xffffffffu
#define WHITE_BRUSH 0
#define BLACK_BRUSH 4
#define NULL_BRUSH 5
#define WHITE_PEN 6
#define BLACK_PEN 7
#define NULL_PEN 8
#define SYSTEM_FONT 13
#define DEFAULT_GUI_FONT 17
#define DC_BRUSH 18
#define DC_PEN 19
#define TRANSPARENT 1
#define OPAQUE 2
#define NULLREGION 1
#define SIMPLEREGION 2
#define COMPLEXREGION 3
#define RGN_COPY 5
#define LF_FACESIZE 32
#define TA_CENTER 6
#define TA_RIGHT 2
#define TA_BOTTOM 8
struct BITMAPINFOHEADER {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
};
struct RGBQUAD {
    BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved;
};
struct BITMAPINFO {
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD bmiColors[1];
};
struct BITMAP {
    LONG bmType, bmWidth, bmHeight, bmWidthBytes;
    WORD bmPlanes, bmBitsPixel;
    void *bmBits;
};
struct LOGFONTW {
    LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
    BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet, lfOutPrecision, lfClipPrecision, lfQuality,
        lfPitchAndFamily;
    WCHAR lfFaceName[32];
};
struct TEXTMETRICW {
    LONG tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth, tmMaxCharWidth,
        tmWeight, tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY;
    WCHAR tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar;
    BYTE tmItalic, tmUnderlined, tmStruckOut, tmPitchAndFamily, tmCharSet;
};
struct LOGBRUSH {
    UINT lbStyle;
    COLORREF lbColor;
    ULONG_PTR lbHatch;
};
HDC GetDC(HWND);
int ReleaseDC(HWND, HDC);
HDC CreateCompatibleDC(HDC);
BOOL DeleteDC(HDC);
HBITMAP CreateCompatibleBitmap(HDC, int, int);
HBITMAP CreateDIBSection(HDC, const BITMAPINFO *, UINT, void **, HANDLE, DWORD);
HBITMAP CreateBitmap(int, int, UINT, UINT, const void *);
HBRUSH CreateSolidBrush(COLORREF);
HPEN CreatePen(int, int, COLORREF);
HPEN ExtCreatePen(DWORD, DWORD, const LOGBRUSH *, DWORD, const DWORD *);
HGDIOBJ GetStockObject(int);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
BOOL DeleteObject(HGDIOBJ);
int GetObjectW(HGDIOBJ, int, void *);
int SaveDC(HDC);
BOOL RestoreDC(HDC, int);
int SetBkMode(HDC, int);
COLORREF SetTextColor(HDC, COLORREF);
COLORREF SetBkColor(HDC, COLORREF);
COLORREF SetDCBrushColor(HDC, COLORREF);
COLORREF SetDCPenColor(HDC, COLORREF);
UINT SetTextAlign(HDC, UINT);
BOOL MoveToEx(HDC, int, int, POINT *);
BOOL LineTo(HDC, int, int);
BOOL Polyline(HDC, const POINT *, int);
BOOL Ellipse(HDC, int, int, int, int);
BOOL RoundRect(HDC, int, int, int, int, int, int);
BOOL Rectangle(HDC, int, int, int, int);
int FillRect(HDC, LPCRECT, HBRUSH);
int FrameRect(HDC, LPCRECT, HBRUSH);
BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
BOOL PatBlt(HDC, int, int, int, int, DWORD);
COLORREF GetPixel(HDC, int, int);
BOOL SetPixelV(HDC, int, int, COLORREF);
int SetROP2(HDC, int);
BOOL GetViewportOrgEx(HDC, POINT *);
BOOL SetViewportOrgEx(HDC, int, int, POINT *);
HRGN CreateRoundRectRgn(int, int, int, int, int, int);
HRGN CreateRectRgn(int, int, int, int);
int OffsetRgn(HRGN, int, int);
int ExtSelectClipRgn(HDC, HRGN, int);
int ExcludeClipRect(HDC, int, int, int, int);
int IntersectClipRect(HDC, int, int, int, int);
int SelectClipRgn(HDC, HRGN);
HFONT CreateFontIndirectW(const LOGFONTW *);
HFONT CreateFontW(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCWSTR);
BOOL GetTextMetricsW(HDC, TEXTMETRICW *);
BOOL GetTextExtentPoint32W(HDC, LPCWSTR, int, SIZE *);
BOOL TextOutW(HDC, int, int, LPCWSTR, int);
int DrawTextW(HDC, LPCWSTR, int, LPRECT, UINT);
HANDLE AddFontMemResourceEx(void *, DWORD, void *, DWORD *);
BOOL RemoveFontMemResourceEx(HANDLE);
BOOL GdiFlush();
COLORREF GetSysColor(int);
HBRUSH GetSysColorBrush(int);
