/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_win32/xpthunk: the Win32 functions Windows XP does not have, for programs built with
 * MinGW-w64 against newer Windows headers (first for Forrest Cowcat's Qt port of Consed, where it
 * was the port's own code; written from scratch, no Consed, Windows SDK or YY-Thunks code is used).
 * MinGW-w64 / GNU ld, and MSVC (with the MASM slots in ../msvc/); no Qt.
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
// xpthunk_user32.cpp -- user32.dll functions XP does not have.  XP has no
// touch input, no power-setting notifications and no UIPI message filter,
// so most of these say "nothing to do" the way Windows does when the
// feature is absent; programs (Qt) already handle that.

#include "xpthunk.h"

static const wchar_t szUser32[] = L"user32.dll";


// ChangeWindowMessageFilterEx (Windows 7): XP has no UIPI, every message
// gets through already
XPTHUNK( szUser32, BOOL, ChangeWindowMessageFilterEx, 16,
         ( HWND hwnd, UINT message, DWORD action,
           PCHANGEFILTERSTRUCT pChangeFilterStruct ),
         ( hwnd, message, action, pChangeFilterStruct ) ) {
   (void) hwnd; (void) message; (void) action;
   if ( pChangeFilterStruct && pChangeFilterStruct->cbSize >= sizeof( CHANGEFILTERSTRUCT ) )
      pChangeFilterStruct->ExtStatus = MSGFLTINFO_NONE;
   return TRUE;
}


// the touch functions (Windows 7): no touch input on XP
// (GetSystemMetrics( SM_DIGITIZER ) is 0 there, so callers do not get here)
XPTHUNK( szUser32, BOOL, RegisterTouchWindow, 8,
         ( HWND hwnd, ULONG ulFlags ), ( hwnd, ulFlags ) ) {
   (void) hwnd; (void) ulFlags;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}

XPTHUNK( szUser32, BOOL, UnregisterTouchWindow, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   (void) hwnd;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}

XPTHUNK( szUser32, BOOL, IsTouchWindow, 8,
         ( HWND hwnd, PULONG pulFlags ), ( hwnd, pulFlags ) ) {
   (void) hwnd;
   if ( pulFlags ) *pulFlags = 0;
   return FALSE;
}

XPTHUNK( szUser32, BOOL, GetTouchInputInfo, 16,
         ( HTOUCHINPUT hTouchInput, UINT cInputs, PTOUCHINPUT pInputs,
           int cbSize ),
         ( hTouchInput, cInputs, pInputs, cbSize ) ) {
   (void) hTouchInput; (void) cInputs; (void) pInputs; (void) cbSize;
   SetLastError( ERROR_INVALID_HANDLE );
   return FALSE;
}

XPTHUNK( szUser32, BOOL, CloseTouchInputHandle, 4,
         ( HTOUCHINPUT hTouchInput ), ( hTouchInput ) ) {
   (void) hTouchInput;
   SetLastError( ERROR_INVALID_HANDLE );
   return FALSE;
}


// power-setting notifications (Vista): XP sends none
XPTHUNK( szUser32, HPOWERNOTIFY, RegisterPowerSettingNotification, 12,
         ( HANDLE hRecipient, LPCGUID PowerSettingGuid, DWORD Flags ),
         ( hRecipient, PowerSettingGuid, Flags ) ) {
   (void) hRecipient; (void) PowerSettingGuid; (void) Flags;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return NULL;
}

XPTHUNK( szUser32, BOOL, UnregisterPowerSettingNotification, 4,
         ( HPOWERNOTIFY Handle ), ( Handle ) ) {
   (void) Handle;
   return TRUE;
}


// UpdateLayeredWindowIndirect (Vista): XP's UpdateLayeredWindow() with the
// same fields; the dirty rectangle (only an optimisation) is not used and
// ULW_EX_NORESIZE is dropped
XPTHUNK( szUser32, BOOL, UpdateLayeredWindowIndirect, 8,
         ( HWND hwnd, const UPDATELAYEREDWINDOWINFO* pULWInfo ),
         ( hwnd, pULWInfo ) ) {
   if ( !pULWInfo ) {
      SetLastError( ERROR_INVALID_PARAMETER );
      return FALSE;
   }
   // XP's own UpdateLayeredWindow, by name (xpthunk.h)
   const auto pUpdateLayeredWindow = XPTHUNK_XP_FUNCTION( szUser32, UpdateLayeredWindow );
   if ( !pUpdateLayeredWindow ) {
      SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
      return FALSE;
   }
   return pUpdateLayeredWindow( hwnd, pULWInfo->hdcDst,
                               const_cast<POINT*>( pULWInfo->pptDst ),
                               const_cast<SIZE*>( pULWInfo->psize ),
                               pULWInfo->hdcSrc,
                               const_cast<POINT*>( pULWInfo->pptSrc ),
                               pULWInfo->crKey,
                               const_cast<BLENDFUNCTION*>( pULWInfo->pblend ),
                               pULWInfo->dwFlags & ~0x00000008u /* ULW_EX_NORESIZE */ );
}


// ---------------------------------------------------------------- more for Qt 6 (cowkit 0.16.16)
// What Qt 6.12 imports from user32 beyond Qt 5.15's set (requested by
// Forrest Cowcat, for the Qt 6 XP / Vista builds with MSVC).  XP has one
// DPI for the whole screen, no pointer input, no clipboard listeners and
// no display-configuration API; these say so the way Windows does.

// XP's one DPI (the screen's).  user32 / gdi32 functions are looked up by
// name (xpthunk.h), so xpthunk itself still imports only kernel32.
UINT xpthunkScreenDpi( HWND hwnd, bool bVertical ) {
   const auto pGetDC = XPTHUNK_XP_FUNCTION( L"user32.dll", GetDC );
   const auto pReleaseDC = XPTHUNK_XP_FUNCTION( L"user32.dll", ReleaseDC );
   const auto pGetDeviceCaps = XPTHUNK_XP_FUNCTION( L"gdi32.dll", GetDeviceCaps );
   if ( !pGetDC || !pReleaseDC || !pGetDeviceCaps )
      return 96;
   HDC hdc = pGetDC( hwnd );
   if ( !hdc )
      return 96;
   const int nDpi = pGetDeviceCaps( hdc, bVertical ? LOGPIXELSY : LOGPIXELSX );
   pReleaseDC( hwnd, hdc );
   return nDpi > 0 ? (UINT) nDpi : 96;
}

static BOOL xpthunkIsWindow( HWND hwnd ) {
   const auto pIsWindow = XPTHUNK_XP_FUNCTION( szUser32, IsWindow );
   return pIsWindow && pIsWindow( hwnd );
}

// user32's own function by name; on the rare failure: ERROR_CALL_NOT_IMPLEMENTED
#define XPTHUNK_USER32_CALL( function, failValue, ... )                        \
   const auto p##function = XPTHUNK_XP_FUNCTION( szUser32, function );        \
   if ( !p##function ) {                                                       \
      SetLastError( ERROR_CALL_NOT_IMPLEMENTED );                              \
      return failValue;                                                        \
   }                                                                           \
   return p##function( __VA_ARGS__ );

XPTHUNK( szUser32, UINT, GetDpiForSystem, 0, ( void ), () ) {
   return xpthunkScreenDpi( NULL, false );
}

XPTHUNK( szUser32, UINT, GetDpiForWindow, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   if ( !xpthunkIsWindow( hwnd ) ) {
      SetLastError( ERROR_INVALID_WINDOW_HANDLE );
      return 0;
   }
   return xpthunkScreenDpi( hwnd, false );
}

// the *ForDpi functions (Windows 10): XP's own, at its one DPI
XPTHUNK( szUser32, int, GetSystemMetricsForDpi, 8,
         ( int nIndex, UINT dpi ), ( nIndex, dpi ) ) {
   (void) dpi;
   XPTHUNK_USER32_CALL( GetSystemMetrics, 0, nIndex )
}

XPTHUNK( szUser32, BOOL, AdjustWindowRectExForDpi, 20,
         ( LPRECT lpRect, DWORD dwStyle, BOOL bMenu, DWORD dwExStyle, UINT dpi ),
         ( lpRect, dwStyle, bMenu, dwExStyle, dpi ) ) {
   (void) dpi;
   XPTHUNK_USER32_CALL( AdjustWindowRectEx, FALSE, lpRect, dwStyle, bMenu, dwExStyle )
}

XPTHUNK( szUser32, BOOL, SystemParametersInfoForDpi, 20,
         ( UINT uiAction, UINT uiParam, PVOID pvParam, UINT fWinIni, UINT dpi ),
         ( uiAction, uiParam, pvParam, fWinIni, dpi ) ) {
   (void) dpi;
   XPTHUNK_USER32_CALL( SystemParametersInfoW, FALSE, uiAction, uiParam, pvParam, fWinIni )
}

// DPI awareness contexts (Windows 10).  The handles are Windows' own
// constants: -1 unaware, -2 system aware, -3 / -4 per monitor, -5 unaware
// GDI-scaled.  An XP program sees the screen's real DPI: "system aware".
static HANDLE const hDpiSystemAware = (HANDLE) (LONG_PTR) -2;

XPTHUNK( szUser32, HANDLE, GetThreadDpiAwarenessContext, 0, ( void ), () ) {
   return hDpiSystemAware;
}

XPTHUNK( szUser32, HANDLE, GetWindowDpiAwarenessContext, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   if ( !xpthunkIsWindow( hwnd ) ) {
      SetLastError( ERROR_INVALID_WINDOW_HANDLE );
      return NULL;
   }
   return hDpiSystemAware;
}

XPTHUNK( szUser32, BOOL, IsValidDpiAwarenessContext, 4,
         ( HANDLE value ), ( value ) ) {
   const LONG_PTR n = (LONG_PTR) value;
   return n <= -1 && n >= -5;
}

XPTHUNK( szUser32, BOOL, AreDpiAwarenessContextsEqual, 8,
         ( HANDLE dpiContextA, HANDLE dpiContextB ),
         ( dpiContextA, dpiContextB ) ) {
   return dpiContextA == dpiContextB;
}

XPTHUNK( szUser32, BOOL, SetProcessDpiAwarenessContext, 4,
         ( HANDLE value ), ( value ) ) {
   (void) value;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}

XPTHUNK( szUser32, BOOL, EnableNonClientDpiScaling, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   (void) hwnd;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}

// pointer input (Windows 8): XP sends no WM_POINTER messages, so these are
// only reached if a program asks on its own
#define XPTHUNK_NO_POINTER                                                     \
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );                                 \
   return FALSE;

