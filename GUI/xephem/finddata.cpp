/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* finddata.cpp: 74, requested by Forrest Cowcat -- on Windows, let a double click on xephem.exe do as
 * run.cmd does.  Without TELHOME the data folder was the user file's ShareDir, which may be an older
 * version's.  So when TELHOME is not given, look for the data around xephem.exe and set it.  When
 * there is none, all is as before.  Both programs use it; apart from the X headers, as winopen.cpp.
 */
#if defined(_WIN32) || defined(XEPHEM_YOURS)
#include <stdlib.h>
#include <string>
#include <windows.h>

#include "finddata.h"

#ifdef _WIN32
/* s with / for \ in the characters getenv and fopen use, "" if it has others */
static std::string
narrow (std::wstring s)
{
	for (wchar_t &c : s)	/* before: in code page 936 half a character can look like a \ */
	    if (c == L'\\')
		c = L'/';
	BOOL lost = FALSE;
	int n = WideCharToMultiByte (CP_ACP, WC_NO_BEST_FIT_CHARS, s.c_str(), -1, NULL, 0, NULL, &lost);

	if (n <= 1 || lost)
	    return ("");
	std::string a (n, '\0');
	WideCharToMultiByte (CP_ACP, WC_NO_BEST_FIT_CHARS, s.c_str(), -1, &a[0], n, NULL, NULL);
	a.resize (n - 1);
	return (a);
}

#else
static std::string
narrow (std::wstring s)
{
	std::string a (s.size()*4 + 1, 0);
	int n = WideCharToMultiByte (CP_UTF8, 0, s.c_str(), -1, &a[0], (int)a.size(), NULL, NULL);
	a.resize (n > 0 ? n - 1 : 0);
	return (a);
}
#endif

void
xe_find_data ()
{
	/* the folder that has xephem\auxil, from xephem.exe's: a release (xephem\ or GUI\xephem\ beside
	 * the program, or a bin\ beside it), this tree's build\, Visual Studio's build\Release\ */
	static const wchar_t *const places[] = {L"", L"/GUI", L"/..", L"/../GUI", L"/../../GUI"};
	wchar_t exe[4096], full[4096];

	if (getenv ("TELHOME"))
	    return;
	DWORD n = GetModuleFileNameW (NULL, exe, 4096);
	if (n == 0 || n >= 4096)
	    return;
	std::wstring dir (exe, n);
	dir.resize (dir.find_last_of (L"\\/"));

	for (const wchar_t *p : places) {
	    n = GetFullPathNameW ((dir + p).c_str(), 4096, full, NULL);
	    if (n == 0 || n >= 4096)
		continue;
	    std::wstring d (full, n);
	    if (GetFileAttributesW ((d + L"/xephem/auxil/xephem_sites").c_str()) == INVALID_FILE_ATTRIBUTES)
		continue;
	    std::string a = narrow (d);
#ifdef _WIN32
	    if (a.empty()) {		/* a folder name this code page can not write: its 8.3 name */
		wchar_t brief[4096];
		n = GetShortPathNameW (full, brief, 4096);
		if (n > 0 && n < 4096)
		    a = narrow (brief);
	    }
#endif
	    if (a.empty())
		continue;
	    (void) setenv ("TELHOME", a.c_str(), 1);
	    return;
	}
}
#endif
