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
#define GET_X_LPARAM(l) ((int)(short)LOWORD(l))
#define GET_Y_LPARAM(l) ((int)(short)HIWORD(l))
// functions here, macros there: no warning where the answer is not wanted
inline int ListBox_AddString(HWND h, LPCWSTR s) { return int(SendMessageW(h, LB_ADDSTRING, 0, LPARAM(s))); }
inline int ListBox_GetCount(HWND h) { return int(SendMessageW(h, LB_GETCOUNT, 0, 0)); }
inline int ListBox_GetCurSel(HWND h) { return int(SendMessageW(h, LB_GETCURSEL, 0, 0)); }
inline int ListBox_SetCurSel(HWND h, int i) { return int(SendMessageW(h, LB_SETCURSEL, WPARAM(i), 0)); }
inline int ListBox_GetTopIndex(HWND h) { return int(SendMessageW(h, LB_GETTOPINDEX, 0, 0)); }
inline int ListBox_SetTopIndex(HWND h, int i) { return int(SendMessageW(h, LB_SETTOPINDEX, WPARAM(i), 0)); }
inline BOOL ListBox_ResetContent(HWND h) { return BOOL(SendMessageW(h, LB_RESETCONTENT, 0, 0)); }
// ---- CowKit 0.38.09
#define GetWindowStyle(h) ((DWORD)GetWindowLongW(h, GWL_STYLE))
inline void SetWindowRedraw(HWND h, BOOL on) { SendMessageW(h, WM_SETREDRAW, WPARAM(on), 0); }
inline int ListBox_InsertString(HWND h, int i, LPCWSTR s) { return int(SendMessageW(h, LB_INSERTSTRING, WPARAM(i), LPARAM(s))); }
inline int ListBox_DeleteString(HWND h, int i) { return int(SendMessageW(h, LB_DELETESTRING, WPARAM(i), 0)); }
inline LRESULT ListBox_GetItemData(HWND h, int i) { return SendMessageW(h, LB_GETITEMDATA, WPARAM(i), 0); }
template <class T> inline int ListBox_SetItemData(HWND h, int i, T v) { return int(SendMessageW(h, LB_SETITEMDATA, WPARAM(i), LPARAM(v))); }
inline void ListBox_SetHorizontalExtent(HWND h, int n) { SendMessageW(h, LB_SETHORIZONTALEXTENT, WPARAM(n), 0); }
inline int ComboBox_AddString(HWND h, LPCWSTR s) { return int(SendMessageW(h, CB_ADDSTRING, 0, LPARAM(s))); }
inline int ComboBox_DeleteString(HWND h, int i) { return int(SendMessageW(h, CB_DELETESTRING, WPARAM(i), 0)); }
inline int ComboBox_GetCount(HWND h) { return int(SendMessageW(h, CB_GETCOUNT, 0, 0)); }
inline int ComboBox_GetCurSel(HWND h) { return int(SendMessageW(h, CB_GETCURSEL, 0, 0)); }
inline int ComboBox_SetCurSel(HWND h, int i) { return int(SendMessageW(h, CB_SETCURSEL, WPARAM(i), 0)); }
inline LRESULT ComboBox_GetItemData(HWND h, int i) { return SendMessageW(h, CB_GETITEMDATA, WPARAM(i), 0); }
template <class T> inline int ComboBox_SetItemData(HWND h, int i, T v) { return int(SendMessageW(h, CB_SETITEMDATA, WPARAM(i), LPARAM(v))); }
inline int ComboBox_ResetContent(HWND h) { return int(SendMessageW(h, CB_RESETCONTENT, 0, 0)); }
