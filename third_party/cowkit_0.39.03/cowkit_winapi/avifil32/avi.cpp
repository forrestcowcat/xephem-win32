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
// Video for Windows: NOT PORTED YET (CowKit 0.38.09)
#include "../core/state.h"
#include <vfw.h>
static HRESULT no() {
    yours::missing("AVI files (Video for Windows)");
    return HRESULT(0x80044065u); // AVIERR_UNSUPPORTED
}
void AVIFileInit() {}
void AVIFileExit() {}
HRESULT AVIFileOpenW(PAVIFILE *, LPCWSTR, UINT, CLSID *) { return no(); }
ULONG AVIFileRelease(PAVIFILE) { return 0; }
HRESULT AVIFileCreateStreamW(PAVIFILE, PAVISTREAM *, AVISTREAMINFOW *) { return no(); }
ULONG AVIStreamRelease(PAVISTREAM) { return 0; }
HRESULT AVIStreamSetFormat(PAVISTREAM, LONG, LPVOID, LONG) { return no(); }
HRESULT AVIStreamWrite(PAVISTREAM, LONG, LONG, LPVOID, LONG, DWORD, LONG *, LONG *) { return no(); }
HRESULT AVIMakeCompressedStream(PAVISTREAM *, PAVISTREAM, AVICOMPRESSOPTIONS *, CLSID *) { return no(); }
BOOL ICCompressorChoose(HWND, UINT, LPVOID, LPVOID, COMPVARS *, LPSTR) {
    no();
    return FALSE;
}
void ICCompressorFree(COMPVARS *) {}