XPTHUNK( szUser32, BOOL, GetPointerType, 8,
         ( UINT32 pointerId, DWORD* pointerType ), ( pointerId, pointerType ) ) {
   (void) pointerId; (void) pointerType;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, GetPointerInfo, 8,
         ( UINT32 pointerId, void* pointerInfo ), ( pointerId, pointerInfo ) ) {
   (void) pointerId; (void) pointerInfo;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, GetPointerPenInfo, 8,
         ( UINT32 pointerId, void* penInfo ), ( pointerId, penInfo ) ) {
   (void) pointerId; (void) penInfo;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, GetPointerPenInfoHistory, 12,
         ( UINT32 pointerId, UINT32* entriesCount, void* penInfo ),
         ( pointerId, entriesCount, penInfo ) ) {
   (void) pointerId; (void) entriesCount; (void) penInfo;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, GetPointerFrameTouchInfo, 12,
         ( UINT32 pointerId, UINT32* pointerCount, void* touchInfo ),
         ( pointerId, pointerCount, touchInfo ) ) {
   (void) pointerId; (void) pointerCount; (void) touchInfo;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, GetPointerFrameTouchInfoHistory, 16,
         ( UINT32 pointerId, UINT32* entriesCount, UINT32* pointerCount,
           void* touchInfo ),
         ( pointerId, entriesCount, pointerCount, touchInfo ) ) {
   (void) pointerId; (void) entriesCount; (void) pointerCount; (void) touchInfo;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, GetPointerDeviceRects, 12,
         ( HANDLE device, RECT* pointerDeviceRect, RECT* displayRect ),
         ( device, pointerDeviceRect, displayRect ) ) {
   (void) device; (void) pointerDeviceRect; (void) displayRect;
   XPTHUNK_NO_POINTER
}

