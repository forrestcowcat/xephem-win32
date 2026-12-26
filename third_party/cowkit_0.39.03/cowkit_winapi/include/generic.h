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
// The names without A or W, for programs compiled with UNICODE (CowKit 0.38.09).  Made from the other headers by a script:
// a W function without its line here is a mistake.
#pragma once
#ifdef UNICODE
#define TEXT(s) L##s
#define _T(s) L##s
#define _TEXT(s) L##s
#define TCHAR WCHAR
#define LPTSTR LPWSTR
#define LPCTSTR LPCWSTR
#define AppendMenu AppendMenuW
#define CallWindowProc CallWindowProcW
#define ChangeDisplaySettingsEx ChangeDisplaySettingsExW
#define CharLowerBuff CharLowerBuffW
#define CharUpperBuff CharUpperBuffW
#define CompareString CompareStringW
#define CopyAcceleratorTable CopyAcceleratorTableW
#define CopyFile CopyFileW
#define CreateAcceleratorTable CreateAcceleratorTableW
#define CreateDialog CreateDialogW
#define CreateDialogIndirectParam CreateDialogIndirectParamW
#define CreateDialogParam CreateDialogParamW
#define CreateDirectory CreateDirectoryW
#define CreateEvent CreateEventW
#define CreateFile CreateFileW
#define CreateFont CreateFontW
#define CreateFontIndirect CreateFontIndirectW
#define CreateMutex CreateMutexW
#define CreateNamedPipe CreateNamedPipeW
#define CreateWindow CreateWindowW
#define CreateWindowEx CreateWindowExW
#define DefDlgProc DefDlgProcW
#define DefWindowProc DefWindowProcW
#define DeleteFile DeleteFileW
#define DialogBox DialogBoxW
#define DialogBoxIndirectParam DialogBoxIndirectParamW
#define DialogBoxParam DialogBoxParamW
#define DispatchMessage DispatchMessageW
#define DrawText DrawTextW
#define EnumDisplayDevices EnumDisplayDevicesW
#define EnumDisplaySettings EnumDisplaySettingsW
#define ExtTextOut ExtTextOutW
#define FindFirstFile FindFirstFileW
#define FindNextFile FindNextFileW
#define FindResource FindResourceW
#define FindWindow FindWindowW
#define GetClassInfo GetClassInfoW
#define GetClassInfoEx GetClassInfoExW
#define GetClassName GetClassNameW
#define GetCommandLine GetCommandLineW
#define GetCurrentDirectory GetCurrentDirectoryW
#define GetDlgItemText GetDlgItemTextW
#define GetEnvironmentVariable GetEnvironmentVariableW
#define GetFileAttributes GetFileAttributesW
#define GetFileAttributesEx GetFileAttributesExW
#define GetFileVersionInfo GetFileVersionInfoW
#define GetFileVersionInfoSize GetFileVersionInfoSizeW
#define GetFullPathName GetFullPathNameW
#define GetKeyNameText GetKeyNameTextW
#define GetLongPathName GetLongPathNameW
#define GetMenuItemInfo GetMenuItemInfoW
#define GetMenuString GetMenuStringW
#define GetMessage GetMessageW
#define GetModuleFileName GetModuleFileNameW
#define GetModuleHandle GetModuleHandleW
#define GetMonitorInfo GetMonitorInfoW
#define GetObject GetObjectW
#define GetProp GetPropW
#define GetTempPath GetTempPathW
#define GetTextExtentExPoint GetTextExtentExPointW
#define GetTextExtentPoint32 GetTextExtentPoint32W
#define GetTextMetrics GetTextMetricsW
#define GetVersionEx GetVersionExW
#define GetWindowLong GetWindowLongW
#define GetWindowLongPtr GetWindowLongPtrW
#define GetWindowText GetWindowTextW
#define GetWindowTextLength GetWindowTextLengthW
#define InsertMenu InsertMenuW
#define InsertMenuItem InsertMenuItemW
#define IsDialogMessage IsDialogMessageW
#define LoadAccelerators LoadAcceleratorsW
#define LoadBitmap LoadBitmapW
#define LoadCursor LoadCursorW
#define LoadIcon LoadIconW
#define LoadImage LoadImageW
#define LoadLibrary LoadLibraryW
#define LoadMenu LoadMenuW
#define LoadString LoadStringW
#define MapVirtualKey MapVirtualKeyW
#define MessageBox MessageBoxW
#define ModifyMenu ModifyMenuW
#define MoveFile MoveFileW
#define OutputDebugString OutputDebugStringW
#define PeekMessage PeekMessageW
#define PostMessage PostMessageW
#define PostThreadMessage PostThreadMessageW
#define RegCreateKeyEx RegCreateKeyExW
#define RegDeleteKey RegDeleteKeyW
#define RegDeleteValue RegDeleteValueW
#define RegEnumKeyEx RegEnumKeyExW
#define RegEnumValue RegEnumValueW
#define RegOpenKeyEx RegOpenKeyExW
#define RegQueryValueEx RegQueryValueExW
#define RegSetValueEx RegSetValueExW
#define RegisterClass RegisterClassW
#define RegisterClassEx RegisterClassExW
#define RegisterWindowMessage RegisterWindowMessageW
#define RemoveProp RemovePropW
#define SendDlgItemMessage SendDlgItemMessageW
#define SendMessage SendMessageW
#define SetCurrentDirectory SetCurrentDirectoryW
#define SetDlgItemText SetDlgItemTextW
#define SetMenuItemInfo SetMenuItemInfoW
#define SetProp SetPropW
#define SetWindowLong SetWindowLongW
#define SetWindowLongPtr SetWindowLongPtrW
#define SetWindowText SetWindowTextW
#define SetWindowsHookEx SetWindowsHookExW
#define StartDoc StartDocW
#define SystemParametersInfo SystemParametersInfoW
#define TextOut TextOutW
#define TranslateAccelerator TranslateAcceleratorW
#define UnregisterClass UnregisterClassW
#define VerQueryValue VerQueryValueW
#define lstrcmp lstrcmpW
#define lstrcmpi lstrcmpiW
#define lstrcpyn lstrcpynW
#define lstrlen lstrlenW
#define wsprintf wsprintfW
#define CBT_CREATEWND CBT_CREATEWNDW
#define CREATESTRUCT CREATESTRUCTW
#define DEVMODE DEVMODEW
#define DISPLAY_DEVICE DISPLAY_DEVICEW
#define DOCINFO DOCINFOW
#define HIGHCONTRAST HIGHCONTRASTW
#define LOGFONT LOGFONTW
#define LPCMENUITEMINFO LPCMENUITEMINFOW
#define LPMENUITEMINFO LPMENUITEMINFOW
#define MENUITEMINFO MENUITEMINFOW
#define NONCLIENTMETRICS NONCLIENTMETRICSW
#define OSVERSIONINFO OSVERSIONINFOW
#define TEXTMETRIC TEXTMETRICW
#define WIN32_FIND_DATA WIN32_FIND_DATAW
#define WNDCLASS WNDCLASSW
#define WNDCLASSEX WNDCLASSEXW
#define MAKEINTRESOURCE MAKEINTRESOURCEW
#define SB_GETTEXT SB_GETTEXTW
#define SB_GETTEXTLENGTH SB_GETTEXTLENGTHW
#define CreateWindow CreateWindowW
#endif
