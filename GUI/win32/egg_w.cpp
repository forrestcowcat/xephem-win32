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
/* egg_w.cpp: Endless Sun for the Windows interface, see GUI/xephem/easteregg.cpp: endless_sun.mp3 in
 * ~/.xephem or auxil if there is one, else the album on Spotify (XEphem.EndlessSunURL; empty: no
 * entry).  57, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <string.h>
#include <sys/stat.h>

#include "../xephem/winopen.h"
#include "egg_w.h"
#include "host.h"
#include "xedata.h"

/* local mp3 path, or empty */
static std::string
egg_mp3 (void)
{
	struct stat st;

	for (const std::string &d : {std::string (xehost().privateDir()), std::string (getShareDir()) + "/auxil"}) {
	    std::string p = d + "/endless_sun.mp3";
	    if (stat (p.c_str(), &st) == 0 && (st.st_mode & S_IFMT) == S_IFREG)
		return (p);
	}
	return ("");
}

/* album link from resources, or "" when turned off */
static std::string
egg_url (void)
{
	std::string u = xehost().getRes ("EndlessSunURL", "https://open.spotify.com/album/2k1nGcNrsRBrnQp4Eu5ayr");

	return (u.compare (0, 8, "https://") || u.find_first_of ("'\"\\$`; &|<>") != std::string::npos ? "" : u);
}

bool
egg_available_w ()
{
	return (!egg_mp3().empty() || !egg_url().empty());
}

void
egg_play_w ()
{
	static const char pre[] = "https://open.spotify.com/";
	std::string mp3 = egg_mp3(), url = egg_url(), uri;

	if (!mp3.empty()) {
	    host_msg (0, "Endless Sun: playing %s", mp3.c_str());
	    if (xe_shell_open (mp3.c_str()) < 0)
		host_msg (1, "Endless Sun: Windows could not open %s", mp3.c_str());
	    return;
	}
	if (url.empty()) {
	    host_msg (1, "Endless Sun: no endless_sun.mp3 and no EndlessSunURL");
	    return;
	}
	/* "https://open.spotify.com/album/ID" -> "spotify:album:ID", for the client if there is one */
	if (!url.compare (0, sizeof(pre) - 1, pre)) {
	    uri = "spotify:" + url.substr (sizeof(pre) - 1);
	    uri = uri.substr (0, uri.find ('?'));
	    for (char &c : uri)
		c = c == '/' ? ':' : c;
	}
	host_msg (0, "Endless Sun: opening %s", url.c_str());
	if (!(!uri.empty() && xe_has_url_handler ("spotify") && xe_shell_open (uri.c_str()) == 0)
									&& xe_shell_open (url.c_str()) < 0)
	    host_msg (1, "Endless Sun: Windows could not open %s", url.c_str());
}
