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
#include <string.h>
#include <wctype.h>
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
using PWSTR = WCHAR *;
using PCWSTR = const WCHAR *;
using LPCSTR = const char *;
using LPSTR = char *;
using LONG_PTR = intptr_t;
using LPARAM = intptr_t;
using LRESULT = intptr_t;
using ULONG_PTR = uintptr_t;
using DWORD_PTR = uintptr_t;
using UINT_PTR = uintptr_t;
using INT_PTR = intptr_t;
using HRESULT = LONG;
using ULONGLONG = unsigned long long;
#define S_OK 0
using LPCVOID = const void *;
#define SUCCEEDED(r) (HRESULT(r) >= 0)
#define FAILED(r) (HRESULT(r) < 0)
#define ERROR_ACCESS_DENIED 5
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
Y_HANDLE(HKEY);
Y_HANDLE(HRSRC);
Y_HANDLE(HDROP);
Y_HANDLE(HTREEITEM);
#undef Y_HANDLE
using HMODULE = HINSTANCE;
using HCURSOR = HICON;
using HGLOBAL = HANDLE;
struct NMHDR {
    HWND hwndFrom;
    UINT_PTR idFrom;
    UINT code;
};
using LPNMHDR = NMHDR *;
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
struct NCCALCSIZE_PARAMS {
    RECT rgrc[3];
    WINDOWPOS *lppos;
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
#define WM_CANCELMODE 0x001f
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
BOOL GetCursorPos(POINT *);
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
void SetLastError(DWORD);
#define HWND_DESKTOP ((HWND)0)
#define WS_EX_LAYOUTRTL 0x00400000u
int MapWindowPoints(HWND, HWND, LPPOINT, UINT);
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

// W4, requested by Forrest Cowcat
#define VK_SPACE 32
#define WM_LBUTTONDBLCLK 0x203
#define BS_CHECKBOX 2
#define BM_GETSTATE 242
#define BM_SETSTATE 243
#define BST_PUSHED 4
#define BST_FOCUS 8
#define SS_CENTER 1
#define SS_RIGHT 2
#define IMAGE_BITMAP 0
#define BS_GROUPBOX 7
#define BS_OWNERDRAW 11
#define BS_LEFT 0x100
#define BS_RIGHT 0x200
#define BS_CENTER 0x300
#define SS_NOTIFY 0x100
#define SS_OWNERDRAW 13
#define SS_ETCHEDHORZ 16
#define SS_CENTERIMAGE 0x200
#define SS_ENDELLIPSIS 0x4000
#define STN_CLICKED 0
#define STN_DBLCLK 1
#define STM_GETICON 369
#define IMAGE_ICON 1
#define ODT_BUTTON 4
#define ODT_STATIC 5
#define ODA_DRAWENTIRE 1
#define ODA_SELECT 2
#define ODA_FOCUS 4
#define ODS_FOCUS 0x10
#define ODS_DEFAULT 0x20
#define DLGC_STATIC 0x100
#define DLGC_BUTTON 0x2000
#define DLGC_RADIOBUTTON 0x40
#define DLGC_DEFPUSHBUTTON 0x10
#define DLGC_UNDEFPUSHBUTTON 0x20
struct DRAWITEMSTRUCT {
    UINT CtlType, CtlID, itemID, itemAction, itemState;
    HWND hwndItem;
    HDC hDC;
    RECT rcItem;
    ULONG_PTR itemData;
};
using LPDRAWITEMSTRUCT = DRAWITEMSTRUCT *;
int GetDlgCtrlID(HWND);
BOOL MoveWindow(HWND, int, int, int, int, BOOL);
BOOL DrawFocusRect(HDC, LPCRECT);
#define SB_HORZ 0
#define SB_ENDSCROLL 8
#define SIF_ALL (SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS)
struct SCROLLINFO {
    UINT cbSize, fMask;
    int nMin, nMax;
    UINT nPage;
    int nPos, nTrackPos;
};
using LPSCROLLINFO = SCROLLINFO *;
using LPCSCROLLINFO = const SCROLLINFO *;
int SetScrollInfo(HWND, int, LPCSCROLLINFO, BOOL);
BOOL GetScrollInfo(HWND, int, LPSCROLLINFO);
#define SB_BOTH 3
#define SB_LINELEFT SB_LINEUP
#define SB_LINERIGHT SB_LINEDOWN
#define SB_PAGELEFT SB_PAGEUP
#define SB_PAGERIGHT SB_PAGEDOWN
#define SB_LEFT SB_TOP
#define SB_RIGHT SB_BOTTOM
#define SW_SCROLLCHILDREN 1
#define SW_INVALIDATE 2
#define SW_ERASE 4
int GetScrollPos(HWND,int);
int SetScrollPos(HWND,int,int,BOOL);
BOOL ShowScrollBar(HWND,int,BOOL);
int ScrollWindowEx(HWND,int,int,LPCRECT,LPCRECT,HRGN,LPRECT,UINT);

// W4b list box messages
#define LBS_NOSEL 0x4000
#define LB_GETTEXT 0x0189
#define LB_GETTEXTLEN 0x018a
#define LB_GETTOPINDEX 0x018e
#define LB_SETCARETINDEX 0x019e
#define LB_GETCARETINDEX 0x019f
#define LB_FINDSTRINGEXACT 0x01a2

// W5 menus, accelerators and dialog navigation
using HACCEL = struct HACCEL__ *;
struct ACCEL { BYTE fVirt; WORD key,cmd; };
using LPACCEL = ACCEL *;
struct MENUITEMINFOW {
    UINT cbSize,fMask,fType,fState,wID;
    HMENU hSubMenu;
    HBITMAP hbmpChecked,hbmpUnchecked;
    ULONG_PTR dwItemData;
    LPWSTR dwTypeData;
    UINT cch;
    HBITMAP hbmpItem;
};
using LPMENUITEMINFOW = MENUITEMINFOW *;
using LPCMENUITEMINFOW = const MENUITEMINFOW *;
#define MF_DISABLED 2
#define MF_MENUBARBREAK 0x20
#define MFT_STRING 0
#define MIIM_ID 2
#define TPM_LEFTALIGN 0
#define TPM_LEFTBUTTON 0
#define TPM_TOPALIGN 0
#define TPM_NONOTIFY 0x80
#define WM_ENTERMENULOOP 0x211
#define WM_EXITMENULOOP 0x212
#define WM_INITMENU 0x116
#define WM_MENUSELECT 0x11f
#define WM_SYSKEYDOWN 0x104
#define WM_SYSKEYUP 0x105
#define WM_SYSCHAR 0x106
#define FVIRTKEY 1
#define FNOINVERT 2
#define FSHIFT 4
#define FCONTROL 8
#define FALT 16
#define VK_TAB 9
#define VK_ESCAPE 27
#define VK_F1 112
#define VK_F10 121
#define DLGC_WANTTAB 2
#define DLGC_WANTALLKEYS 4
#define DLGC_WANTMESSAGE 4
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7
#define MB_ICONERROR 16
#define MB_ICONWARNING 48
#define IDC_WAIT MAKEINTRESOURCEW(32514)
#define IDC_CROSS MAKEINTRESOURCEW(32515)
#define IDC_SIZEALL MAKEINTRESOURCEW(32646)
#define IDC_HAND MAKEINTRESOURCEW(32649)
#define IDC_HELP MAKEINTRESOURCEW(32651)
#define LoadCursor LoadCursorW
HCURSOR LoadCursorW(HINSTANCE,LPCWSTR);
HCURSOR SetCursor(HCURSOR);
HCURSOR GetCursor();
SHORT GetKeyState(int);
HMENU CreateMenu();
HMENU CreatePopupMenu();
BOOL IsMenu(HMENU);
BOOL DestroyMenu(HMENU);
BOOL AppendMenuW(HMENU,UINT,UINT_PTR,LPCWSTR);
BOOL DeleteMenu(HMENU,UINT,UINT);
BOOL RemoveMenu(HMENU,UINT,UINT);
HMENU GetMenu(HWND);
BOOL SetMenu(HWND,HMENU);
BOOL DrawMenuBar(HWND);
int GetMenuItemCount(HMENU);
UINT GetMenuItemID(HMENU,int);
HMENU GetSubMenu(HMENU,int);
UINT GetMenuState(HMENU,UINT,UINT);
BOOL SetMenuItemInfoW(HMENU,UINT,BOOL,LPCMENUITEMINFOW);
BOOL GetMenuItemInfoW(HMENU,UINT,BOOL,LPMENUITEMINFOW);
DWORD CheckMenuItem(HMENU,UINT,UINT);
BOOL CheckMenuRadioItem(HMENU,UINT,UINT,UINT,UINT);
BOOL EnableMenuItem(HMENU,UINT,UINT);
BOOL TrackPopupMenu(HMENU,UINT,int,int,int,HWND,LPCRECT);
BOOL EndMenu();
HACCEL CreateAcceleratorTableW(LPACCEL,int);
BOOL DestroyAcceleratorTable(HACCEL);
int TranslateAcceleratorW(HWND,HACCEL,LPMSG);
BOOL IsDialogMessageW(HWND,LPMSG);
int MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT);