XPTHUNK( szUser32, BOOL, SkipPointerFrameMessages, 4,
         ( UINT32 pointerId ), ( pointerId ) ) {
   (void) pointerId;
   XPTHUNK_NO_POINTER
}

// clipboard format listeners (Vista): XP's clipboard viewer chain is a
// different mechanism; the program is told "no", and reads the clipboard
// when it needs it (Qt: no dataChanged() signal on XP)
XPTHUNK( szUser32, BOOL, AddClipboardFormatListener, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   (void) hwnd;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}

XPTHUNK( szUser32, BOOL, RemoveClipboardFormatListener, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   (void) hwnd;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}

// ChangeWindowMessageFilter (Vista): no UIPI on XP
XPTHUNK( szUser32, BOOL, ChangeWindowMessageFilter, 8,
         ( UINT message, DWORD dwFlag ), ( message, dwFlag ) ) {
   (void) message; (void) dwFlag;
   return TRUE;
}

// the display-configuration API (Windows 7): not there; callers (Qt's
// monitor names) use the older EnumDisplayDevices instead
XPTHUNK( szUser32, LONG, GetDisplayConfigBufferSizes, 12,
         ( UINT32 flags, UINT32* numPathArrayElements,
           UINT32* numModeInfoArrayElements ),
         ( flags, numPathArrayElements, numModeInfoArrayElements ) ) {
   (void) flags; (void) numPathArrayElements; (void) numModeInfoArrayElements;
   return ERROR_NOT_SUPPORTED;
}

