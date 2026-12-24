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
// xpthunk_graphics.cpp -- the drawing DLLs XP lacks or has older:
// dwmapi.dll (the desktop compositor, Vista: XP has no dwmapi.dll at all),
// d3d11.dll / dxgi.dll (Direct3D 11, Vista SP2 / 7: none on XP), and the
// Vista additions to uxtheme.dll.  Without these imports the module loads
// on XP; at run time each says "no compositor / no Direct3D 11 / not
// supported", which is what callers (Qt) already expect on old systems.

#include "xpthunk.h"
#include <uxtheme.h>

static const wchar_t szDwmapi[] = L"dwmapi.dll";
static const wchar_t szUxtheme[] = L"uxtheme.dll";
static const wchar_t szD3d11[] = L"d3d11.dll";
static const wchar_t szDxgi[] = L"dxgi.dll";
static const wchar_t szD3d12[] = L"d3d12.dll";   // (cowkit 0.23.5)

// dwmapi's error when there is no composition
static const HRESULT hrCompositionDisabled = (HRESULT) 0x80263001L;   // DWM_E_COMPOSITIONDISABLED
// dxgi's "this system cannot do it"
static const HRESULT hrDxgiUnsupported = (HRESULT) 0x887A0004L;       // DXGI_ERROR_UNSUPPORTED


// ---------------------------------------------------------------- dwmapi

XPTHUNK( szDwmapi, HRESULT, DwmIsCompositionEnabled, 4,
         ( BOOL* pfEnabled ), ( pfEnabled ) ) {
   if ( !pfEnabled )
      return E_INVALIDARG;
   *pfEnabled = FALSE;
   return S_OK;
}

XPTHUNK( szDwmapi, HRESULT, DwmExtendFrameIntoClientArea, 8,
         ( HWND hWnd, const void* pMarInset ), ( hWnd, pMarInset ) ) {
   (void) hWnd; (void) pMarInset;
   return hrCompositionDisabled;
}

XPTHUNK( szDwmapi, HRESULT, DwmEnableBlurBehindWindow, 8,
         ( HWND hWnd, const void* pBlurBehind ), ( hWnd, pBlurBehind ) ) {
   (void) hWnd; (void) pBlurBehind;
   return hrCompositionDisabled;
}

XPTHUNK( szDwmapi, BOOL, DwmDefWindowProc, 20,
         ( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* plResult ),
         ( hWnd, msg, wParam, lParam, plResult ) ) {
   (void) hWnd; (void) msg; (void) wParam; (void) lParam;
   if ( plResult ) *plResult = 0;
   return FALSE;   // not handled: the window's own procedure goes on
}

// (DWMWA_EXTENDED_FRAME_BOUNDS and the rest: callers fall back to
// GetWindowRect)
XPTHUNK( szDwmapi, HRESULT, DwmGetWindowAttribute, 16,
         ( HWND hwnd, DWORD dwAttribute, PVOID pvAttribute, DWORD cbAttribute ),
         ( hwnd, dwAttribute, pvAttribute, cbAttribute ) ) {
   (void) hwnd; (void) dwAttribute; (void) pvAttribute; (void) cbAttribute;
   return hrCompositionDisabled;
}

XPTHUNK( szDwmapi, HRESULT, DwmSetWindowAttribute, 16,
         ( HWND hwnd, DWORD dwAttribute, LPCVOID pvAttribute, DWORD cbAttribute ),
         ( hwnd, dwAttribute, pvAttribute, cbAttribute ) ) {
   (void) hwnd; (void) dwAttribute; (void) pvAttribute; (void) cbAttribute;
   return hrCompositionDisabled;
}


// (Qt WinExtras' QtWin:: functions)
XPTHUNK( szDwmapi, HRESULT, DwmEnableComposition, 4,
         ( UINT uCompositionAction ), ( uCompositionAction ) ) {
   (void) uCompositionAction;
   return hrCompositionDisabled;
}

XPTHUNK( szDwmapi, HRESULT, DwmGetColorizationColor, 8,
         ( DWORD* pcrColorization, BOOL* pfOpaqueBlend ),
         ( pcrColorization, pfOpaqueBlend ) ) {
   (void) pcrColorization; (void) pfOpaqueBlend;
   return hrCompositionDisabled;
}

// the taskbar thumbnails (Windows 7): XP's taskbar has none
XPTHUNK( szDwmapi, HRESULT, DwmInvalidateIconicBitmaps, 4,
         ( HWND hwnd ), ( hwnd ) ) {
   (void) hwnd;
   return hrCompositionDisabled;
}

