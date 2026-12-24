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
// xpthunk_cng.cpp (cowkit 0.23.8, requested by Forrest Cowcat) -- bcrypt.dll and ncrypt.dll, the
// "Cryptography API: Next Generation" (CNG, Vista).  XP has neither DLL.  A static Qt 6.12 imports
// 14 of their functions (QtNetwork's Schannel TLS backend: keys, certificates, symmetric ciphers),
// found in Consed 29.2.5.71's XP build (2026-12-05).  On XP every one of them says "not
// supported": the out handles / pointers are cleared, BCrypt* returns STATUS_NOT_SUPPORTED,
// NCrypt* NTE_NOT_SUPPORTED.  So TLS with a client key, or Qt's own key encryption, does not work
// on XP; plain sockets and the rest of the program do (XP's Schannel itself is in secur32.dll).
// On Vista and later Windows' own functions are used, as always.
// The parameters are written as plain types (void*, ULONG ...) so that bcrypt.h / ncrypt.h are
// not needed; the stdcall argument sizes are checked as for every XPTHUNK.

#include "xpthunk.h"

static const wchar_t szBcrypt[] = L"bcrypt.dll";
static const wchar_t szNcrypt[] = L"ncrypt.dll";

static const LONG statusNotSupported = (LONG) 0xC00000BBL;   // STATUS_NOT_SUPPORTED
static const LONG nteNotSupported    = (LONG) 0x80090029L;   // NTE_NOT_SUPPORTED
static const LONG nteInvalidHandle   = (LONG) 0x80090026L;   // NTE_INVALID_HANDLE

// ---- bcrypt.dll

XPTHUNK( szBcrypt, LONG, BCryptOpenAlgorithmProvider, 16,
         ( void** phAlgorithm, LPCWSTR pszAlgId, LPCWSTR pszImplementation, ULONG dwFlags ),
         ( phAlgorithm, pszAlgId, pszImplementation, dwFlags ) ) {
   (void) pszAlgId; (void) pszImplementation; (void) dwFlags;
   if ( phAlgorithm ) *phAlgorithm = NULL;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, LONG, BCryptCloseAlgorithmProvider, 8,
         ( void* hAlgorithm, ULONG dwFlags ), ( hAlgorithm, dwFlags ) ) {
   (void) hAlgorithm; (void) dwFlags;
   return statusNotSupported;   // there is never a handle to close
}

// BCryptGenRandom (CowKit 0.37.35.53, requested by Forrest Cowcat): FFmpeg 9's libavutil
// (random_seed.c) imports it, for Qt Multimedia's FFmpeg player on XP.  With
// BCRYPT_USE_SYSTEM_PREFERRED_RNG (2) and no handle it gives real random bytes from XP's own
// generator, advapi32's RtlGenRandom (SystemFunction036, the one Qt's QRandomGenerator uses), looked
// up by name; with an algorithm handle it says STATUS_INVALID_HANDLE, as no handle can exist on XP
// (BCryptOpenAlgorithmProvider above says "not supported", so FFmpeg takes its other seed).
XPTHUNK( szBcrypt, LONG, BCryptGenRandom, 16,
         ( void* hAlgorithm, PUCHAR pbBuffer, ULONG cbBuffer, ULONG dwFlags ),
         ( hAlgorithm, pbBuffer, cbBuffer, dwFlags ) ) {
   const LONG statusSuccess = 0;
   const LONG statusInvalidHandle = (LONG) 0xC0000008L;      // STATUS_INVALID_HANDLE
   const LONG statusInvalidParameter = (LONG) 0xC000000DL;   // STATUS_INVALID_PARAMETER
   const LONG statusUnsuccessful = (LONG) 0xC0000001L;       // STATUS_UNSUCCESSFUL
   if ( hAlgorithm || !( dwFlags & 2 ) )
      return statusInvalidHandle;
   if ( !pbBuffer && cbBuffer )
      return statusInvalidParameter;
   typedef BOOLEAN ( WINAPI* RtlGenRandomFn )( PVOID, ULONG );
   const RtlGenRandomFn pGen =
      (RtlGenRandomFn) (void*) xpthunkLookup( L"advapi32.dll", "SystemFunction036" );
   if ( !pGen || !pGen( pbBuffer, cbBuffer ) )
      return statusUnsuccessful;
   return statusSuccess;
}

