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
#include "windows.h"
// W7 (CowKit 0.38.05): subclassing, the report list view with its header, tool tips, the progress bar
struct INITCOMMONCONTROLSEX {
    DWORD dwSize, dwICC;
};
BOOL InitCommonControlsEx(const INITCOMMONCONTROLSEX *);
using SUBCLASSPROC = LRESULT(CALLBACK *)(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
BOOL SetWindowSubclass(HWND, SUBCLASSPROC, UINT_PTR, DWORD_PTR);
BOOL GetWindowSubclass(HWND, SUBCLASSPROC, UINT_PTR, DWORD_PTR *);
BOOL RemoveWindowSubclass(HWND, SUBCLASSPROC, UINT_PTR);
LRESULT DefSubclassProc(HWND, UINT, WPARAM, LPARAM);
#define NM_CLICK 0xfffffffeu
#define NM_DBLCLK 0xfffffffdu
#define NM_RETURN 0xfffffffcu
#define NM_RCLICK 0xfffffffbu
#define NM_SETFOCUS 0xfffffff9u
#define NM_KILLFOCUS 0xfffffff8u
#define WC_LISTVIEWW L"SysListView32"
#define WC_HEADERW L"SysHeader32"
#define TOOLTIPS_CLASSW L"tooltips_class32"
// the status bar (CowKit 0.38.08)
#define STATUSCLASSNAMEW L"msctls_statusbar32"
#define WC_COMBOBOXW L"ComboBox"
#define WC_BUTTONW L"Button"
#define WC_EDITW L"Edit"
#define WC_LISTBOXW L"ListBox"
#define WC_STATICW L"Static"
#define WC_SCROLLBARW L"ScrollBar"
#define CCS_NORESIZE 4
#define SBT_OWNERDRAW 0x1000
#define SBT_NOBORDERS 0x100
#define SBT_POPOUT 0x200
#define SB_SETPARTS 0x404
#define SB_GETPARTS 0x406
#define SB_GETBORDERS 0x407
#define SB_SETMINHEIGHT 0x408
#define SB_SIMPLE 0x409
#define SB_GETRECT 0x40a
#define SB_SETTEXTW 0x40b
#define SB_ISSIMPLE 0x40e
#define SB_SETBKCOLOR 0x2001
#define LVM_SCROLL 0x1014
#define PROGRESS_CLASSW L"msctls_progress32"
// ---- list view
#define LVS_REPORT 1
#define LVS_TYPEMASK 3
#define LVS_SINGLESEL 4
#define LVS_SHOWSELALWAYS 8
#define LVS_OWNERDATA 0x1000
#define LVS_NOCOLUMNHEADER 0x4000
#define LVS_NOSORTHEADER 0x8000
#define LVS_EX_GRIDLINES 1
#define LVS_EX_CHECKBOXES 4
#define LVS_EX_FULLROWSELECT 0x20
#define LVS_EX_INFOTIP 0x400
#define LVS_EX_DOUBLEBUFFER 0x10000
#define LVIF_TEXT 1
#define LVIF_IMAGE 2
#define LVIF_PARAM 4
#define LVIF_STATE 8
#define LVIS_FOCUSED 1
#define LVIS_SELECTED 2
#define LVIS_STATEIMAGEMASK 0xf000
#define INDEXTOSTATEIMAGEMASK(i) ((i) << 12)
#define LVCF_FMT 1
#define LVCF_WIDTH 2
#define LVCF_TEXT 4
#define LVCF_SUBITEM 8
#define LVCFMT_LEFT 0
#define LVCFMT_RIGHT 1
#define LVCFMT_CENTER 2
#define LVCFMT_JUSTIFYMASK 3
#define LVSCW_AUTOSIZE (-1)
#define LVSCW_AUTOSIZE_USEHEADER (-2)
#define LVIR_BOUNDS 0
#define LVIR_ICON 1
#define LVIR_LABEL 2
#define LVIR_SELECTBOUNDS 3
#define LVNI_ALL 0
#define LVNI_FOCUSED 1
#define LVNI_SELECTED 2
#define LVHT_NOWHERE 1
#define LVHT_ONITEMICON 2
#define LVHT_ONITEMLABEL 4
#define LVHT_ONITEMSTATEICON 8
#define LPSTR_TEXTCALLBACKW ((LPWSTR)(intptr_t)-1)
#define LVM_FIRST 0x1000
#define LVM_GETITEMCOUNT 0x1004
#define LVM_DELETEITEM 0x1008
#define LVM_DELETEALLITEMS 0x1009
#define LVM_GETNEXTITEM 0x100c
#define LVM_GETITEMRECT 0x100e
#define LVM_HITTEST 0x1012
#define LVM_ENSUREVISIBLE 0x1013
#define LVM_REDRAWITEMS 0x1015
#define LVM_DELETECOLUMN 0x101c
#define LVM_GETCOLUMNWIDTH 0x101d
#define LVM_SETCOLUMNWIDTH 0x101e
#define LVM_GETHEADER 0x101f
#define LVM_GETTOPINDEX 0x1027
#define LVM_GETCOUNTPERPAGE 0x1028
#define LVM_SETITEMSTATE 0x102b
#define LVM_GETITEMSTATE 0x102c
#define LVM_SETITEMCOUNT 0x102f
#define LVM_GETSELECTEDCOUNT 0x1032
#define LVM_SETEXTENDEDLISTVIEWSTYLE 0x1036
#define LVM_GETEXTENDEDLISTVIEWSTYLE 0x1037
#define LVM_SUBITEMHITTEST 0x1039
#define LVM_SETCOLUMNORDERARRAY 0x103a
#define LVM_GETCOLUMNORDERARRAY 0x103b
#define LVM_GETITEMW 0x104b
#define LVM_SETITEMW 0x104c
#define LVM_INSERTITEMW 0x104d
#define LVM_SETCOLUMNW 0x1060
#define LVM_INSERTCOLUMNW 0x1061
#define LVM_GETITEMTEXTW 0x1073
#define LVM_SETITEMTEXTW 0x1074
#define LVN_ITEMCHANGING 0xffffff9cu
#define LVN_ITEMCHANGED 0xffffff9bu
#define LVN_INSERTITEM 0xffffff9au
#define LVN_DELETEITEM 0xffffff99u
#define LVN_DELETEALLITEMS 0xffffff98u
#define LVN_COLUMNCLICK 0xffffff94u
#define LVN_GETDISPINFOW 0xffffff4fu
struct LVITEMW {
    UINT mask;
    int iItem, iSubItem;
    UINT state, stateMask;
    LPWSTR pszText;
    int cchTextMax, iImage;
    LPARAM lParam;
    int iIndent, iGroupId;
    UINT cColumns, *puColumns;
    int *piColFmt, iGroup;
};
struct LVCOLUMNW {
    UINT mask;
    int fmt, cx;
    LPWSTR pszText;
    int cchTextMax, iSubItem, iImage, iOrder, cxMin, cxDefault, cxIdeal;
};
struct LVHITTESTINFO {
    POINT pt;
    UINT flags;
    int iItem, iSubItem, iGroup;
};
struct NMLISTVIEW {
    NMHDR hdr;
    int iItem, iSubItem;
    UINT uNewState, uOldState, uChanged;
    POINT ptAction;
    LPARAM lParam;
};
struct NMITEMACTIVATE {
    NMHDR hdr;
    int iItem, iSubItem;
    UINT uNewState, uOldState, uChanged;
    POINT ptAction;
    LPARAM lParam;
    UINT uKeyFlags;
};
struct NMLVDISPINFOW {
    NMHDR hdr;
    LVITEMW item;
};
// ---- tool tips
#define TTS_ALWAYSTIP 1
#define TTS_NOPREFIX 2
#define TTF_IDISHWND 1
#define TTF_SUBCLASS 0x10
#define TTM_ACTIVATE 0x401
#define TTM_ADDTOOLW 0x432
#define TTM_DELTOOLW 0x433
#define TTM_GETTEXTW 0x438
#define TTM_UPDATETIPTEXTW 0x439
#define TTM_GETTOOLCOUNT 0x40d
#define TTM_SETMAXTIPWIDTH 0x418
#define TTM_GETMAXTIPWIDTH 0x419
#define TTM_POP 0x41c
struct TOOLINFOW {
    UINT cbSize, uFlags;
    HWND hwnd;
    UINT_PTR uId;
    RECT rect;
    HINSTANCE hinst;
    LPWSTR lpszText;
    LPARAM lParam;
    void *lpReserved;
};
using TTTOOLINFOW = TOOLINFOW;
#define TTTOOLINFOW_V1_SIZE ((UINT)offsetof(TOOLINFOW, lParam))
#define TTTOOLINFOW_V2_SIZE ((UINT)offsetof(TOOLINFOW, lpReserved))
#define TTTOOLINFOW_V3_SIZE ((UINT)sizeof(TOOLINFOW))
// ---- progress bar
#define PBM_SETRANGE 0x401
#define PBM_SETPOS 0x402
#define PBM_DELTAPOS 0x403
#define PBM_SETSTEP 0x404
#define PBM_STEPIT 0x405
#define PBM_SETRANGE32 0x406
#define PBM_GETPOS 0x408
// ---- colours, the header's questions (CowKit 0.38.08)
#define CLR_NONE 0xffffffffu
#define CLR_DEFAULT 0xff000000u
#define LVM_SETBKCOLOR 0x1001
#define LVM_SETTEXTCOLOR 0x1024
#define LVM_SETTEXTBKCOLOR 0x1026
#define PBM_SETBARCOLOR 0x409
#define PBM_SETBKCOLOR 0x2001
#define TTM_SETTIPBKCOLOR 0x413
#define TTM_SETTIPTEXTCOLOR 0x414
#define HDM_GETITEMCOUNT 0x1200
#define HDM_GETITEMRECT 0x1207
#define HDM_GETITEMW 0x120b
#define HDI_WIDTH 1
#define HDI_TEXT 2
#define HDI_FORMAT 4
#define HDF_LEFT 0
#define HDF_RIGHT 1
#define HDF_CENTER 2
#define HDF_JUSTIFYMASK 3
struct HDITEMW {
    UINT mask;
    int cxy;
    LPWSTR pszText;
    HBITMAP hbm;
    int cchTextMax, fmt;
    LPARAM lParam;
    int iImage, iOrder;
    UINT type;
    void *pvFilter;
    UINT state;
};
// ---- CowKit 0.38.09: the slider, the tree, image lists, and the macros
#define TRACKBAR_CLASSW L"msctls_trackbar32"
#define WC_TREEVIEWW L"SysTreeView32"
#define LVM_SORTITEMS 0x1030
#define LVM_GETCOLUMNW 0x105f
#define LVM_FINDITEMW 0x1053
#define LVM_SETIMAGELIST 0x1003
#define LVM_GETIMAGELIST 0x1002
#define LVIF_INDENT 16
#ifndef LVN_ITEMACTIVATE
#define LVN_ITEMACTIVATE 0xffffff8eu
#endif
struct TVITEMW {
    UINT mask;
    HTREEITEM hItem;
    UINT state, stateMask;
    LPWSTR pszText;
    int cchTextMax, iImage, iSelectedImage, cChildren;
    LPARAM lParam;
};
struct TVINSERTSTRUCTW {
    HTREEITEM hParent, hInsertAfter;
    TVITEMW item;
};
struct NMTREEVIEWW {
    NMHDR hdr;
    UINT action;
    TVITEMW itemOld, itemNew;
    POINT ptDrag;
};
struct NMTVKEYDOWN {
    NMHDR hdr;
    WORD wVKey;
    UINT flags;
};
struct TVHITTESTINFO {
    POINT pt;
    UINT flags;
    HTREEITEM hItem;
};
struct NMLVKEYDOWN {
    NMHDR hdr;
    WORD wVKey;
    UINT flags;
};
using PFNLVCOMPARE = int(CALLBACK *)(LPARAM, LPARAM, LPARAM);
HIMAGELIST ImageList_Create(int, int, UINT, int, int);
BOOL ImageList_Destroy(HIMAGELIST);
int ImageList_Add(HIMAGELIST, HBITMAP, HBITMAP);
int ImageList_AddMasked(HIMAGELIST, HBITMAP, COLORREF);
int ImageList_ReplaceIcon(HIMAGELIST, int, HICON);
int ImageList_GetImageCount(HIMAGELIST);
BOOL ImageList_GetIconSize(HIMAGELIST, int *, int *);
BOOL ImageList_Draw(HIMAGELIST, int, HDC, int, int, UINT);
inline LRESULT y_send(HWND h, UINT m, WPARAM a, LPARAM b) { return SendMessageW(h, m, a, b); }
template <class T> T y_as(HWND h, UINT m, WPARAM a, LPARAM b) { return (T)SendMessageW(h, m, a, b); } // the macros' own
#define ListView_GetItemCount(h) (y_as<int>(h, LVM_GETITEMCOUNT, 0, 0))
#define ListView_GetItem(h, p) (y_as<BOOL>(h, LVM_GETITEMW, 0, (LPARAM)(p)))
#define ListView_SetItem(h, p) (y_as<BOOL>(h, LVM_SETITEMW, 0, (LPARAM)(p)))
#define ListView_InsertItem(h, p) (y_as<int>(h, LVM_INSERTITEMW, 0, (LPARAM)(p)))
#define ListView_DeleteItem(h, i) (y_as<BOOL>(h, LVM_DELETEITEM, (WPARAM)(int)(i), 0))
#define ListView_DeleteAllItems(h) (y_as<BOOL>(h, LVM_DELETEALLITEMS, 0, 0))
#define ListView_GetNextItem(h, i, f) (y_as<int>(h, LVM_GETNEXTITEM, (WPARAM)(int)(i), MAKELPARAM(f, 0)))
#define ListView_HitTest(h, p) (y_as<int>(h, LVM_HITTEST, 0, (LPARAM)(p)))
#define ListView_EnsureVisible(h, i, p) (y_as<BOOL>(h, LVM_ENSUREVISIBLE, (WPARAM)(int)(i), MAKELPARAM(p, 0)))
#define ListView_GetColumn(h, i, p) (y_as<BOOL>(h, LVM_GETCOLUMNW, (WPARAM)(int)(i), (LPARAM)(p)))
#define ListView_SetColumn(h, i, p) (y_as<BOOL>(h, LVM_SETCOLUMNW, (WPARAM)(int)(i), (LPARAM)(p)))
#define ListView_InsertColumn(h, i, p) (y_as<int>(h, LVM_INSERTCOLUMNW, (WPARAM)(int)(i), (LPARAM)(p)))
#define ListView_DeleteColumn(h, i) (y_as<BOOL>(h, LVM_DELETECOLUMN, (WPARAM)(int)(i), 0))
#define ListView_GetColumnWidth(h, i) (y_as<int>(h, LVM_GETCOLUMNWIDTH, (WPARAM)(int)(i), 0))
#define ListView_SetColumnWidth(h, i, w) (y_as<BOOL>(h, LVM_SETCOLUMNWIDTH, (WPARAM)(int)(i), MAKELPARAM((w), 0)))
#define ListView_GetColumnOrderArray(h, n, p) (y_as<BOOL>(h, LVM_GETCOLUMNORDERARRAY, (WPARAM)(n), (LPARAM)(p)))
#define ListView_SetColumnOrderArray(h, n, p) (y_as<BOOL>(h, LVM_SETCOLUMNORDERARRAY, (WPARAM)(n), (LPARAM)(p)))
#define ListView_SetItemCount(h, n) (y_as<void>(h, LVM_SETITEMCOUNT, (WPARAM)(n), 0))
#define ListView_SetItemState(h, i, d, m) \
    do { \
        LVITEMW y_i{}; \
        y_i.stateMask = (m); \
        y_i.state = (d); \
        y_send(h, LVM_SETITEMSTATE, (WPARAM)(i), (LPARAM)&y_i); \
    } while (0)
#define ListView_GetItemState(h, i, m) (y_as<UINT>(h, LVM_GETITEMSTATE, (WPARAM)(i), (LPARAM)(m)))
#define ListView_GetCheckState(h, i) (((y_as<UINT>(h, LVM_GETITEMSTATE, (WPARAM)(i), LVIS_STATEIMAGEMASK)) >> 12) - 1)
#define ListView_SetCheckState(h, i, c) ListView_SetItemState(h, i, INDEXTOSTATEIMAGEMASK((c) ? 2 : 1), LVIS_STATEIMAGEMASK)
#define ListView_SetItemText(h, i, s, t) \
    do { \
        LVITEMW y_i{}; \
        y_i.iSubItem = (s); \
        y_i.pszText = (t); \
        y_send(h, LVM_SETITEMTEXTW, (WPARAM)(i), (LPARAM)&y_i); \
    } while (0)
#define ListView_SortItems(h, f, p) (y_as<BOOL>(h, LVM_SORTITEMS, (WPARAM)(LPARAM)(p), (LPARAM)(PFNLVCOMPARE)(f)))
#define ListView_SetExtendedListViewStyle(h, x) (y_as<DWORD>(h, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, x))
#define ListView_GetExtendedListViewStyle(h) (y_as<DWORD>(h, LVM_GETEXTENDEDLISTVIEWSTYLE, 0, 0))
#define ListView_SetBkColor(h, c) (y_as<BOOL>(h, LVM_SETBKCOLOR, 0, (LPARAM)(COLORREF)(c)))
#define ListView_SetTextColor(h, c) (y_as<BOOL>(h, LVM_SETTEXTCOLOR, 0, (LPARAM)(COLORREF)(c)))
#define ListView_SetTextBkColor(h, c) (y_as<BOOL>(h, LVM_SETTEXTBKCOLOR, 0, (LPARAM)(COLORREF)(c)))
#define TreeView_InsertItem(h, p) (y_as<HTREEITEM>(h, TVM_INSERTITEMW, 0, (LPARAM)(p)))
#define TreeView_DeleteItem(h, i) (y_as<BOOL>(h, TVM_DELETEITEM, 0, (LPARAM)(HTREEITEM)(i)))
#define TreeView_DeleteAllItems(h) TreeView_DeleteItem(h, TVI_ROOT)
#define TreeView_GetNextItem(h, i, c) (y_as<HTREEITEM>(h, TVM_GETNEXTITEM, (WPARAM)(c), (LPARAM)(HTREEITEM)(i)))
#define TreeView_GetRoot(h) TreeView_GetNextItem(h, NULL, TVGN_ROOT)
#define TreeView_GetSelection(h) TreeView_GetNextItem(h, NULL, TVGN_CARET)
#define TreeView_GetNextSibling(h, i) TreeView_GetNextItem(h, i, TVGN_NEXT)
#define TreeView_GetPrevSibling(h, i) TreeView_GetNextItem(h, i, TVGN_PREVIOUS)
#define TreeView_GetChild(h, i) TreeView_GetNextItem(h, i, TVGN_CHILD)
#define TreeView_GetParent(h, i) TreeView_GetNextItem(h, i, TVGN_PARENT)
#define TreeView_Select(h, i, c) (y_as<BOOL>(h, TVM_SELECTITEM, (WPARAM)(c), (LPARAM)(HTREEITEM)(i)))
#define TreeView_SelectItem(h, i) TreeView_Select(h, i, TVGN_CARET)
#define TreeView_Expand(h, i, c) (y_as<BOOL>(h, TVM_EXPAND, (WPARAM)(c), (LPARAM)(HTREEITEM)(i)))
#define TreeView_GetItem(h, p) (y_as<BOOL>(h, TVM_GETITEMW, 0, (LPARAM)(p)))
#define TreeView_SetItem(h, p) (y_as<BOOL>(h, TVM_SETITEMW, 0, (LPARAM)(p)))
#define TreeView_GetCount(h) (y_as<UINT>(h, TVM_GETCOUNT, 0, 0))
#define TreeView_HitTest(h, p) (y_as<HTREEITEM>(h, TVM_HITTEST, 0, (LPARAM)(p)))
#define TreeView_SetImageList(h, l, w) (y_as<HIMAGELIST>(h, TVM_SETIMAGELIST, (WPARAM)(w), (LPARAM)(HIMAGELIST)(l)))
#define TreeView_GetImageList(h, w) (y_as<HIMAGELIST>(h, TVM_GETIMAGELIST, (WPARAM)(w), 0))
#define TreeView_SetBkColor(h, c) (y_as<COLORREF>(h, TVM_SETBKCOLOR, 0, (LPARAM)(c)))
#define TreeView_SetTextColor(h, c) (y_as<COLORREF>(h, TVM_SETTEXTCOLOR, 0, (LPARAM)(c)))
#ifdef UNICODE
#define TRACKBAR_CLASS TRACKBAR_CLASSW
#define WC_TREEVIEW WC_TREEVIEWW
#define WC_LISTVIEW WC_LISTVIEWW
#define STATUSCLASSNAME STATUSCLASSNAMEW
#define TOOLTIPS_CLASS TOOLTIPS_CLASSW
#define PROGRESS_CLASS PROGRESS_CLASSW
#define SB_SETTEXT SB_SETTEXTW
#define LVITEM LVITEMW
#define LVCOLUMN LVCOLUMNW
#define NMLVDISPINFO NMLVDISPINFOW
#define LVM_GETITEMTEXT LVM_GETITEMTEXTW
#define LVN_GETDISPINFO LVN_GETDISPINFOW
#define LPSTR_TEXTCALLBACK LPSTR_TEXTCALLBACKW
#define TVITEM TVITEMW
#define TVINSERTSTRUCT TVINSERTSTRUCTW
#define NMTREEVIEW NMTREEVIEWW
#undef TVN_SELCHANGING
#undef TVN_SELCHANGED
#define TVN_SELCHANGING TVN_SELCHANGINGW
#define TVN_SELCHANGED TVN_SELCHANGEDW
#endif
#define ListView_GetItemText(h, i, k, s, n) \
    do { \
        LVITEMW y_item{}; \
        y_item.iSubItem = (k); \
        y_item.pszText = (s); \
        y_item.cchTextMax = (n); \
        y_send(h, LVM_GETITEMTEXTW, (WPARAM)(int)(i), (LPARAM)&y_item); \
    } while (0)