XPTHUNK( szDwmapi, HRESULT, DwmSetIconicLivePreviewBitmap, 16,
         ( HWND hwnd, HBITMAP hbmp, POINT* pptClient, DWORD dwSITFlags ),
         ( hwnd, hbmp, pptClient, dwSITFlags ) ) {
   (void) hwnd; (void) hbmp; (void) pptClient; (void) dwSITFlags;
   return hrCompositionDisabled;
}

XPTHUNK( szDwmapi, HRESULT, DwmSetIconicThumbnail, 12,
         ( HWND hwnd, HBITMAP hbmp, DWORD dwSITFlags ),
         ( hwnd, hbmp, dwSITFlags ) ) {
   (void) hwnd; (void) hbmp; (void) dwSITFlags;
   return hrCompositionDisabled;
}


// ---------------------------------------------------------------- uxtheme

// DrawThemeTextEx (Vista): XP's DrawThemeText; the Vista extras (glow,
// shadow, a text colour of its own, DTT_CALCRECT) are not drawn
XPTHUNK( szUxtheme, HRESULT, DrawThemeTextEx, 36,
         ( HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText,
           int cchText, DWORD dwTextFlags, LPRECT pRect, const DTTOPTS* pOptions ),
         ( hTheme, hdc, iPartId, iStateId, pszText, cchText, dwTextFlags, pRect,
           pOptions ) ) {
   (void) pOptions;
   if ( !pRect )
      return E_INVALIDARG;
   // XP's own DrawThemeText, by name (xpthunk.h)
   const auto pDrawThemeText = XPTHUNK_XP_FUNCTION( szUxtheme, DrawThemeText );
   if ( !pDrawThemeText )
      return E_NOTIMPL;
   return pDrawThemeText( hTheme, hdc, iPartId, iStateId, pszText, cchText,
                         dwTextFlags, 0, pRect );
}

XPTHUNK( szUxtheme, HRESULT, SetWindowThemeAttribute, 16,
         ( HWND hwnd, enum WINDOWTHEMEATTRIBUTETYPE eAttribute, PVOID pvAttribute,
           DWORD cbAttribute ),
         ( hwnd, eAttribute, pvAttribute, cbAttribute ) ) {
   (void) hwnd; (void) eAttribute; (void) pvAttribute; (void) cbAttribute;
   return E_NOTIMPL;
}

// (no theme animations on XP: duration 0)
XPTHUNK( szUxtheme, HRESULT, GetThemeTransitionDuration, 24,
         ( HTHEME hTheme, int iPartId, int iStateIdFrom, int iStateIdTo,
           int iPropId, DWORD* pdwDuration ),
         ( hTheme, iPartId, iStateIdFrom, iStateIdTo, iPropId, pdwDuration ) ) {
   (void) hTheme; (void) iPartId; (void) iStateIdFrom; (void) iStateIdTo;
   (void) iPropId;
   if ( pdwDuration ) *pdwDuration = 0;
   return E_NOTIMPL;
}


// ---------------------------------------------------------------- Direct3D 11

// (Qt's QRhi D3D11 backend: Qt Widgets never asks for it; Qt Quick then
// uses its OpenGL or software way)
XPTHUNK( szD3d11, HRESULT, D3D11CreateDevice, 40,
         ( void* pAdapter, int DriverType, HMODULE Software, UINT Flags,
           const void* pFeatureLevels, UINT FeatureLevels, UINT SDKVersion,
           void** ppDevice, void* pFeatureLevel, void** ppImmediateContext ),
         ( pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels,
           SDKVersion, ppDevice, pFeatureLevel, ppImmediateContext ) ) {
   (void) pAdapter; (void) DriverType; (void) Software; (void) Flags;
   (void) pFeatureLevels; (void) FeatureLevels; (void) SDKVersion;
   (void) pFeatureLevel;
   if ( ppDevice ) *ppDevice = NULL;
   if ( ppImmediateContext ) *ppImmediateContext = NULL;
   return hrDxgiUnsupported;
}

XPTHUNK( szDxgi, HRESULT, CreateDXGIFactory1, 8,
         ( REFIID riid, void** ppFactory ), ( riid, ppFactory ) ) {
   (void) riid;
   if ( ppFactory ) *ppFactory = NULL;
   return hrDxgiUnsupported;
}


// ---------------------------------------------------------------- more for Qt 6 (cowkit 0.16.16)
// (requested by Forrest Cowcat, for the Qt 6 XP / Vista builds with MSVC)

