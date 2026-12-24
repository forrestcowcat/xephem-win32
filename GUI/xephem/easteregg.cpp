/* Easter egg, not in the original XEphem: right-click the Sun in Sky View
 * and pick "Play Endless Sun" to hear Forrest Cowcat's track.
 *
 * Order of preference:
 *   1. a local endless_sun.mp3 in the private dir (~/.xephem) or in
 *      <ShareDir>/auxil, played by the first player found;
 *   2. the album on Spotify: the Spotify app if it is installed (the
 *      spotify: link is registered), else the web player in the browser.
 * Under WSL both go through Windows (cmd.exe / powershell.exe), so sound and
 * the Spotify app work without any Linux audio setup.
 *
 * Resources:
 *   XEphem.EndlessSunURL   album link; set it empty to hide the menu entry,
 *                          which makes the popup identical to the original.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>

#include <X11/Xlib.h>
#include <Xm/Xm.h>

#include "xephem.h"
#include "winopen.h"

static const char egg_defurl[] =
    "https://open.spotify.com/album/2k1nGcNrsRBrnQp4Eu5ayr";

/* local mp3 path, or NULL. */
static const char *
egg_mp3 (void)
{
	static char path[1024];
	const char *dirs[2] = {getPrivateDir(), NULL};
	char aux[1024];
	struct stat st;
	int i;

	snprintf (aux, sizeof(aux), "%s/auxil", getShareDir());
	dirs[1] = aux;
	for (i = 0; i < 2; i++) {
	    snprintf (path, sizeof(path), "%s/endless_sun.mp3", dirs[i]);
	    if (!strchr (path, '\'') && stat (path, &st) == 0
						    && S_ISREG(st.st_mode))
		return path;
	}
	return NULL;
}

/* album link from resources, or "" when turned off. */
static const char *
egg_url (void)
{
	const char *u = getXRes ("EndlessSunURL", egg_defurl);

	/* refuse anything that could break out of the shell quoting below */
	if (!u || strncmp (u, "https://", 8) || strpbrk (u, "'\"\\$`; &|<>"))
	    return "";
	return u;
}

/* whether the Sky View popup should offer the entry */
int
egg_available (void)
{
	return egg_mp3() != NULL || egg_url()[0] != '\0';
}

/* "https://open.spotify.com/album/ID" -> "spotify:album:ID", else "" */
static void
egg_uri (const char *url, char *uri, int n)
{
	static const char pre[] = "https://open.spotify.com/";
	int l = (int)strlen (pre), i;

	uri[0] = '\0';
	if (strncmp (url, pre, l) || (int)strlen (url) + 9 >= n)
	    return;
	strcpy (uri, "spotify:");
	strcat (uri, url + l);
	for (i = 8; uri[i] && uri[i] != '?'; i++)
	    if (uri[i] == '/')
		uri[i] = ':';
	uri[i] = '\0';
}

void
egg_play (void)
{
	const char *mp3 = egg_mp3();
	const char *url = egg_url();
	char uri[256];
	int pid, i;

	egg_uri (url, uri, sizeof(uri));

	/* one sh script; $1 = mp3 or "", $2 = https link, $3 = spotify: uri */
	static const char script[] =
	    "wsl=; grep -qi microsoft /proc/version 2>/dev/null && wsl=1\n"
	    "if [ -n \"$1\" ]; then\n"
	    "  if [ -n \"$wsl\" ]; then\n"
	    "    cmd.exe /c start \"\" \"$(wslpath -w \"$1\")\" && exit 0\n"
	    "  fi\n"
	    "  for p in 'mpv --no-video' 'ffplay -nodisp -autoexit -loglevel quiet'"
	    " mpg123 cvlc xdg-open; do\n"
	    "    command -v ${p%% *} >/dev/null 2>&1 && exec $p \"$1\"\n"
	    "  done\n"
	    "fi\n"
	    "[ -n \"$2\" ] || exit 1\n"
	    "if [ -n \"$wsl\" ]; then\n"
	    "  exec powershell.exe -NoProfile -Command \"if ('$3' -and (Test-Path"
	    " 'Registry::HKEY_CLASSES_ROOT\\spotify')) { Start-Process '$3' }"
	    " else { Start-Process '$2' }\"\n"
	    "fi\n"
	    "[ -n \"$3\" ] && xdg-open \"$3\" 2>/dev/null && exit 0\n"
	    "exec xdg-open \"$2\"\n";

	if (!mp3 && !url[0]) {
	    xe_msg (1, "Endless Sun: no endless_sun.mp3 and no EndlessSunURL");
	    return;
	}
	if (mp3)
	    xe_msg (0, "Endless Sun: playing %s", mp3);
	else
	    xe_msg (0, "Endless Sun: opening %s", url);

#ifdef _WIN32
	/* [patched] 10: Windows opens it with its own program; the sh script above is for Unix / WSL */
	if (mp3) {
	    if (xe_shell_open (mp3) < 0)
		xe_msg (1, "Endless Sun: Windows could not open %s", mp3);
	} else if (!(uri[0] && xe_has_url_handler ("spotify") && xe_shell_open (uri) == 0)
						    && xe_shell_open (url) < 0) {
	    xe_msg (1, "Endless Sun: Windows could not open %s", url);
	}
	return;
#endif

	/* launch in background; main reaps children via SIGCHLD */
	pid = fork();
	if (pid < 0) {
	    xe_msg (1, "fork: %s", syserrstr());
	    return;
	}
	if (pid == 0) {
	    for (i = 3; i < 100; i++)
		close (i);
	    execl ("/bin/sh", "sh", "-c", script, "endless_sun",
				mp3 ? mp3 : "", url, uri, (char *)NULL);
	    _exit(1);
	}
}
