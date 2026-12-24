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
// xpthunk.h -- cowkit's Windows XP thunks for MinGW-w64 (i686 and x86_64).
//
// The idea is the one YY-Thunks (Chuyu-Team, MIT) made known for MSVC; this
// is an independent implementation for GNU ld.  A program or DLL built
// against new Windows headers imports functions XP does not have
// (GetTickCount64, ...), and XP's loader refuses to start it.  xpthunk.o,
// linked into that module, defines the import slot itself:
//
//   __imp__GetTickCount64@0   (i686: __imp__ + stdcall name; x86_64: __imp_Name)
//
// and the plain symbol _GetTickCount64@0, so ld never pulls kernel32's
// import entry for it and the module no longer imports it at all.  The
// slot starts out pointing at a resolver: on the first call it asks the
// running Windows for the real function (GetProcAddress); if there is
// one, the slot is set to it and every later call goes straight there; if
// not (XP), the slot is set to cowkit's own fallback.  So on Windows 7 / 10
// the program runs exactly as before, on XP it runs on the fallbacks.
//
// Link xpthunk.o BEFORE the import libraries (qmake: QMAKE_LFLAGS, or the
// object list); an object file always beats an archive member.
//
// MSVC (cowkit 0.16.16, requested by Forrest Cowcat): C++ cannot name
// __imp__Name@N, so with MSVC the slots and the plain symbols are in
// ../msvc/xpthunk_slots_x86.asm / xpthunk_slots_x64.asm (MASM), generated
// from the XPTHUNK lines by ../msvc/gen_slots.py.  There every slot's
// address is also kept in xpthunkSlotAddress_<name>, which C++ can name;
// the resolver is extern "C" xpthunkResolver_<name>, which the slot starts
// out pointing at.
// The fallbacks are the same code for both compilers.

#ifndef COWKIT_XPTHUNK_H
#define COWKIT_XPTHUNK_H

// the new structures and constants (FILE_INFO_BY_HANDLE_CLASS ...) come
// from the Windows 7 headers; what the module imports is decided by the
// thunks, not by this
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#ifndef NOMINMAX   // (CowKit 0.37.0: windows.h's min / max macros kept out, as in the rest of CowKit)
#define NOMINMAX
#endif
#include <windows.h>

// the DLL a thunk's real function lives in: loaded on first use (XP lacks
// some, e.g. dwmapi.dll; then the fallback is used)
// (xpthunkResolve: for the thunked functions, honours
// COWKIT_XPTHUNK_FALLBACK=1; xpthunkLookup: for XP's own functions the
// fallbacks call, always looked up)
extern "C" FARPROC xpthunkResolve( const wchar_t* szDll, const char* szFunction );
extern "C" FARPROC xpthunkLookup( const wchar_t* szDll, const char* szFunction );

