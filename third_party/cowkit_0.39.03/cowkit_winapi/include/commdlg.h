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
// CowKit 0.38.08
struct OPENFILENAMEW {
    DWORD lStructSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    LPCWSTR lpstrFilter;
    LPWSTR lpstrCustomFilter;
    DWORD nMaxCustFilter, nFilterIndex;
    LPWSTR lpstrFile;
    DWORD nMaxFile;
    LPWSTR lpstrFileTitle;
    DWORD nMaxFileTitle;
    LPCWSTR lpstrInitialDir, lpstrTitle;
    DWORD Flags;
    WORD nFileOffset, nFileExtension;
    LPCWSTR lpstrDefExt;
    LPARAM lCustData;
    void *lpfnHook;
    LPCWSTR lpTemplateName;
    void *pvReserved;
    DWORD dwReserved, FlagsEx;
};
BOOL GetOpenFileNameW(OPENFILENAMEW *);
BOOL GetSaveFileNameW(OPENFILENAMEW *);
#define CDERR_INITIALIZATION 2
#define CDERR_STRUCTSIZE 1
#define FNERR_BUFFERTOOSMALL 0x3003
DWORD CommDlgExtendedError();
// printing: NOT PORTED YET
#define PDERR_NODEVICES 0x1007
#define PDERR_NODEFAULTPRN 0x1008
#define DM_ORIENTATION 1
#define DM_PAPERSIZE 2
#define DMPAPER_LETTER 1
#define DMPAPER_A4 9
#define DMORIENT_PORTRAIT 1
#define DMORIENT_LANDSCAPE 2
struct PRINTDLGW {
    DWORD lStructSize;
    HWND hwndOwner;
    HGLOBAL hDevMode, hDevNames;
    HDC hDC;
    DWORD Flags;
    WORD nFromPage, nToPage, nMinPage, nMaxPage, nCopies;
    HINSTANCE hInstance;
    LPARAM lCustData;
    void *lpfnPrintHook, *lpfnSetupHook;
    LPCWSTR lpPrintTemplateName, lpSetupTemplateName;
    HGLOBAL hPrintTemplate, hSetupTemplate;
};
#define PD_ALLPAGES 0
#define PD_NOSELECTION 4
#define PD_NOPAGENUMS 8
#define PD_RETURNDC 0x100
#define PD_RETURNDEFAULT 0x400
#define PD_USEDEVMODECOPIESANDCOLLATE 0x40000
#define PD_HIDEPRINTTOFILE 0x100000
BOOL PrintDlgW(PRINTDLGW *);
// ---- CowKit 0.38.09
struct CHOOSECOLORW {
    DWORD lStructSize;
    HWND hwndOwner, hInstance;
    COLORREF rgbResult;
    COLORREF *lpCustColors;
    DWORD Flags;
    LPARAM lCustData;
    void *lpfnHook;
    LPCWSTR lpTemplateName;
};
BOOL ChooseColorW(CHOOSECOLORW *);
struct FINDREPLACEW {
    DWORD lStructSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    DWORD Flags;
    LPWSTR lpstrFindWhat, lpstrReplaceWith;
    WORD wFindWhatLen, wReplaceWithLen;
    LPARAM lCustData;
    UINT_PTR(CALLBACK *lpfnHook)(HWND, UINT, WPARAM, LPARAM);
    LPCWSTR lpTemplateName;
};
using LPFINDREPLACEW = FINDREPLACEW *;
#define FINDMSGSTRINGW L"commdlg_FindReplace"
HWND FindTextW(FINDREPLACEW *);
#ifdef UNICODE
#define CHOOSECOLOR CHOOSECOLORW
#define ChooseColor ChooseColorW
#define FINDREPLACE FINDREPLACEW
#define LPFINDREPLACE LPFINDREPLACEW
#define FINDMSGSTRING FINDMSGSTRINGW
#define FindText FindTextW
#define OPENFILENAME OPENFILENAMEW
#define GetOpenFileName GetOpenFileNameW
#define GetSaveFileName GetSaveFileNameW
#endif
