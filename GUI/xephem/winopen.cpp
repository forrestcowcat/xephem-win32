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
/* winopen.cpp: [patched] 10, requested by Forrest Cowcat -- on Windows, open a file or a link with
 * the program Windows has for it (the help pages in the browser, endless_sun.mp3 in the player,
 * a spotify: link in Spotify).  Kept apart from the X headers: windows.h and Xlib share names.
 * On other systems the callers fork a shell as before and this file is empty.
 */
#if defined(_WIN32) || defined(XEPHEM_YOURS)	/* the Win32 interface on Linux: CowKit's cowkit_winapi */
#undef NOGDI	/* [patched] 11: the build sets NOGDI for astro.h's FIXED; this file has no astro.h */
#include <string.h>
#include <string>
#include <windows.h>
#include <shellapi.h>

#include "winopen.h"

int
xe_shell_open (const char *what)
{
	std::string w = what ? what : "";

#ifndef _WIN32
	std::wstring u (w.size() + 1, 0);
	MultiByteToWideChar (CP_UTF8, 0, w.c_str(), -1, &u[0], (int)u.size());
	return ((INT_PTR)ShellExecuteW (NULL, L"open", u.c_str(), NULL, NULL, SW_SHOWNORMAL) > 32 ? 0 : -1);
#else
	/* a file path (not a link): Windows' own separators */
	if (w.find ("://") == std::string::npos && w.compare (0, 8, "spotify:") != 0)
	    for (char &c : w)
		if (c == '/')
		    c = '\\';
	HINSTANCE h = ShellExecuteA (NULL, "open", w.c_str(), NULL, NULL, SW_SHOWNORMAL);
	return ((INT_PTR)h > 32 ? 0 : -1);
#endif
}

int
xe_has_url_handler (const char *scheme)
{
#ifndef _WIN32
	(void) scheme;		/* no registry: the https page does as well */
	return (0);
#else
	HKEY k;

	if (RegOpenKeyExA (HKEY_CLASSES_ROOT, scheme, 0, KEY_READ, &k) != ERROR_SUCCESS)
	    return (0);
	RegCloseKey (k);
	return (1);
#endif
}
#endif
