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
// xpthunk_iphlpapi.cpp -- iphlpapi.dll's interface LUID functions (Vista).
// XP has no LUIDs; an interface is known by its index.  So here the LUID
// carries the index (NetLuidIndex) and the name is "if<index>": each
// function undoes what the other made, which is all callers (Qt's
// QNetworkInterface) need -- converting back and forth.

#include <winsock2.h>   // before windows.h (xpthunk.h)
#include "xpthunk.h"
#include <iphlpapi.h>
#include <wchar.h>
#include <stdlib.h>

static const wchar_t szIphlpapi[] = L"iphlpapi.dll";

XPTHUNK( szIphlpapi, DWORD, ConvertInterfaceIndexToLuid, 8,
         ( NET_IFINDEX InterfaceIndex, PNET_LUID InterfaceLuid ),
         ( InterfaceIndex, InterfaceLuid ) ) {
   if ( !InterfaceLuid )
      return ERROR_INVALID_PARAMETER;
   InterfaceLuid->Value = 0;
   InterfaceLuid->Info.NetLuidIndex = InterfaceIndex & 0xFFFFFF;
   InterfaceLuid->Info.IfType = IF_TYPE_OTHER;
   return NO_ERROR;
}

XPTHUNK( szIphlpapi, DWORD, ConvertInterfaceLuidToIndex, 8,
         ( const NET_LUID* InterfaceLuid, PNET_IFINDEX InterfaceIndex ),
         ( InterfaceLuid, InterfaceIndex ) ) {
   if ( !InterfaceLuid || !InterfaceIndex )
      return ERROR_INVALID_PARAMETER;
   *InterfaceIndex = (NET_IFINDEX) InterfaceLuid->Info.NetLuidIndex;
   return NO_ERROR;
}

XPTHUNK( szIphlpapi, DWORD, ConvertInterfaceLuidToNameW, 12,
         ( const NET_LUID* InterfaceLuid, PWSTR InterfaceName, SIZE_T Length ),
         ( InterfaceLuid, InterfaceName, Length ) ) {
   wchar_t szName[32];
   if ( !InterfaceLuid || !InterfaceName )
      return ERROR_INVALID_PARAMETER;
   XPTHUNK_SNWPRINTF( szName, 32, L"if%lu", (unsigned long) InterfaceLuid->Info.NetLuidIndex );
   szName[31] = 0;
   if ( wcslen( szName ) + 1 > Length )
      return ERROR_NOT_ENOUGH_MEMORY;
   XPTHUNK_WCSCPY( InterfaceName, Length, szName );
   return NO_ERROR;
}

XPTHUNK( szIphlpapi, DWORD, ConvertInterfaceNameToLuidW, 8,
         ( const WCHAR* InterfaceName, NET_LUID* InterfaceLuid ),
         ( InterfaceName, InterfaceLuid ) ) {
   if ( !InterfaceName || !InterfaceLuid || wcsncmp( InterfaceName, L"if", 2 ) != 0 )
      return ERROR_INVALID_NAME;
   wchar_t* pEnd = NULL;
   const unsigned long ulIndex = wcstoul( InterfaceName + 2, &pEnd, 10 );
   if ( pEnd == InterfaceName + 2 || *pEnd )
      return ERROR_INVALID_NAME;
   InterfaceLuid->Value = 0;
   InterfaceLuid->Info.NetLuidIndex = ulIndex & 0xFFFFFF;
   InterfaceLuid->Info.IfType = IF_TYPE_OTHER;
   return NO_ERROR;
}


// ---------------------------------------------------------------- dnsapi (cowkit 0.16.16)
// DnsQueryEx (Windows 8): not on XP or Windows 7.  Qt uses it only for
// QDnsLookup with a chosen name server; the lookup then fails with this.
// (requested by Forrest Cowcat, for the Qt 6 XP / Vista builds with MSVC)
XPTHUNK( L"dnsapi.dll", LONG, DnsQueryEx, 12,
         ( void* pQueryRequest, void* pQueryResults, void* pCancelHandle ),
         ( pQueryRequest, pQueryResults, pCancelHandle ) ) {
   (void) pQueryRequest; (void) pQueryResults; (void) pCancelHandle;
   return ERROR_NOT_SUPPORTED;
}
