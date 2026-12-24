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
// xpthunk_avrt.cpp (CowKit 0.37.35.01, requested by Forrest Cowcat) -- avrt.dll, the Multimedia
// Class Scheduler Service's client (MMCSS, Vista).  XP has no avrt.dll.  A static Qt 6.12
// Multimedia imports two of its functions: its WASAPI audio thread asks MMCSS for the "Pro
// Audio" / "Audio" task (qwindowsaudioutils.cpp), found in mmxptest's import table (2026-12-22).
// On XP there is no MMCSS: AvSetMmThreadCharacteristicsA returns NULL with ERROR_NOT_SUPPORTED
// and AvSetMmThreadPriority FALSE with ERROR_INVALID_HANDLE; Qt prints its warning and carries
// on at normal priority.  (On XP Qt's WASAPI code is not reached anyway: there is no WASAPI;
// not_cowkit's waveOut backend is used there.)  On Vista and later Windows' own functions are
// used, as always.  Plain types (LPCSTR, LPDWORD, HANDLE, LONG): avrt.h is not needed.

#include "xpthunk.h"

static const wchar_t szAvrt[] = L"avrt.dll";

XPTHUNK( szAvrt, HANDLE, AvSetMmThreadCharacteristicsA, 8,
         ( LPCSTR TaskName, LPDWORD TaskIndex ), ( TaskName, TaskIndex ) ) {
   (void) TaskName;
   (void) TaskIndex;
   SetLastError( ERROR_NOT_SUPPORTED );
   return NULL;
}

// the priority is an AVRT_PRIORITY (an enum: 4 bytes)
XPTHUNK( szAvrt, BOOL, AvSetMmThreadPriority, 8,
         ( HANDLE AvrtHandle, LONG Priority ), ( AvrtHandle, Priority ) ) {
   (void) AvrtHandle;
   (void) Priority;
   SetLastError( ERROR_INVALID_HANDLE );
   return FALSE;
}