// an XP function the fallbacks need, looked up by name too, so that
// xpthunk.o itself imports nothing but kernel32.dll and msvcrt.dll (and the
// module needs no extra import libraries):
//   XPTHUNK_XP_FUNCTION( L"uxtheme.dll", DrawThemeText )
// is the function pointer (NULL if missing)
#define XPTHUNK_XP_FUNCTION( dll, name )                                        \
   ( (decltype( &name )) (void*) xpthunkLookup( dll, #name ) )

// the stdcall argument size of a function type on i686 (what the @N of
// its symbol says): checked against each XPTHUNK's argbytes at compile
// time, so a wrong number cannot give a slot that nobody calls
#if defined( _M_IX86 ) || defined( __i386__ )
template< class T > struct xpthunkStackBytes {
   static const unsigned n = ( sizeof( T ) + 3 ) & ~3u;
};
// a reference (REFIID ...) is passed as a pointer
template< class T > struct xpthunkStackBytes< T& > {
   static const unsigned n = sizeof( void* );
};
template< class... A > struct xpthunkArgBytes;
template<> struct xpthunkArgBytes<> { static const unsigned n = 0; };
template< class H, class... T > struct xpthunkArgBytes< H, T... > {
   static const unsigned n = xpthunkStackBytes< H >::n + xpthunkArgBytes< T... >::n;
};
template< class R, class... A >
constexpr unsigned xpthunkArgBytesOf( R ( WINAPI* )( A... ) ) {
   return xpthunkArgBytes< A... >::n;
}
#define XPTHUNK_CHECK_ARGBYTES( name, argbytes )                               \
   static_assert( xpthunkArgBytesOf( (xpthunkPfn_##name) 0 ) == argbytes,      \
                  "XPTHUNK " #name ": argbytes is not the stdcall size" );
#else
#define XPTHUNK_CHECK_ARGBYTES( name, argbytes )
#endif

// a 64-bit compare-and-swap (XP's kernel32 has no
// InterlockedCompareExchange64; both compilers make cmpxchg8b inline)
#if defined( _MSC_VER )
#include <intrin.h>
#define XPTHUNK_CAS64( p, oldValue, newValue )                                 \
   ( _InterlockedCompareExchange64( (p), (newValue), (oldValue) ) == (oldValue) )
#else
#define XPTHUNK_CAS64( p, oldValue, newValue )                                 \
   __sync_bool_compare_and_swap( (p), (oldValue), (newValue) )
#endif

// bounded wide-string formatting and copying: MSVC's checked functions
// (MSVC warns about the plain ones), XP's msvcrt.dll ones with MinGW (it
// has no _s functions; the sizes are checked by the callers)
#if defined( _MSC_VER )
#define XPTHUNK_SNWPRINTF( buffer, count, ... )                                \
   _snwprintf_s( (buffer), (count), _TRUNCATE, __VA_ARGS__ )
#define XPTHUNK_WCSCPY( destination, count, source )                           \
   wcscpy_s( (destination), (count), (source) )
// (CowKit 0.23.1: appends as much of source as fits, as wcsncat with the room left did; MSVC
// warned C4996 on wcsncat, found by Forrest Cowcat's first real build_msvc.bat run)
#define XPTHUNK_WCSCAT( destination, count, source )                           \
   wcsncat_s( (destination), (count), (source), _TRUNCATE )
#else
#define XPTHUNK_SNWPRINTF( buffer, count, ... )                                \
   _snwprintf( (buffer), (count), __VA_ARGS__ )
#define XPTHUNK_WCSCPY( destination, count, source )                           \
   wcscpy( (destination), (source) )
#define XPTHUNK_WCSCAT( destination, count, source )                           \
   wcsncat( (destination), (source), (count) - wcslen( destination ) - 1 )
#endif

// the screen's DPI, as XP has it (xpthunk_user32.cpp; 96 if unknown)
UINT xpthunkScreenDpi( HWND hwnd, bool bVertical );

#define XPTHUNK_STR2( x ) #x
#define XPTHUNK_STR( x ) XPTHUNK_STR2( x )

#ifdef _WIN64
#define XPTHUNK_IMP_SYMBOL( name, argbytes )   "__imp_" #name
#define XPTHUNK_PLAIN_SYMBOL( name, argbytes ) #name
#else
#define XPTHUNK_IMP_SYMBOL( name, argbytes )   "__imp__" #name "@" #argbytes
#define XPTHUNK_PLAIN_SYMBOL( name, argbytes ) "_" #name "@" #argbytes
#endif

// XPTHUNK( dll, ret, name, argbytes, (params), (args) )
//   dll       L"kernel32.dll" ...
//   argbytes  the stdcall argument size on i686 (4 per argument, 8 for a
//             64-bit one): it is part of the i686 symbol name
//   then the fallback body follows:  { ... }  as the function
//   (C++: a void function may return a void call, as the resolver does)
//   xpthunkFallback_<name>( params )
// XPTHUNK_MSVC: the MSVC form (also set by -DXPTHUNK_MSVC_SLOTS, which
// builds the MSVC form with clang / gcc to check it without MSVC)
#if defined( _MSC_VER ) || defined( XPTHUNK_MSVC_SLOTS )
#define XPTHUNK_MSVC 1
#else
#define XPTHUNK_MSVC 0
#endif

#if XPTHUNK_MSVC
// MSVC: the slot (and the plain symbol) are in the generated .asm; the
// resolver has C linkage so that the .asm can point the slot at it
#define XPTHUNK( dll, ret, name, argbytes, params, args )                      \
   static ret WINAPI xpthunkFallback_##name params;                            \
   typedef ret ( WINAPI* xpthunkPfn_##name ) params;                           \
   XPTHUNK_CHECK_ARGBYTES( name, argbytes )                                    \
   /* the import slot's address (msvc/xpthunk_slots_<arch>.asm) */            \
   extern "C" xpthunkPfn_##name* const xpthunkSlotAddress_##name;              \
   extern "C" ret WINAPI xpthunkResolver_##name params;                        \
   extern "C" ret WINAPI xpthunkResolver_##name params {                       \
      xpthunkPfn_##name pReal =                                                \
         (xpthunkPfn_##name) (void*) xpthunkResolve( dll, #name );             \
      *xpthunkSlotAddress_##name = pReal ? pReal : xpthunkFallback_##name;     \
      return ( *xpthunkSlotAddress_##name ) args;                              \
   }                                                                           \
   static ret WINAPI xpthunkFallback_##name params
#else
#define XPTHUNK( dll, ret, name, argbytes, params, args )                      \
   static ret WINAPI xpthunkFallback_##name params;                            \
   static ret WINAPI xpthunkResolver_##name params;                            \
   typedef ret ( WINAPI* xpthunkPfn_##name ) params;                           \
   XPTHUNK_CHECK_ARGBYTES( name, argbytes )                                    \
   /* the import slot the module's code calls through */                       \
   xpthunkPfn_##name xpthunkSlot_##name                                        \
      __asm__( XPTHUNK_IMP_SYMBOL( name, argbytes ) ) = xpthunkResolver_##name;\
   /* the plain symbol (code that calls name directly, not through the slot) */\
   ret WINAPI xpthunkPlain_##name params                                       \
      __asm__( XPTHUNK_PLAIN_SYMBOL( name, argbytes ) );                       \
   ret WINAPI xpthunkPlain_##name params { return xpthunkSlot_##name args; }   \
   static ret WINAPI xpthunkResolver_##name params {                           \
      xpthunkPfn_##name pReal =                                                \
         (xpthunkPfn_##name) (void*) xpthunkResolve( dll, #name );             \
      xpthunkSlot_##name = pReal ? pReal : xpthunkFallback_##name;             \
      return xpthunkSlot_##name args;                                          \
   }                                                                           \
   static ret WINAPI xpthunkFallback_##name params
#endif

// msvcrt.dll's *_s functions (cdecl, some variadic): XP's msvcrt.dll has
// none of them; cowkit always uses its own (same results for valid
// arguments), so there is no resolver
#ifdef _WIN64
#define XPTHUNK_CRT_IMP_SYMBOL( name )   "__imp_" #name
#define XPTHUNK_CRT_PLAIN_SYMBOL( name ) #name
#else
#define XPTHUNK_CRT_IMP_SYMBOL( name )   "__imp__" #name
#define XPTHUNK_CRT_PLAIN_SYMBOL( name ) "_" #name
#endif

#endif
