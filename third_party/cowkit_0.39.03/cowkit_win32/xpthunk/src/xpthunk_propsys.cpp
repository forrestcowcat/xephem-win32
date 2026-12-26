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
// xpthunk_propsys.cpp (CowKit 0.37.35.01, requested by Forrest Cowcat) -- propsys.dll's
// PROPVARIANT helpers (Vista).  XP has no propsys.dll.  A static Qt 6.12 Multimedia imports
// three of them, to read the audio devices' property stores (qwindows_propertystore.cpp: the
// friendly name, the form factor, the container id), found in mmxptest's import table
// (2026-12-22).  The fallbacks do the conversions those properties need, as Windows' own do:
//   PropVariantToStringAlloc  VT_EMPTY -> ""; VT_LPWSTR, VT_BSTR, VT_LPSTR (ANSI code page);
//                             VT_I1..VT_UI8, VT_INT, VT_UINT -> decimal; VT_CLSID -> "{...}";
//                             VT_BOOL -> "1" / "0"; the string comes from CoTaskMemAlloc
//   PropVariantToUInt32       VT_EMPTY -> 0 (0.37.35.52); the integer types and VT_BOOL in range; out of range
//                             HRESULT_FROM_WIN32( ERROR_ARITHMETIC_OVERFLOW );
//                             VT_LPWSTR / VT_BSTR with a decimal number
//   PropVariantToGUID         VT_CLSID; VT_LPWSTR / VT_BSTR in the "{...}" form (IIDFromString)
// Anything else: TYPE_E_TYPEMISMATCH, and the output cleared.  Vectors, arrays and the rarer
// types (dates, decimals, blobs ...) are not converted.  On Vista and later Windows' own functions
// are used, as always.  ole32.dll (CoTaskMemAlloc, IIDFromString) is looked up by name, as
// everywhere in xpthunk.  propvarutil.h is not included: the PROPVARIANT from propidl.h is enough.

#include "xpthunk.h"
#include <objbase.h>
#include <propidl.h>
#include <string.h>
#include <wchar.h>

static const wchar_t szPropsys[] = L"propsys.dll";
static const wchar_t szOle32[] = L"ole32.dll";

#define xpCoTaskMemAlloc   XPTHUNK_XP_FUNCTION( szOle32, CoTaskMemAlloc )
#define xpIIDFromString    XPTHUNK_XP_FUNCTION( szOle32, IIDFromString )

static const HRESULT hrTypeMismatch = (HRESULT) 0x80028CA0L;   // TYPE_E_TYPEMISMATCH
static const HRESULT hrOverflow     = HRESULT_FROM_WIN32( ERROR_ARITHMETIC_OVERFLOW );

// the integer types: true and the value (as signed or unsigned 64-bit) if it is one
static bool xpthunkPropInteger( const PROPVARIANT& pv, bool& bSigned, LONGLONG& nSigned,
                                ULONGLONG& nUnsigned ) {
   bSigned = true;
   nSigned = 0;
   nUnsigned = 0;
   switch( pv.vt ) {
   case VT_I1:   nSigned = pv.cVal; return true;
   case VT_I2:   nSigned = pv.iVal; return true;
   case VT_I4:   nSigned = pv.lVal; return true;
   case VT_INT:  nSigned = pv.intVal; return true;
   case VT_I8:   nSigned = pv.hVal.QuadPart; return true;
   case VT_BOOL: nSigned = pv.boolVal ? 1 : 0; return true;
   default: break;
   }
   bSigned = false;
   switch( pv.vt ) {
   case VT_UI1:  nUnsigned = pv.bVal; return true;
   case VT_UI2:  nUnsigned = pv.uiVal; return true;
   case VT_UI4:  nUnsigned = pv.ulVal; return true;
   case VT_UINT: nUnsigned = pv.uintVal; return true;
   case VT_UI8:  nUnsigned = pv.uhVal.QuadPart; return true;
   default: return false;
   }
}

// the wide string of a VT_LPWSTR / VT_BSTR (NULL: not one of them; an empty string for a NULL
// pointer, as Windows reads it)
static const wchar_t* xpthunkPropWideString( const PROPVARIANT& pv ) {
   if ( pv.vt == VT_LPWSTR )
      return pv.pwszVal ? pv.pwszVal : L"";
   if ( pv.vt == VT_BSTR )
      return pv.bstrVal ? pv.bstrVal : L"";
   return NULL;
}

// a CoTaskMemAlloc copy of the first nChars characters of sz
static HRESULT xpthunkTaskString( const wchar_t* sz, size_t nChars, PWSTR* ppszOut ) {
   decltype( &CoTaskMemAlloc ) pAlloc = xpCoTaskMemAlloc;
   PWSTR psz = pAlloc ? (PWSTR) pAlloc( ( nChars + 1 ) * sizeof( wchar_t ) ) : NULL;
   if ( !psz )
      return E_OUTOFMEMORY;
   if ( nChars )
      memcpy( psz, sz, nChars * sizeof( wchar_t ) );
   psz[ nChars ] = L'\0';
   *ppszOut = psz;
   return S_OK;
}