// W6 edit controls, drop-down lists and the clipboard (CowKit 0.38.04)
#define ES_CENTER 1
#define ES_RIGHT 2
#define ES_UPPERCASE 8
#define ES_LOWERCASE 16
#define ES_PASSWORD 32
#define ES_NUMBER 0x2000
#define EM_GETRECT 0xb2
#define EM_SCROLL 0xb5
#define EM_GETMODIFY 0xb8
#define EM_SETMODIFY 0xb9
#define EM_GETLINECOUNT 0xba
#define EM_LINEINDEX 0xbb
#define EM_LINELENGTH 0xc1
#define EM_REPLACESEL 0xc2
#define EM_GETLINE 0xc4
#define EM_LIMITTEXT EM_SETLIMITTEXT
#define EM_CANUNDO 0xc6
#define EM_UNDO 0xc7
#define EM_LINEFROMCHAR 0xc9
#define EM_SETPASSWORDCHAR 0xcc
#define EM_EMPTYUNDOBUFFER 0xcd
#define EM_SETREADONLY 0xcf
#define EM_GETPASSWORDCHAR 0xd2
#define EM_SETMARGINS 0xd3
#define EM_GETMARGINS 0xd4
#define EM_GETLIMITTEXT 0xd5
#define EM_POSFROMCHAR 0xd6
#define EM_CHARFROMPOS 0xd7
#define EC_LEFTMARGIN 1
#define EC_RIGHTMARGIN 2
#define EC_USEFONTINFO 0xffff
#define EN_SETFOCUS 0x100
#define EN_UPDATE 0x400
#define EN_MAXTEXT 0x501
#define EN_HSCROLL 0x601
#define EN_VSCROLL 0x602
#define WM_CUT 0x300
#define WM_PASTE 0x302
#define WM_CLEAR 0x303
#define WM_UNDO 0x304
#define DLGC_HASSETSEL 8
#define VK_BACK 8
#define VK_INSERT 45
#define VK_F4 115
#define IDC_IBEAM MAKEINTRESOURCEW(32513)
#define COLOR_MENU 4
#define COLOR_WINDOW 5
#define COLOR_WINDOWFRAME 6
#define COLOR_MENUTEXT 7
#define COLOR_WINDOWTEXT 8
#define COLOR_BTNSHADOW 16
#define COLOR_GRAYTEXT 17
#define COLOR_BTNHIGHLIGHT 20
#define COLOR_INFOTEXT 23
#define COLOR_INFOBK 24
#define CBS_SIMPLE 1
#define CBS_DROPDOWN 2
#define CBS_DROPDOWNLIST 3
#define CBS_AUTOHSCROLL 0x40
#define CBS_SORT 0x100
#define CBS_HASSTRINGS 0x200
#define CBS_NOINTEGRALHEIGHT 0x400
#define CB_ADDSTRING 0x143
#define CB_DELETESTRING 0x144
#define CB_GETCOUNT 0x146
#define CB_GETCURSEL 0x147
#define CB_GETLBTEXT 0x148
#define CB_GETLBTEXTLEN 0x149
#define CB_INSERTSTRING 0x14a
#define CB_RESETCONTENT 0x14b
#define CB_FINDSTRING 0x14c
#define CB_SELECTSTRING 0x14d
#define CB_SETCURSEL 0x14e
#define CB_SHOWDROPDOWN 0x14f
#define CB_GETITEMDATA 0x150
#define CB_SETITEMDATA 0x151
#define CB_GETITEMHEIGHT 0x154
#define CB_GETDROPPEDSTATE 0x157
#define CB_FINDSTRINGEXACT 0x158
#define CB_ERR (-1)
#define CBN_SELCHANGE 1
#define CBN_SETFOCUS 3
#define CBN_KILLFOCUS 4
#define CBN_DROPDOWN 7
#define CBN_CLOSEUP 8
#define CBN_SELENDOK 9
#define CBN_SELENDCANCEL 10
#define GMEM_FIXED 0
#define GMEM_MOVEABLE 2
#define GMEM_ZEROINIT 0x40
#define GHND 0x42
using SIZE_T = uintptr_t;
HGLOBAL GlobalAlloc(UINT,SIZE_T);
HGLOBAL GlobalFree(HGLOBAL);
LPVOID GlobalLock(HGLOBAL);
BOOL GlobalUnlock(HGLOBAL);
SIZE_T GlobalSize(HGLOBAL);
BOOL OpenClipboard(HWND);
BOOL CloseClipboard();
BOOL EmptyClipboard();
HANDLE SetClipboardData(UINT,HANDLE);
HANDLE GetClipboardData(UINT);
BOOL IsClipboardFormatAvailable(UINT);
HWND GetClipboardOwner();

