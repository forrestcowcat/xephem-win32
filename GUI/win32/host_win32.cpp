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
/* host_win32.cpp: what data/ asks of the user interface (data/host.h), answered by the
 * native Windows interface; GUI/xephem/host_motif.cpp is the Motif one.
 * 48, requested by Forrest Cowcat.  Messages go to the System log (a window, later) and, when
 * they are alerts, to a message box; settings are the X resources in resdb.cpp; sockets are
 * watched with WSAAsyncSelect on the main window.
 */

#include "w32.h"	/* first: see there */

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <map>
#include <string>

#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "datawins_w.h"
#include "dlg_w.h"
#include "favs_w.h"
#include "mainmodel.h"
#include "viewwin_w.h"

namespace {


struct Watch {
    int fd;
    HostFdFn fn;
    void *client;
};

class Win32Host : public Host
{
    public:
	void
	message (int alert, const char *text) override
	{
	    log_add (text);
	    fprintf (stderr, "%s\n", text);
	    if (alert && w32_main) {
		stop_hide();
		dlg::tell (NULL, L"xephem Alert", w32_wide (text), IDI_WARNING);	/* every window waits */
	    }
	    else if (w32_main)
		w32_status (text);
	}
	void splash (const char *) override {}
	void busy (int on) override { SetCursor (LoadCursor (NULL, on ? IDC_WAIT : IDC_ARROW)); }
	void progressBegin (void) override { w32_status ("Working..."); }
	void
	progress (int percent) override
	{
	    w32_progress (percent);	/* 63 */
	}
	void progressEnd (void) override { w32_progress (-1); }
	void cancelBegin (void) override { stop_open(); }
	void cancelEnd (void) override { stop_close(); }

	const char *getRes (const char *name, const char *def) override
	{
	    const char *v = w32_res().getApp (name);
	    return (v ? v : def);
	}
	void setRes (const char *name, const char *val) override { w32_res().setApp (name, val); }
	void registerRes (const char *, char *) override {}	/* the Save dialog's list: later */

	/* as saveres.cpp's getPrivateDir: XEphem.PrivateDir in ~/.xephemrc, else ~/.xephem */
	char *
	privateDir (void) override
	{
	    static std::string dir;

	    if (dir.empty()) {
		ResDB rc;
		const char *v = NULL;
		if (rc.loadFile (expand_home ("~/.xephemrc"), 1) == 0)
		    v = rc.get ({"XEphem", "PrivateDir"}, {"XEphem", "PrivateDir"});
		dir = expand_home (v ? v : "~/.xephem");
		struct stat st;
		if (stat (dir.c_str(), &st) < 0)
		    CreateDirectoryW (w32_wide (dir.c_str()).c_str(), NULL);
	    }
	    return (&dir[0]);
	}

	long
	watchFd (int fd, HostFdFn fn, void *client) override
	{
	    if (!w32_main || WSAAsyncSelect ((SOCKET)fd, w32_main, WM_XE_SOCKET,
					FD_READ | FD_CLOSE | FD_ACCEPT) == SOCKET_ERROR)
		return (0);
	    watches[++lastid] = Watch {fd, fn, client};
	    return (lastid);
	}

	void
	unwatchFd (long id) override
	{
	    auto it = watches.find (id);

	    if (it == watches.end())
		return;
	    WSAAsyncSelect ((SOCKET)it->second.fd, w32_main, 0, 0);
	    watches.erase (it);
	}

	/* a socket is ready: as Xt's input callback, copy first (the callee may unwatch) */
	void
	ready (WPARAM sock)
	{
	    for (auto &kv : watches)
		if ((WPARAM)kv.second.fd == sock) {
		    Watch w = kv.second;
		    w.fn (w.client);
		    return;
		}
	}

	int cancelled (void) override { return (stop_pressed()); }

	Now *now (void) override { return (&mainmodel().now); }
	int wantAltNames (void) override { return (files_altnames()); }
	int wantFavSingle (void) override { return (files_load1()); }
	/* 54: the Favorites first, as broadcast.cpp's all_newdb: the views ask for them */
	void
	objectsChanged (int appended) override
	{
	    fav_newdb();
	    ViewWin::allNewdb (appended);
	}
	void catalogsChanged (void) override { files_catalogs(); }
	void
	favAdd (Obj *op) override
	{
	    fav_add (op);			/* fav_changed tells the windows */
	}
	int favLoaded (void) override { return (fav_get_loaded (NULL)); }
	Obj *favScan (int *np, int typemask) override { return (fav_scan (np, typemask)); }

    private:
	std::map<long, Watch> watches;
	long lastid = 0;
};

Win32Host wh;

} // namespace

/* libip's FITS reader tells its progress meter directly (Motif: progress.cpp, which ignores it while the
 * meter is not up, and here nobody puts it up for that).  72: so do we: it never comes to 100 */
extern void pm_set (int percent);
void
pm_set (int)
{
}

void
host_win32_install (void)
{
	time_fromsys (&mainmodel().now);
	host_install (&wh);
	fav_changed = [] () {			/* broadcast.cpp's all_newfavs */
	    ViewWin::allNewfavs();
	    wh.objectsChanged (0);
	};
}

void
host_win32_socket (WPARAM sock, LPARAM)
{
	wh.ready (sock);
}

Now *
w32_now (void)
{
	return (&mainmodel().now);
}