// D3D12SerializeVersionedRootSignature (Direct3D 12, Windows 10): no Direct3D 12.  (cowkit 0.23.5,
// requested by Forrest Cowcat: Qt 6.12's QtGui builds its D3D12 backend on Windows whatever is
// configured -- src/gui/CMakeLists.txt links d3d12 unconditionally -- and imports this one
// function from d3d12.dll; the others it loads at run time.  0.16.16's note "configure Qt
// without d3d12.dll" was wrong: there is no such switch.)  Qt asks for it only when a D3D12 QRhi
// is made, which the XP / Vista builds never do.
XPTHUNK( szD3d12, HRESULT, D3D12SerializeVersionedRootSignature, 12,
         ( const void* pRootSignature, void** ppBlob, void** ppErrorBlob ),
         ( pRootSignature, ppBlob, ppErrorBlob ) ) {
   (void) pRootSignature;
   if ( ppBlob ) *ppBlob = NULL;
   if ( ppErrorBlob ) *ppErrorBlob = NULL;
   return E_NOTIMPL;
}

// D3D12CreateDevice / D3D12GetDebugInterface (Direct3D 12, Windows 10): no Direct3D 12.  (cowkit
// 0.23.7, requested by Forrest Cowcat: the static Qt 6.12 imports them from d3d12.dll by ordinal --
// 101 and 102 -- which 0.23.5's measurement of Qt's DLLs passed over, as it looked at names only;
// found in Consed 29.2.5.70's Vista build.  The slot takes the import whether it is by name or by
// ordinal; the resolver asks for the name, which d3d12.dll exports too.)  Qt calls them only for a
// D3D12 QRhi, which the XP / Vista builds never make.
XPTHUNK( szD3d12, HRESULT, D3D12CreateDevice, 16,
         ( IUnknown* pAdapter, int nMinimumFeatureLevel, REFIID riid, void** ppDevice ),
         ( pAdapter, nMinimumFeatureLevel, riid, ppDevice ) ) {
   (void) pAdapter; (void) nMinimumFeatureLevel; (void) riid;
   if ( ppDevice ) *ppDevice = NULL;
   return hrDxgiUnsupported;
}

XPTHUNK( szD3d12, HRESULT, D3D12GetDebugInterface, 8,
         ( REFIID riid, void** ppvDebug ),
         ( riid, ppvDebug ) ) {
   (void) riid;
   if ( ppvDebug ) *ppvDebug = NULL;
   return E_NOINTERFACE;
}

// CreateDXGIFactory2 (Windows 8.1): no such DXGI
XPTHUNK( szDxgi, HRESULT, CreateDXGIFactory2, 12,
         ( UINT Flags, REFIID riid, void** ppFactory ),
         ( Flags, riid, ppFactory ) ) {
   (void) Flags; (void) riid;
   if ( ppFactory )
      *ppFactory = NULL;
   return hrDxgiUnsupported;
}

// DWriteCreateFactory (DirectWrite, Vista SP2 / 7): none on XP.  Qt 6
// then needs its GDI font engine: start the program with
// -platform windows:fontengine=gdi (or QT_QPA_PLATFORM=windows:fontengine=gdi).
XPTHUNK( L"dwrite.dll", HRESULT, DWriteCreateFactory, 12,
         ( int factoryType, REFIID iid, IUnknown** factory ),
         ( factoryType, iid, factory ) ) {
   (void) factoryType; (void) iid;
   if ( factory )
      *factory = NULL;
   return E_NOTIMPL;
}

// GetDpiForMonitor (shcore, Windows 8.1): XP's one DPI
XPTHUNK( L"api-ms-win-shcore-scaling-l1-1-1.dll", HRESULT, GetDpiForMonitor, 16,
         ( HMONITOR hmonitor, int dpiType, UINT* dpiX, UINT* dpiY ),
         ( hmonitor, dpiType, dpiX, dpiY ) ) {
   (void) hmonitor; (void) dpiType;
   if ( !dpiX || !dpiY )
      return E_INVALIDARG;
   *dpiX = xpthunkScreenDpi( NULL, false );   // xpthunk_user32.cpp
   *dpiY = xpthunkScreenDpi( NULL, true );
   return S_OK;
}

// WcsCreateIccProfile (mscms, Vista): XP's colour system has no WCS
XPTHUNK( L"mscms.dll", HANDLE, WcsCreateIccProfile, 8,
         ( HANDLE hWcsProfile, DWORD dwOptions ), ( hWcsProfile, dwOptions ) ) {
   (void) hWcsProfile; (void) dwOptions;
   SetLastError( ERROR_NOT_SUPPORTED );
   return NULL;
}