// W7 (CowKit 0.38.05)
#define DT_BOTTOM 8
#define DT_WORDBREAK 0x10
#define DT_EXPANDTABS 0x40
#define DT_NOCLIP 0x100
#define DT_EXTERNALLEADING 0x200
#define DT_END_ELLIPSIS 0x8000
#define WM_MOUSELAST 0x20e
#define WS_EX_TOPMOST 8
#define WS_EX_DLGMODALFRAME 1
#define WS_CAPTION 0xc00000
#define WS_MAXIMIZE 0x1000000
#define WS_SYSMENU 0x80000
#define WS_MINIMIZEBOX 0x20000
#define WS_OVERLAPPED 0
#define IDC_SIZEWE MAKEINTRESOURCEW(32644)
#define CWP_ALL 0
#define CWP_SKIPINVISIBLE 1
#define CWP_SKIPDISABLED 2
#define CWP_SKIPTRANSPARENT 4
HWND WindowFromPoint(POINT);
HWND ChildWindowFromPointEx(HWND,POINT,UINT);
BOOL RedrawWindow(HWND,LPCRECT,HRGN,UINT);

// W8, the small ones (CowKit 0.38.06)
struct WNDCLASSW {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCWSTR lpszMenuName, lpszClassName;
};
ATOM RegisterClassW(const WNDCLASSW *);
BOOL GetClassInfoExW(HINSTANCE, LPCWSTR, WNDCLASSEXW *);
BOOL GetClassInfoW(HINSTANCE, LPCWSTR, WNDCLASSW *);
LONG GetWindowLongW(HWND, int);
LONG SetWindowLongW(HWND, int, LONG);
BOOL AdjustWindowRect(LPRECT, DWORD, BOOL);
BOOL AdjustWindowRectEx(LPRECT, DWORD, BOOL, DWORD);
using HDWP = struct HDWP__ *;
HDWP BeginDeferWindowPos(int);
HDWP DeferWindowPos(HDWP, HWND, HWND, int, int, int, int, UINT);
BOOL EndDeferWindowPos(HDWP);
BOOL EnumThreadWindows(DWORD, WNDENUMPROC, LPARAM);
BOOL SetForegroundWindow(HWND);
HWND GetForegroundWindow();
BOOL IsIconic(HWND);
BOOL IsZoomed(HWND);
BOOL ValidateRect(HWND, LPCRECT);
HDC GetWindowDC(HWND);
UINT RegisterWindowMessageW(LPCWSTR);
BOOL MessageBeep(UINT);
#define GW_OWNER 4
#define IDI_APPLICATION MAKEINTRESOURCEW(32512)
#define IDI_ERROR MAKEINTRESOURCEW(32513)
#define IDI_QUESTION MAKEINTRESOURCEW(32514)
#define IDI_WARNING MAKEINTRESOURCEW(32515)
#define IDI_INFORMATION MAKEINTRESOURCEW(32516)
#define MB_ICONINFORMATION 64
#define MAKEINTRESOURCE MAKEINTRESOURCEW
#define LoadIcon LoadIconW
HICON LoadIconW(HINSTANCE, LPCWSTR);
struct TRACKMOUSEEVENT {
    DWORD cbSize, dwFlags;
    HWND hwndTrack;
    DWORD dwHoverTime;
};
#define TME_CANCEL 0x80000000u
BOOL TrackMouseEvent(TRACKMOUSEEVENT *);
struct MONITORINFO {
    DWORD cbSize;
    RECT rcMonitor, rcWork;
    DWORD dwFlags;
};
#define MONITOR_DEFAULTTONULL 0
#define MONITOR_DEFAULTTOPRIMARY 1
#define MONITOR_DEFAULTTONEAREST 2
#define MONITORINFOF_PRIMARY 1
HMONITOR MonitorFromWindow(HWND, DWORD);
HMONITOR MonitorFromPoint(POINT, DWORD);
BOOL GetMonitorInfoW(HMONITOR, MONITORINFO *);
#define SM_CYCAPTION 4
#define SM_CXBORDER 5
#define SM_CYBORDER 6
#define SM_CYICON 12
#define SM_CYVSCROLL 20
#define SM_CXHSCROLL 21
#define SM_CXFRAME 32
#define SM_CYFRAME 33
#define SM_CXDOUBLECLK 36
#define SM_CYDOUBLECLK 37
#define SM_CXEDGE 45
#define SM_CXSMICON 49
#define SM_CYSMICON 50
#define SM_CXDRAG 68
#define SM_CYDRAG 69
#define SM_CYMENUCHECK 72
#define SM_XVIRTUALSCREEN 76
#define SM_YVIRTUALSCREEN 77
#define SM_CXVIRTUALSCREEN 78
#define SM_CYVIRTUALSCREEN 79
int GetSystemMetrics(int);
struct NONCLIENTMETRICSW {
    UINT cbSize;
    int iBorderWidth, iScrollWidth, iScrollHeight, iCaptionWidth, iCaptionHeight;
    LOGFONTW lfCaptionFont;
    int iSmCaptionWidth, iSmCaptionHeight;
    LOGFONTW lfSmCaptionFont;
    int iMenuWidth, iMenuHeight;
    LOGFONTW lfMenuFont, lfStatusFont, lfMessageFont;
    int iPaddedBorderWidth;
};
struct HIGHCONTRASTW {
    UINT cbSize;
    DWORD dwFlags;
    LPWSTR lpszDefaultScheme;
};
#define HCF_HIGHCONTRASTON 1
#define SPI_GETWHEELSCROLLLINES 104
BOOL SystemParametersInfoW(UINT, UINT, void *, UINT);
BOOL SetRect(LPRECT, int, int, int, int);
BOOL InflateRect(LPRECT, int, int);
BOOL OffsetRect(LPRECT, int, int);
BOOL IntersectRect(LPRECT, LPCRECT, LPCRECT);
BOOL PtInRect(LPCRECT, POINT);
BOOL IsRectEmpty(LPCRECT);
#define BDR_RAISEDOUTER 1
#define BDR_SUNKENOUTER 2
#define BDR_RAISEDINNER 4
#define BDR_SUNKENINNER 8
#define EDGE_RAISED 5
#define EDGE_SUNKEN 10
#define EDGE_ETCHED 6
#define EDGE_BUMP 9
#define BF_LEFT 1
#define BF_TOP 2
#define BF_RIGHT 4
#define BF_BOTTOM 8
#define BF_RECT 15
#define BF_MIDDLE 0x800
#define BF_ADJUST 0x2000
BOOL DrawEdge(HDC, LPRECT, UINT, UINT);
#define CBM_INIT 4
HBITMAP CreateDIBitmap(HDC, const BITMAPINFOHEADER *, DWORD, const void *, const BITMAPINFO *, UINT);
BOOL ExtTextOutW(HDC, int, int, UINT, LPCRECT, LPCWSTR, UINT, const int *);
#define HORZSIZE 4
#define VERTSIZE 6
#define HORZRES 8
#define VERTRES 10
#define BITSPIXEL 12
#define PLANES 14
#define LOGPIXELSX 88
#define LOGPIXELSY 90
int GetDeviceCaps(HDC, int);
// ---- kernel32
#define MAX_PATH 260
#define CP_ACP 0
#define CP_UTF8 65001
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
#define ERROR_INVALID_PARAMETER 87
#define ERROR_INSUFFICIENT_BUFFER 122
#define ERROR_MOD_NOT_FOUND 126
#define ERROR_ALREADY_EXISTS 183
struct SECURITY_ATTRIBUTES;
using FARPROC = intptr_t(WINAPI *)();
int MultiByteToWideChar(UINT, DWORD, LPCSTR, int, LPWSTR, int);
int WideCharToMultiByte(UINT, DWORD, LPCWSTR, int, LPSTR, int, LPCSTR, BOOL *);
int lstrcmpW(LPCWSTR, LPCWSTR);
int lstrcmpiW(LPCWSTR, LPCWSTR);
int lstrlenW(LPCWSTR);
LPWSTR lstrcpynW(LPWSTR, LPCWSTR, int);
int MulDiv(int, int, int);
DWORD GetFullPathNameW(LPCWSTR, DWORD, LPWSTR, LPWSTR *);
BOOL CreateDirectoryW(LPCWSTR, SECURITY_ATTRIBUTES *);
BOOL RemoveDirectoryW(LPCWSTR);
UINT GetTempFileNameW(LPCWSTR, LPCWSTR, UINT, LPWSTR);
HWND GetNextDlgTabItem(HWND, HWND, BOOL);
HMODULE LoadLibraryW(LPCWSTR);
FARPROC GetProcAddress(HMODULE, LPCSTR);
DWORD GetCurrentThreadId();
union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    };
    int64_t QuadPart;
};
BOOL QueryPerformanceCounter(LARGE_INTEGER *);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *);
struct CRITICAL_SECTION {
    void *lock;
};
void InitializeCriticalSection(CRITICAL_SECTION *);
void DeleteCriticalSection(CRITICAL_SECTION *);
void EnterCriticalSection(CRITICAL_SECTION *);
void LeaveCriticalSection(CRITICAL_SECTION *);