XPTHUNK( szBcrypt, LONG, BCryptSetProperty, 20,
         ( void* hObject, LPCWSTR pszProperty, void* pbInput, ULONG cbInput, ULONG dwFlags ),
         ( hObject, pszProperty, pbInput, cbInput, dwFlags ) ) {
   (void) hObject; (void) pszProperty; (void) pbInput; (void) cbInput; (void) dwFlags;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, LONG, BCryptGenerateSymmetricKey, 28,
         ( void* hAlgorithm, void** phKey, void* pbKeyObject, ULONG cbKeyObject,
           void* pbSecret, ULONG cbSecret, ULONG dwFlags ),
         ( hAlgorithm, phKey, pbKeyObject, cbKeyObject, pbSecret, cbSecret, dwFlags ) ) {
   (void) hAlgorithm; (void) pbKeyObject; (void) cbKeyObject; (void) pbSecret; (void) cbSecret; (void) dwFlags;
   if ( phKey ) *phKey = NULL;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, LONG, BCryptDestroyKey, 4, ( void* hKey ), ( hKey ) ) {
   (void) hKey;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, LONG, BCryptEncrypt, 40,
         ( void* hKey, void* pbInput, ULONG cbInput, void* pPaddingInfo, void* pbIV, ULONG cbIV,
           void* pbOutput, ULONG cbOutput, ULONG* pcbResult, ULONG dwFlags ),
         ( hKey, pbInput, cbInput, pPaddingInfo, pbIV, cbIV, pbOutput, cbOutput, pcbResult, dwFlags ) ) {
   (void) hKey; (void) pbInput; (void) cbInput; (void) pPaddingInfo; (void) pbIV; (void) cbIV;
   (void) pbOutput; (void) cbOutput; (void) dwFlags;
   if ( pcbResult ) *pcbResult = 0;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, LONG, BCryptDecrypt, 40,
         ( void* hKey, void* pbInput, ULONG cbInput, void* pPaddingInfo, void* pbIV, ULONG cbIV,
           void* pbOutput, ULONG cbOutput, ULONG* pcbResult, ULONG dwFlags ),
         ( hKey, pbInput, cbInput, pPaddingInfo, pbIV, cbIV, pbOutput, cbOutput, pcbResult, dwFlags ) ) {
   (void) hKey; (void) pbInput; (void) cbInput; (void) pPaddingInfo; (void) pbIV; (void) cbIV;
   (void) pbOutput; (void) cbOutput; (void) dwFlags;
   if ( pcbResult ) *pcbResult = 0;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, LONG, BCryptEnumContextFunctions, 20,
         ( ULONG dwTable, LPCWSTR pszContext, ULONG dwInterface, ULONG* pcbBuffer, void** ppBuffer ),
         ( dwTable, pszContext, dwInterface, pcbBuffer, ppBuffer ) ) {
   (void) dwTable; (void) pszContext; (void) dwInterface;
   if ( pcbBuffer ) *pcbBuffer = 0;
   if ( ppBuffer ) *ppBuffer = NULL;
   return statusNotSupported;
}

XPTHUNK( szBcrypt, void, BCryptFreeBuffer, 4, ( void* pvBuffer ), ( pvBuffer ) ) {
   (void) pvBuffer;   // nothing was ever handed out
}

// ---- ncrypt.dll

XPTHUNK( szNcrypt, LONG, NCryptOpenStorageProvider, 12,
         ( ULONG_PTR* phProvider, LPCWSTR pszProviderName, ULONG dwFlags ),
         ( phProvider, pszProviderName, dwFlags ) ) {
   (void) pszProviderName; (void) dwFlags;
   if ( phProvider ) *phProvider = 0;
   return nteNotSupported;
}

XPTHUNK( szNcrypt, LONG, NCryptImportKey, 32,
         ( ULONG_PTR hProvider, ULONG_PTR hImportKey, LPCWSTR pszBlobType, void* pParameterList,
           ULONG_PTR* phKey, void* pbData, ULONG cbData, ULONG dwFlags ),
         ( hProvider, hImportKey, pszBlobType, pParameterList, phKey, pbData, cbData, dwFlags ) ) {
   (void) hProvider; (void) hImportKey; (void) pszBlobType; (void) pParameterList; (void) pbData;
   (void) cbData; (void) dwFlags;
   if ( phKey ) *phKey = 0;
   return nteNotSupported;
}

XPTHUNK( szNcrypt, LONG, NCryptExportKey, 32,
         ( ULONG_PTR hKey, ULONG_PTR hExportKey, LPCWSTR pszBlobType, void* pParameterList,
           void* pbOutput, ULONG cbOutput, ULONG* pcbResult, ULONG dwFlags ),
         ( hKey, hExportKey, pszBlobType, pParameterList, pbOutput, cbOutput, pcbResult, dwFlags ) ) {
   (void) hKey; (void) hExportKey; (void) pszBlobType; (void) pParameterList; (void) pbOutput;
   (void) cbOutput; (void) dwFlags;
   if ( pcbResult ) *pcbResult = 0;
   return nteNotSupported;
}

XPTHUNK( szNcrypt, LONG, NCryptSetProperty, 20,
         ( ULONG_PTR hObject, LPCWSTR pszProperty, void* pbInput, ULONG cbInput, ULONG dwFlags ),
         ( hObject, pszProperty, pbInput, cbInput, dwFlags ) ) {
   (void) hObject; (void) pszProperty; (void) pbInput; (void) cbInput; (void) dwFlags;
   return nteNotSupported;
}

XPTHUNK( szNcrypt, LONG, NCryptFreeObject, 4, ( ULONG_PTR hObject ), ( hObject ) ) {
   (void) hObject;
   return nteInvalidHandle;   // there is never an object to free
}