XPTHUNK( szUser32, LONG, QueryDisplayConfig, 24,
         ( UINT32 flags, UINT32* numPathArrayElements, void* pathArray,
           UINT32* numModeInfoArrayElements, void* modeInfoArray,
           void* currentTopologyId ),
         ( flags, numPathArrayElements, pathArray, numModeInfoArrayElements,
           modeInfoArray, currentTopologyId ) ) {
   (void) flags; (void) numPathArrayElements; (void) pathArray;
   (void) numModeInfoArrayElements; (void) modeInfoArray;
   (void) currentTopologyId;
   return ERROR_NOT_SUPPORTED;
}

XPTHUNK( szUser32, LONG, DisplayConfigGetDeviceInfo, 4,
         ( void* requestPacket ), ( requestPacket ) ) {
   (void) requestPacket;
   return ERROR_NOT_SUPPORTED;
}

// SetCoalescableTimer (Windows 8): XP's SetTimer (the tolerance is only a
// power-saving hint)
XPTHUNK( szUser32, UINT_PTR, SetCoalescableTimer, 20,
         ( HWND hWnd, UINT_PTR nIDEvent, UINT uElapse, TIMERPROC lpTimerFunc,
           ULONG uToleranceDelay ),
         ( hWnd, nIDEvent, uElapse, lpTimerFunc, uToleranceDelay ) ) {
   (void) uToleranceDelay;
   XPTHUNK_USER32_CALL( SetTimer, 0, hWnd, nIDEvent, uElapse, lpTimerFunc )
}

// SetDisplayAutoRotationPreferences (Windows 8): no rotation sensors on XP
XPTHUNK( szUser32, BOOL, SetDisplayAutoRotationPreferences, 4,
         ( int orientation ), ( orientation ) ) {
   (void) orientation;
   SetLastError( ERROR_CALL_NOT_IMPLEMENTED );
   return FALSE;
}