XPTHUNK( szPropsys, HRESULT, PropVariantToStringAlloc, 8,
         ( const PROPVARIANT& propvar, PWSTR* ppszOut ), ( propvar, ppszOut ) ) {
   if ( !ppszOut )
      return E_INVALIDARG;
   *ppszOut = NULL;
   if ( propvar.vt == VT_EMPTY )
      return xpthunkTaskString( L"", 0, ppszOut );
   if ( const wchar_t* szWide = xpthunkPropWideString( propvar ) )
      return xpthunkTaskString( szWide, wcslen( szWide ), ppszOut );
   if ( propvar.vt == VT_LPSTR ) {
      const char* sz = propvar.pszVal ? propvar.pszVal : "";
      const int nChars = MultiByteToWideChar( CP_ACP, 0, sz, -1, NULL, 0 );   // with the NUL
      if ( nChars <= 0 )
         return HRESULT_FROM_WIN32( GetLastError() );
      decltype( &CoTaskMemAlloc ) pAlloc = xpCoTaskMemAlloc;
      PWSTR psz = pAlloc ? (PWSTR) pAlloc( (size_t) nChars * sizeof( wchar_t ) ) : NULL;
      if ( !psz )
         return E_OUTOFMEMORY;
      MultiByteToWideChar( CP_ACP, 0, sz, -1, psz, nChars );
      *ppszOut = psz;
      return S_OK;
   }
   wchar_t szBuffer[ 40 ];
   if ( propvar.vt == VT_CLSID ) {
      if ( !propvar.puuid )
         return E_INVALIDARG;
      const GUID& g = *propvar.puuid;
      XPTHUNK_SNWPRINTF( szBuffer, 40, L"{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
                         (unsigned long) g.Data1, (unsigned) g.Data2, (unsigned) g.Data3,
                         (unsigned) g.Data4[0], (unsigned) g.Data4[1], (unsigned) g.Data4[2],
                         (unsigned) g.Data4[3], (unsigned) g.Data4[4], (unsigned) g.Data4[5],
                         (unsigned) g.Data4[6], (unsigned) g.Data4[7] );
      return xpthunkTaskString( szBuffer, wcslen( szBuffer ), ppszOut );
   }
   bool bSigned;
   LONGLONG nSigned;
   ULONGLONG nUnsigned;
   if ( !xpthunkPropInteger( propvar, bSigned, nSigned, nUnsigned ) )
      return hrTypeMismatch;
   if ( bSigned )
      XPTHUNK_SNWPRINTF( szBuffer, 40, L"%I64d", nSigned );
   else
      XPTHUNK_SNWPRINTF( szBuffer, 40, L"%I64u", nUnsigned );
   return xpthunkTaskString( szBuffer, wcslen( szBuffer ), ppszOut );
}

XPTHUNK( szPropsys, HRESULT, PropVariantToUInt32, 8,
         ( const PROPVARIANT& propvarIn, ULONG* pulRet ), ( propvarIn, pulRet ) ) {
   if ( !pulRet )
      return E_INVALIDARG;
   *pulRet = 0;
   // (CowKit 0.37.35.52) VT_EMPTY is 0, as Windows' own answers: a device whose property store
   // has no PKEY_AudioEndpoint_PhysicalSpeakers gave Qt's warning only in the fallback run
   if ( propvarIn.vt == VT_EMPTY )
      return S_OK;
   if ( const wchar_t* szWide = xpthunkPropWideString( propvarIn ) ) {
      // a decimal number, nothing else (leading / trailing blanks allowed)
      while ( *szWide == L' ' || *szWide == L'\t' )
         ++szWide;
      if ( *szWide < L'0' || *szWide > L'9' )
         return hrTypeMismatch;
      ULONGLONG n = 0;
      for( ; *szWide >= L'0' && *szWide <= L'9'; ++szWide ) {
         n = n * 10 + (ULONGLONG) ( *szWide - L'0' );
         if ( n > 0xFFFFFFFFULL )
            return hrOverflow;
      }
      while ( *szWide == L' ' || *szWide == L'\t' )
         ++szWide;
      if ( *szWide )
         return hrTypeMismatch;
      *pulRet = (ULONG) n;
      return S_OK;
   }
   bool bSigned;
   LONGLONG nSigned;
   ULONGLONG nUnsigned;
   if ( !xpthunkPropInteger( propvarIn, bSigned, nSigned, nUnsigned ) )
      return hrTypeMismatch;
   if ( bSigned ) {
      if ( nSigned < 0 || nSigned > 0xFFFFFFFFLL )
         return hrOverflow;
      *pulRet = (ULONG) nSigned;
   }
   else {
      if ( nUnsigned > 0xFFFFFFFFULL )
         return hrOverflow;
      *pulRet = (ULONG) nUnsigned;
   }
   return S_OK;
}

XPTHUNK( szPropsys, HRESULT, PropVariantToGUID, 8,
         ( const PROPVARIANT& propvar, GUID* pguid ), ( propvar, pguid ) ) {
   if ( !pguid )
      return E_INVALIDARG;
   memset( pguid, 0, sizeof( GUID ) );
   if ( propvar.vt == VT_CLSID ) {
      if ( !propvar.puuid )
         return E_INVALIDARG;
      *pguid = *propvar.puuid;
      return S_OK;
   }
   const wchar_t* szWide = xpthunkPropWideString( propvar );
   if ( !szWide )
      return hrTypeMismatch;
   decltype( &IIDFromString ) pParse = xpIIDFromString;
   if ( !pParse )
      return E_NOTIMPL;
   GUID g;
   if ( FAILED( pParse( szWide, &g ) ) )
      return hrTypeMismatch;
   *pguid = g;
   return S_OK;
}
