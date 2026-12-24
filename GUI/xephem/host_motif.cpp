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
/* host_motif.cpp: answers the data layer's requests with the Motif interface.
 * This is the only file that knows both sides. Another GUI writes its own.
 * Requested by Forrest Cowcat.
 */
#include <stdio.h>
#include <map>

#include <Xm/Xm.h>

#include "xephem.h"
#include "host.h"

namespace {

struct Watch {
    HostFdFn fn;
    void *client;
    XtInputId id;
};

/* Xt hands us its own three arguments; pass on only what data/ asked for.
 * copy first: the callee may unwatch, which deletes wp.
 */
void
watch_cb (XtPointer client, int *, XtInputId *)
{
	Watch w = *(Watch *)client;

	w.fn (w.client);
}

class MotifHost : public Host
{
    public:
	void message (int alert, const char *text) override { xe_msg (alert, "%s", text); }
	void splash (const char *text) override { splashMsg ("%s", text); }
	void busy (int on) override { watch_cursor (on); }
	void progressBegin (void) override { pm_up(); }
	void progress (int percent) override { pm_set (percent); }
	void progressEnd (void) override { pm_down(); }
	void cancelBegin (void) override { stopd_up(); }
	void cancelEnd (void) override { stopd_down(); }

	const char *getRes (const char *name, const char *def) override { return (getXRes (name, def)); }
	void setRes (const char *name, const char *val) override { setXRes (name, val); }
	void registerRes (const char *name, char *category) override { sr_reg (NULL, name, category, 1); }
	char *privateDir (void) override { return (getPrivateDir()); }

	long
	watchFd (int fd, HostFdFn fn, void *client) override
	{
	    Watch *wp = new Watch {fn, client, 0};

	    wp->id = XtAppAddInput (xe_app, fd, (XtPointer)(intptr_t)XtInputReadMask, watch_cb, wp);
	    watches[++lastid] = wp;
	    return (lastid);
	}

	void
	unwatchFd (long id) override
	{
	    auto it = watches.find (id);

	    if (it == watches.end())
		return;
	    XtRemoveInput (it->second->id);
	    delete it->second;
	    watches.erase (it);
	}

	int cancelled (void) override { return (stopd_check()); }

	Now *now (void) override { return (mm_get_now()); }
	int wantAltNames (void) override { return (db_chkAltNames()); }
	int wantFavSingle (void) override { return (db_load1()); }
	void objectsChanged (int appended) override { all_newdb (appended); }

	void
	catalogsChanged (void) override
	{
	    int n;
	    DBCat *cats = db_getcats (&n);

	    db_newcatmenu (cats, n);
	}

	void favAdd (Obj *op) override { fav_add (op); }
	int favLoaded (void) override { return (fav_get_loaded (NULL)); }
	Obj *favScan (int *np, int typemask) override { return (fav_scan (np, typemask)); }

    private:
	std::map<long, Watch *> watches;
	long lastid = 0;
};

} // namespace

void
host_motif_install()
{
	static MotifHost mh;

	host_install (&mh);
}