// W8, the rest that XEphem and cowkit_motif use (CowKit 0.38.08)
#define ZeroMemory(p, n) __builtin_memset((p), 0, (n))
#define CopyMemory(to, from, n) __builtin_memcpy((to), (from), (n))
#define MAKELRESULT(a, b) ((LRESULT)(DWORD)MAKELONG(a, b))
#define MAKEWORD(a, b) ((WORD)((BYTE)(a) | ((WORD)(BYTE)(b) << 8)))
#define LOBYTE(w) ((BYTE)((DWORD_PTR)(w) & 255))
#define HIBYTE(w) ((BYTE)(((DWORD_PTR)(w) >> 8) & 255))
#define GetRValue(c) LOBYTE(c)
#define GetGValue(c) LOBYTE(((WORD)(c)) >> 8)
#define GetBValue(c) LOBYTE((c) >> 16)
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
// ---- threads and events
#define INFINITE 0xffffffffu
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define WAIT_FAILED 0xffffffffu
#define WT_EXECUTEDEFAULT 0
#define WT_EXECUTELONGFUNCTION 16
#define ERROR_INVALID_HANDLE 6
#define ERROR_NOT_SUPPORTED 50
#define ERROR_ENVVAR_NOT_FOUND 203
using LPTHREAD_START_ROUTINE = DWORD(WINAPI *)(LPVOID);
using LPDWORD = DWORD *;
HANDLE CreateThread(SECURITY_ATTRIBUTES *, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
BOOL GetExitCodeThread(HANDLE, LPDWORD);
BOOL QueueUserWorkItem(LPTHREAD_START_ROUTINE, LPVOID, ULONG);
HANDLE CreateEventW(SECURITY_ATTRIBUTES *, BOOL, BOOL, LPCWSTR);
BOOL SetEvent(HANDLE);
BOOL ResetEvent(HANDLE);
DWORD WaitForSingleObject(HANDLE, DWORD);
DWORD WaitForMultipleObjects(DWORD, const HANDLE *, BOOL, DWORD);
BOOL CloseHandle(HANDLE);
DWORD GetEnvironmentVariableA(LPCSTR, LPSTR, DWORD);
DWORD GetEnvironmentVariableW(LPCWSTR, LPWSTR, DWORD);
// ---- pipes with a name: NOT PORTED YET (they say so and fail; Linux has its own FIFOs)
struct OVERLAPPED {
    ULONG_PTR Internal, InternalHigh;
    DWORD Offset, OffsetHigh;
    HANDLE hEvent;
};
using LPOVERLAPPED = OVERLAPPED *;
#define PIPE_ACCESS_INBOUND 1
#define PIPE_ACCESS_OUTBOUND 2
#define PIPE_ACCESS_DUPLEX 3
#define PIPE_TYPE_BYTE 0
#define PIPE_READMODE_BYTE 0
#define PIPE_WAIT 0
#define PIPE_NOWAIT 1
#define PIPE_REJECT_REMOTE_CLIENTS 8
#define PIPE_UNLIMITED_INSTANCES 255
#define FILE_FLAG_OVERLAPPED 0x40000000
#define FILE_FLAG_FIRST_PIPE_INSTANCE 0x80000
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define OPEN_EXISTING 3
#define ERROR_IO_PENDING 997
#define ERROR_PIPE_CONNECTED 535
#define ERROR_PIPE_BUSY 231
#define ERROR_BROKEN_PIPE 109
#define ERROR_NO_DATA 232
#define ERROR_MORE_DATA 234
HANDLE CreateNamedPipeW(LPCWSTR, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, SECURITY_ATTRIBUTES *);
BOOL ConnectNamedPipe(HANDLE, LPOVERLAPPED);
BOOL DisconnectNamedPipe(HANDLE);
BOOL SetNamedPipeHandleState(HANDLE, LPDWORD, LPDWORD, LPDWORD);
HANDLE CreateFileW(LPCWSTR, DWORD, DWORD, SECURITY_ATTRIBUTES *, DWORD, DWORD, HANDLE);
BOOL ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
BOOL WriteFile(HANDLE, const void *, DWORD, LPDWORD, LPOVERLAPPED);
BOOL GetOverlappedResult(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
BOOL CancelIo(HANDLE);
// ---- hooks, cursors, the desktop
using HHOOK = struct HHOOK__ *;
using HOOKPROC = LRESULT(CALLBACK *)(int, WPARAM, LPARAM);
struct CWPRETSTRUCT {
    LRESULT lResult;
    LPARAM lParam;
    WPARAM wParam;
    UINT message;
    HWND hwnd;
};
HHOOK SetWindowsHookExW(int, HOOKPROC, HINSTANCE, DWORD);
BOOL UnhookWindowsHookEx(HHOOK);
LRESULT CallNextHookEx(HHOOK, int, WPARAM, LPARAM);
HCURSOR CreateCursor(HINSTANCE, int, int, int, int, const void *, const void *);
BOOL DestroyCursor(HCURSOR);
HWND GetDesktopWindow();
#define SM_CXCURSOR 13
#define SM_CYCURSOR 14
#define IDC_SIZENS MAKEINTRESOURCEW(32645)
#define CS_DBLCLKS 8
#define WM_RBUTTONDBLCLK 0x206
#define WM_MBUTTONDBLCLK 0x209
#define WM_NCHITTEST 0x84
#define WM_NCMOUSEMOVE 0xa0
#define WM_NCLBUTTONDBLCLK 0xa3
#define WM_CTLCOLORMSGBOX 0x132
#define WM_CTLCOLORDLG 0x136
#define WM_CTLCOLORSCROLLBAR 0x137
#define WM_CHANGEUISTATE 0x127
#define WM_UPDATEUISTATE 0x128
#define WM_PRINTCLIENT 0x318
#define HTTRANSPARENT (-1)
#define SIZE_RESTORED 0
#define SIZE_MINIMIZED 1
#define SIZE_MAXIMIZED 2
#define WHEEL_DELTA 120
#define ANSI_FIXED_FONT 11
#define IDCLOSE 8
#define IDHELP 9
#define DM_GETDEFID 0x400
#define DM_SETDEFID 0x401
#define DC_HASDEFID 0x534b
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6a
#define VK_ADD 0x6b
#define VK_SUBTRACT 0x6d
#define VK_DECIMAL 0x6e
#define VK_DIVIDE 0x6f
#define VK_OEM_PLUS 0xbb
#define VK_OEM_COMMA 0xbc
#define VK_OEM_MINUS 0xbd
#define VK_OEM_PERIOD 0xbe
struct MINMAXINFO {
    POINT ptReserved, ptMaxSize, ptMaxPosition, ptMinTrackSize, ptMaxTrackSize;
};
#define HTNOWHERE 0
#define HTCAPTION 2
#define HTHSCROLL 6
#define HTVSCROLL 7
#define WM_NCMOUSELEAVE 0x2a2
#define WM_NCLBUTTONUP 0xa2
#define WM_STYLECHANGED 0x7d
#define TME_NONCLIENT 0x10
#define UISF_HIDEFOCUS 1
#define UISF_HIDEACCEL 2
#define OBJID_CLIENT LONG(0xfffffffc)
#define OBJID_HSCROLL LONG(0xfffffffa)
#define OBJID_VSCROLL LONG(0xfffffffb)
#define STATE_SYSTEM_UNAVAILABLE 1
#define STATE_SYSTEM_PRESSED 8
#define STATE_SYSTEM_INVISIBLE 0x8000
#define STATE_SYSTEM_OFFSCREEN 0x10000
#define CCHILDREN_SCROLLBAR 5
struct SCROLLBARINFO {
    DWORD cbSize;
    RECT rcScrollBar;
    int dxyLineButton, xyThumbTop, xyThumbBottom, reserved;
    DWORD rgstate[CCHILDREN_SCROLLBAR + 1];
};
struct STYLESTRUCT {
    DWORD styleOld, styleNew;
};
#define FILE_ATTRIBUTE_READONLY 1
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define INVALID_FILE_ATTRIBUTES 0xffffffffu
DWORD GetFileAttributesW(LPCWSTR);
DWORD GetModuleFileNameW(HMODULE, LPWSTR, DWORD);
BOOL GetScrollBarInfo(HWND, LONG, SCROLLBARINFO *);
BOOL EqualRect(LPCRECT, LPCRECT);
struct POINTFLOAT {
    float x, y;
};
#define GET_WHEEL_DELTA_WPARAM(w) (short(HIWORD(w)))
#define GET_KEYSTATE_WPARAM(w) (LOWORD(w))
#define COLOR_SCROLLBAR 0
#define COLOR_APPWORKSPACE 12
#define FW_SEMIBOLD 600
#define OUT_TT_PRECIS 4
#define ANTIALIASED_QUALITY 4
#define ANSI_CHARSET 0
#define SYMBOL_CHARSET 2
#define ERROR_CANCELLED 1223
#define HTCLIENT 1
#define BM_SETSTYLE 0xf4
#define BST_INDETERMINATE 2
#define BS_3STATE 5
#define BS_AUTO3STATE 6
// ---- menus drawn by the program
#define MFT_BITMAP 4
#define ODS_NOACCEL 0x100
#define ODS_DEFAULT 0x20
#define MIM_MAXHEIGHT 1
#define MIM_BACKGROUND 2
#define MIM_APPLYTOSUBMENUS 0x80000000u
struct MENUINFO {
    DWORD cbSize, fMask, dwStyle;
    UINT cyMax;
    HBRUSH hbrBack;
    DWORD dwContextHelpID;
    ULONG_PTR dwMenuData;
};
struct MENUBARINFO {
    DWORD cbSize;
    RECT rcBar;
    HMENU hMenu;
    HWND hwndMenu;
    BOOL fBarFocused : 1, fFocused : 1, fUnused : 30;
};
struct MEASUREITEMSTRUCT {
    UINT CtlType, CtlID, itemID, itemWidth, itemHeight;
    ULONG_PTR itemData;
};
using LPMEASUREITEMSTRUCT = MEASUREITEMSTRUCT *;
struct TPMPARAMS {
    UINT cbSize;
    RECT rcExclude;
};
BOOL SetMenuInfo(HMENU, const MENUINFO *);
BOOL GetMenuInfo(HMENU, MENUINFO *);
BOOL GetMenuBarInfo(HWND, LONG, LONG, MENUBARINFO *);
BOOL GetMenuItemRect(HWND, HMENU, UINT, LPRECT);
BOOL TrackPopupMenuEx(HMENU, UINT, int, int, HWND, TPMPARAMS *);
// ---- gdi32
#define ALTERNATE 1
#define WINDING 2
#define MM_TEXT 1
#define BLACKONWHITE 1
#define COLORONCOLOR 3
#define HALFTONE 4
#define PT_CLOSEFIGURE 1
struct LOGFONTA {
    LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
    BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet, lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily;
    char lfFaceName[32];
};
HFONT CreateFontIndirectA(const LOGFONTA *);
BOOL TextOutA(HDC, int, int, LPCSTR, int);
BOOL GetTextExtentPoint32A(HDC, LPCSTR, int, SIZE *);
int SetDIBitsToDevice(HDC, int, int, DWORD, DWORD, int, int, UINT, UINT, const void *, const BITMAPINFO *, UINT);
int StretchDIBits(HDC, int, int, int, int, int, int, int, int, const void *, const BITMAPINFO *, UINT, DWORD);
int SetStretchBltMode(HDC, int);
BOOL SetBrushOrgEx(HDC, int, int, POINT *);
int SetMapMode(HDC, int);
int SetPolyFillMode(HDC, int);
BOOL BeginPath(HDC);
BOOL EndPath(HDC);
BOOL CloseFigure(HDC);
BOOL AbortPath(HDC);
BOOL FillPath(HDC);
BOOL StrokePath(HDC);
BOOL PolyBezierTo(HDC, const POINT *, DWORD);
// ---- printing: NOT PORTED YET (it says so and fails)
struct DOCINFOW {
    int cbSize;
    LPCWSTR lpszDocName, lpszOutput, lpszDatatype;
    DWORD fwType;
};
#define PHYSICALWIDTH 110
#define PHYSICALHEIGHT 111
#define PHYSICALOFFSETX 112
#define PHYSICALOFFSETY 113
int StartDocW(HDC, const DOCINFOW *);
int EndDoc(HDC);
int AbortDoc(HDC);
int StartPage(HDC);
int EndPage(HDC);

// ---- the original Nestopia 1.40 (CowKit 0.38.09).  The numbers are in numbers.h
#include "numbers.h"
#define CONST const
#define VOID void
#define FAR
#define NEAR
#define PASCAL
#ifndef __declspec
#define __declspec(what)
#endif
#define WINAPIV
#define STDMETHODCALLTYPE
#define STDAPICALLTYPE
#define __stdcall
#define __cdecl
#define __fastcall
using CHAR = char;
using UCHAR = unsigned char;
using USHORT = unsigned short;
using FLOAT = float;
using DOUBLE = double;
using INT32 = int;
using UINT32 = unsigned;
using INT64 = int64_t;
using UINT64 = uint64_t;
using DWORDLONG = uint64_t;
using LONGLONG = int64_t;
using LANGID = WORD;
using LCID = DWORD;
using LCTYPE = DWORD;
using HWAVEOUT = struct HWAVEOUT__ *;
using LPBOOL = BOOL *;
using LPWORD = WORD *;
using LPLONG = LONG *;
using PUINT = UINT *;
using PDWORD = DWORD *;
using LPSECURITY_ATTRIBUTES = SECURITY_ATTRIBUTES *;
#define MAKELANGID(p, s) ((WORD)(((WORD)(s) << 10) | (WORD)(p)))
#define PRIMARYLANGID(l) ((WORD)(l) & 0x3ff)
#define SUBLANGID(l) ((WORD)(l) >> 10)
#define MAKELCID(l, s) ((DWORD)((((DWORD)(WORD)(s)) << 16) | ((DWORD)(WORD)(l))))
#define IS_INTRESOURCE(r) (((ULONG_PTR)(r) >> 16) == 0)
struct GUID {
    DWORD Data1;
    WORD Data2, Data3;
    BYTE Data4[8];
};
using IID = GUID;
using CLSID = GUID;
using REFGUID = const GUID &;
using REFIID = const IID &;
using REFCLSID = const CLSID &;
inline bool operator==(const GUID &a, const GUID &b) { return !__builtin_memcmp(&a, &b, sizeof a); }
inline bool operator!=(const GUID &a, const GUID &b) { return !(a == b); }
#define IsEqualGUID(a, b) ((a) == (b))
#define IsEqualIID(a, b) ((a) == (b))
// a constant may be in every file: no object needs to define it (INITGUID)
#define DEFINE_GUID(n, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
    static const GUID n __attribute__((unused)) = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}
// ---- modules and what is in them (kernel32/resources.cpp): .res files and Windows DLLs, one or the other
BOOL FreeLibrary(HMODULE);
HRSRC FindResourceW(HMODULE, LPCWSTR name, LPCWSTR type);
HGLOBAL LoadResource(HMODULE, HRSRC);
LPVOID LockResource(HGLOBAL);
DWORD SizeofResource(HMODULE, HRSRC);
int LoadStringW(HINSTANCE, UINT, LPWSTR, int);
HBITMAP LoadBitmapW(HINSTANCE, LPCWSTR);
HMENU LoadMenuW(HINSTANCE, LPCWSTR);
HACCEL LoadAcceleratorsW(HINSTANCE, LPCWSTR);
int CopyAcceleratorTableW(HACCEL, LPACCEL, int);
HANDLE LoadImageW(HINSTANCE, LPCWSTR, UINT, int, int, UINT);
BOOL DestroyIcon(HICON);
BOOL DrawIcon(HDC, int, int, HICON);
BOOL DrawIconEx(HDC, int, int, HICON, int, int, UINT, HBRUSH, UINT);
#define DI_NORMAL 3
struct VS_FIXEDFILEINFO {
    DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS, dwProductVersionMS, dwProductVersionLS, dwFileFlagsMask,
        dwFileFlags, dwFileOS, dwFileType, dwFileSubtype, dwFileDateMS, dwFileDateLS;
};
DWORD GetFileVersionInfoSizeW(LPCWSTR, LPDWORD);
BOOL GetFileVersionInfoW(LPCWSTR, DWORD, DWORD, LPVOID);
BOOL VerQueryValueW(LPCVOID, LPCWSTR, LPVOID *, PUINT);
// ---- dialogs from a template (user32/template.cpp)
using DLGPROC = INT_PTR(CALLBACK *)(HWND, UINT, WPARAM, LPARAM);
HWND CreateDialogParamW(HINSTANCE, LPCWSTR, HWND, DLGPROC, LPARAM);
INT_PTR DialogBoxParamW(HINSTANCE, LPCWSTR, HWND, DLGPROC, LPARAM);
HWND CreateDialogIndirectParamW(HINSTANCE, const void *, HWND, DLGPROC, LPARAM);
INT_PTR DialogBoxIndirectParamW(HINSTANCE, const void *, HWND, DLGPROC, LPARAM);
#define CreateDialogW(i, n, h, p) CreateDialogParamW(i, n, h, p, 0)
#define DialogBoxW(i, n, h, p) DialogBoxParamW(i, n, h, p, 0)
BOOL EndDialog(HWND, INT_PTR);
LRESULT DefDlgProcW(HWND, UINT, WPARAM, LPARAM);
BOOL MapDialogRect(HWND, LPRECT);
LRESULT SendDlgItemMessageW(HWND, int, UINT, WPARAM, LPARAM);
BOOL SetDlgItemTextW(HWND, int, LPCWSTR);
UINT GetDlgItemTextW(HWND, int, LPWSTR, int);
BOOL SetDlgItemInt(HWND, int, UINT, BOOL);
UINT GetDlgItemInt(HWND, int, BOOL *, BOOL);
BOOL CheckDlgButton(HWND, int, UINT);
UINT IsDlgButtonChecked(HWND, int);
BOOL CheckRadioButton(HWND, int, int, int);
// ---- windows
struct WINDOWPLACEMENT {
    UINT length, flags, showCmd;
    POINT ptMinPosition, ptMaxPosition;
    RECT rcNormalPosition;
};
BOOL GetWindowPlacement(HWND, WINDOWPLACEMENT *);
BOOL SetWindowPlacement(HWND, const WINDOWPLACEMENT *);
BOOL UnregisterClassW(LPCWSTR, HINSTANCE);
HWND FindWindowW(LPCWSTR, LPCWSTR);
HWND GetTopWindow(HWND);
#define GetNextWindow(h, c) GetWindow(h, c)
DWORD GetWindowThreadProcessId(HWND, LPDWORD);
BOOL LockWindowUpdate(HWND);
int GetWindowTextLengthA(HWND);
int GetWindowTextA(HWND, LPSTR, int);
BOOL SetWindowTextA(HWND, LPCSTR);
HWND SetActiveWindow(HWND);
BOOL BringWindowToTop(HWND);
int ShowCursor(BOOL);
BOOL ClipCursor(LPCRECT);
BOOL SetCursorPos(int, int);
BOOL WaitMessage();
int MessageBoxA(HWND, LPCSTR, LPCSTR, UINT);
LRESULT CallWindowProcW(WNDPROC, HWND, UINT, WPARAM, LPARAM);
BOOL PostThreadMessageW(DWORD, UINT, WPARAM, LPARAM);
struct COPYDATASTRUCT {
    ULONG_PTR dwData;
    DWORD cbData;
    LPVOID lpData;
};
struct CBT_CREATEWNDW {
    CREATESTRUCTW *lpcs;
    HWND hwndInsertAfter;
};
BOOL InsertMenuItemW(HMENU, UINT, BOOL, const MENUITEMINFOW *);
BOOL InsertMenuW(HMENU, UINT, UINT, UINT_PTR, LPCWSTR);
BOOL ModifyMenuW(HMENU, UINT, UINT, UINT_PTR, LPCWSTR);
int GetMenuStringW(HMENU, UINT, LPWSTR, int, UINT);
UINT GetMenuDefaultItem(HMENU, UINT, UINT);
BOOL SetMenuDefaultItem(HMENU, UINT, UINT);
// ---- keys
SHORT GetAsyncKeyState(int);
BOOL GetKeyboardState(LPBYTE);
int GetKeyNameTextW(LONG, LPWSTR, int);
UINT MapVirtualKeyW(UINT, UINT);
struct KEYBDINPUT {
    WORD wVk, wScan;
    DWORD dwFlags, time;
    ULONG_PTR dwExtraInfo;
};
struct MOUSEINPUT {
    LONG dx, dy;
    DWORD mouseData, dwFlags, time;
    ULONG_PTR dwExtraInfo;
};
struct INPUT {
    DWORD type;
    union {
        MOUSEINPUT mi;
        KEYBDINPUT ki;
    };
};
UINT SendInput(UINT, INPUT *, int);
// ---- the display's modes
struct DISPLAY_DEVICEW {
    DWORD cb;
    WCHAR DeviceName[32], DeviceString[128];
    DWORD StateFlags;
    WCHAR DeviceID[128], DeviceKey[128];
};
#define DM_POSITION 0x20
struct DEVMODEW { // the fields in use; Windows' has more
    WCHAR dmDeviceName[32];
    WORD dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    DWORD dmFields;
    short dmOrientation, dmPaperSize, dmPaperLength, dmPaperWidth, dmScale, dmCopies;
    POINT dmPosition;
    DWORD dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
};
BOOL EnumDisplayDevicesW(LPCWSTR, DWORD, DISPLAY_DEVICEW *, DWORD);
BOOL EnumDisplaySettingsW(LPCWSTR, DWORD, DEVMODEW *);
LONG ChangeDisplaySettingsExW(LPCWSTR, DEVMODEW *, HWND, DWORD, LPVOID);
// ---- files (kernel32/files.cpp)
struct FILETIME {
    DWORD dwLowDateTime, dwHighDateTime;
};
struct SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
struct WIN32_FIND_DATAW {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    WCHAR cFileName[260], cAlternateFileName[14];
};
struct WIN32_FILE_ATTRIBUTE_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow;
};
enum GET_FILEEX_INFO_LEVELS { GetFileExInfoStandard };
HANDLE FindFirstFileW(LPCWSTR, WIN32_FIND_DATAW *);
BOOL FindNextFileW(HANDLE, WIN32_FIND_DATAW *);
BOOL FindClose(HANDLE);
BOOL GetFileAttributesExW(LPCWSTR, GET_FILEEX_INFO_LEVELS, LPVOID);
DWORD GetFileAttributesA(LPCSTR);
DWORD GetFullPathNameA(LPCSTR, DWORD, LPSTR, LPSTR *);
DWORD GetLongPathNameW(LPCWSTR, LPWSTR, DWORD);
DWORD GetTempPathW(DWORD, LPWSTR);
DWORD GetCurrentDirectoryW(DWORD, LPWSTR);
BOOL SetCurrentDirectoryW(LPCWSTR);
BOOL DeleteFileW(LPCWSTR);
BOOL MoveFileW(LPCWSTR, LPCWSTR);
BOOL CopyFileW(LPCWSTR, LPCWSTR, BOOL);
DWORD GetFileSize(HANDLE, LPDWORD);
DWORD SetFilePointer(HANDLE, LONG, LONG *, DWORD);
BOOL SetEndOfFile(HANDLE);
BOOL FlushFileBuffers(HANDLE);
BOOL FileTimeToSystemTime(const FILETIME *, SYSTEMTIME *);
BOOL SystemTimeToFileTime(const SYSTEMTIME *, FILETIME *);
BOOL SystemTimeToTzSpecificLocalTime(const void *, const SYSTEMTIME *, SYSTEMTIME *);
void GetLocalTime(SYSTEMTIME *);
void GetSystemTime(SYSTEMTIME *);
// ---- the process, threads
struct SYSTEM_INFO {
    union {
        DWORD dwOemId;
        struct {
            WORD wProcessorArchitecture, wReserved;
        };
    };
    DWORD dwPageSize;
    LPVOID lpMinimumApplicationAddress, lpMaximumApplicationAddress;
    DWORD_PTR dwActiveProcessorMask;
    DWORD dwNumberOfProcessors, dwProcessorType, dwAllocationGranularity;
    WORD wProcessorLevel, wProcessorRevision;
};
void GetSystemInfo(SYSTEM_INFO *);
struct OSVERSIONINFOW {
    DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId;
    WCHAR szCSDVersion[128];
};
BOOL GetVersionExW(OSVERSIONINFOW *);
HANDLE GetCurrentThread();
HANDLE GetCurrentProcess();
DWORD GetCurrentProcessId();
BOOL SetThreadPriority(HANDLE, int);
HANDLE CreateMutexW(SECURITY_ATTRIBUTES *, BOOL, LPCWSTR);
BOOL ReleaseMutex(HANDLE);
LPWSTR GetCommandLineW();
LANGID GetUserDefaultLangID();
void OutputDebugStringW(LPCWSTR);
void OutputDebugStringA(LPCSTR);
[[noreturn]] void ExitProcess(UINT);
// ---- letters
int CompareStringW(LCID, DWORD, LPCWSTR, int, LPCWSTR, int);
int CompareStringA(LCID, DWORD, LPCSTR, int, LPCSTR, int);
DWORD CharUpperBuffW(LPWSTR, DWORD);
DWORD CharLowerBuffW(LPWSTR, DWORD);
int lstrcmpA(LPCSTR, LPCSTR);
int lstrcmpiA(LPCSTR, LPCSTR);
int wsprintfW(LPWSTR, LPCWSTR, ...);
// ---- gdi32
#pragma pack(push, 2)
struct BITMAPFILEHEADER {
    WORD bfType;
    DWORD bfSize;
    WORD bfReserved1, bfReserved2;
    DWORD bfOffBits;
};
#pragma pack(pop)
BOOL GetTextExtentExPointW(HDC, LPCWSTR, int, int, int *, int *, SIZE *);
#include "winreg.h"
#include "generic.h"
