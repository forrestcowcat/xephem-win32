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
// xpthunk_uiautomation.cpp -- UI Automation (uiautomationcore.dll, Vista /
// 7; on XP only with an add-on update).  Without it Qt 6's accessibility
// has no one to talk to: no client is listening, no provider is handed
// out, events go nowhere.  With the update installed, the real functions
// are used.
// (cowkit 0.16.16, requested by Forrest Cowcat, for the Qt 6 XP / Vista
// builds with MSVC)

#include "xpthunk.h"

static const wchar_t szUia[] = L"uiautomationcore.dll";

XPTHUNK( szUia, BOOL, UiaClientsAreListening, 0, ( void ), () ) {
   return FALSE;
}

XPTHUNK( szUia, LRESULT, UiaReturnRawElementProvider, 16,
         ( HWND hwnd, WPARAM wParam, LPARAM lParam, void* el ),
         ( hwnd, wParam, lParam, el ) ) {
   (void) hwnd; (void) wParam; (void) lParam; (void) el;
   return 0;
}

XPTHUNK( szUia, HRESULT, UiaHostProviderFromHwnd, 8,
         ( HWND hwnd, void** ppProvider ), ( hwnd, ppProvider ) ) {
   (void) hwnd;
   if ( ppProvider )
      *ppProvider = NULL;
   return E_NOTIMPL;
}

XPTHUNK( szUia, HRESULT, UiaRaiseAutomationEvent, 8,
         ( void* pProvider, int id ), ( pProvider, id ) ) {
   (void) pProvider; (void) id;
   return E_NOTIMPL;
}

XPTHUNK( szUia, HRESULT, UiaRaiseAutomationPropertyChangedEvent, 40,
         ( void* pProvider, int id, VARIANT oldValue, VARIANT newValue ),
         ( pProvider, id, oldValue, newValue ) ) {
   (void) pProvider; (void) id; (void) oldValue; (void) newValue;
   return E_NOTIMPL;
}

XPTHUNK( szUia, HRESULT, UiaRaiseNotificationEvent, 20,
         ( void* provider, int notificationKind, int notificationProcessing,
           BSTR displayString, BSTR activityId ),
         ( provider, notificationKind, notificationProcessing, displayString,
           activityId ) ) {
   (void) provider; (void) notificationKind; (void) notificationProcessing;
   (void) displayString; (void) activityId;
   return E_NOTIMPL;
}
