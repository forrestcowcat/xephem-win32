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
/* netwin_w.cpp: Network setup (netmenu.cpp), 66, requested by Forrest Cowcat: how data/net reaches the
 * Internet: directly, through SOCKS or through a proxy, with a name and password for it.
 */
#include "w32.h"

#include <stdlib.h>
#include <string.h>

#include "net.h"
#include "host.h"
#include "dlg_w.h"
#include "setwins_w.h"

using namespace dlg;

namespace {

enum { NT_DIRECT = 100, NT_SOCKS, NT_PROXY, NT_AUTH, NT_SPORT, NT_SHOST, NT_PPORT, NT_PHOST, NT_NAME, NT_PW };

HWND win;

void
put (char *&to, const std::string &s)
{
	free (to);
	to = strdup (s.c_str());
}

/* net_setup: the window as the state says */
void
fill (void)
{
	const NetState &ns = net_state();

	set (win, NT_DIRECT, !ns.socks_on && !ns.proxy_on);
	set (win, NT_PROXY, ns.proxy_on != 0);
	if (ns.proxy_host)
	    vw_settext (GetDlgItem (win, NT_PHOST), ns.proxy_host);
	if (ns.proxy_port)
	    vw_settext (GetDlgItem (win, NT_PPORT), std::to_string (ns.proxy_port));
	set (win, NT_SOCKS, ns.socks_on != 0);
	if (ns.socks_host)
	    vw_settext (GetDlgItem (win, NT_SHOST), ns.socks_host);
	if (ns.socks_port)
	    vw_settext (GetDlgItem (win, NT_SPORT), ns.socks_port);
	set (win, NT_AUTH, ns.auth_on != 0);
	if (ns.auth_name)
	    vw_settext (GetDlgItem (win, NT_NAME), ns.auth_name);
}

/* net_save: the state as the window says; a proxy or SOCKS host that can not be reached goes off */
bool
apply (void)
{
	NetState &ns = net_state();
	bool ok = true;

	watch ([&] () {
	    char msg[1024];
	    int fd;
	    ns.proxy_on = isset (win, NT_PROXY);
	    put (ns.proxy_host, text (win, NT_PHOST));
	    ns.proxy_port = atoi (text (win, NT_PPORT).c_str());
	    if (ns.proxy_on) {
		if ((fd = mkconnection (ns.proxy_host, ns.proxy_port, msg)) < 0) {
		    host_msg (1, "%s", msg);
		    ns.proxy_on = 0;
		    fill();
		    ok = false;
		} else
		    (void) net_close (fd);
	    }
	    ns.socks_on = isset (win, NT_SOCKS);
	    put (ns.socks_host, text (win, NT_SHOST));
	    put (ns.socks_port, text (win, NT_SPORT));
	    if (ns.socks_on) {
		if ((fd = mkconnection (ns.socks_host, atoi (ns.socks_port), msg)) < 0) {
		    host_msg (1, "%s", msg);
		    ns.socks_on = 0;
		    fill();
		    ok = false;
		} else
		    (void) net_close (fd);
	    }
	    ns.auth_on = isset (win, NT_AUTH);
	    put (ns.auth_name, text (win, NT_NAME));
	    put (ns.auth_pw, text (win, NT_PW));		/* never in the resources */
	});
	return (ok);
}

LRESULT
message (HWND, UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED)
	    return (0);
	done = true;
	switch (LOWORD (w)) {
	case NT_DIRECT: case NT_SOCKS: case NT_PROXY:	/* tb_cb: one of these; Direct needs no name */
	    for (int id : {NT_DIRECT, NT_SOCKS, NT_PROXY})
		set (win, id, id == LOWORD (w));
	    if (LOWORD (w) == NT_DIRECT)
		set (win, NT_AUTH, false);
	    break;
	case IDOK:
	    if (apply())
		ShowWindow (win, SW_HIDE);
	    break;
	case IDCANCEL:
	    ShowWindow (win, SW_HIDE);
	    break;
	default:
	    done = false;
	}
	return (0);
}

/* net_create_form */
void
create (void)
{
	const int M = 14, RH = 28, LW = 110, PW = 60, W = 480;
	int y = M;

	win = vw_window (w32_main, "xephem Network setup", WS_POPUP | WS_CAPTION | WS_SYSMENU, W, 100, message);
	vw_control (win, L"STATIC", "Network setup:", LB, M, y, W - 2*M, 20, 0, NULL);
	y += 26;
	vw_control (win, L"BUTTON", "Direct connect", RB | WS_GROUP | WS_TABSTOP, M, y, 200, 22, NT_DIRECT,
	    "Use direct internet connection (no proxy or SOCKS)");
	y += RH;
	auto host = [&] (int id, const char *label, const char *tip, int port, const char *ptip, int hostid, const char *htip) {
	    vw_control (win, L"BUTTON", label, RB, M, y, LW, 22, id, tip);
	    vw_control (win, L"EDIT", "", ED | WS_GROUP, M + LW, y, PW, 22, port, ptip);
	    vw_control (win, L"EDIT", "", ED, M + LW + PW + 10, y, W - 2*M - LW - PW - 10, 22, hostid, htip);
	    y += RH;
	};
	host (NT_SOCKS, "via SOCKS", "Use SOCKS V4 to Internet", NT_SPORT, "SOCKS port number", NT_SHOST, "Name of SOCKS host");
	host (NT_PROXY, "via Proxy", "Reach the Internet through a proxy", NT_PPORT, "Proxy port number", NT_PHOST, "Name of Proxy host");
	vw_control (win, L"BUTTON", "Auth Name", CB | WS_GROUP, M, y, LW, 22, NT_AUTH, "Apply authentication name and password");
	vw_control (win, L"EDIT", "", ED, M + LW, y, 120, 22, NT_NAME, "Authentication name");
	vw_control (win, L"STATIC", "Password", LB, M + LW + 132, y, 66, 22, 0, NULL);
	vw_control (win, L"EDIT", "", ED | ES_PASSWORD, M + LW + 200, y, W - 2*M - LW - 200, 22, NT_PW, "Authentication password");
	y += RH + 4;
	vw_control (win, L"STATIC", "", SS_ETCHEDHORZ, M, y, W - 2*M, 2, 0, NULL);
	y += 12;
	vw_control (win, L"BUTTON", "Ok", PB | WS_GROUP, W/2 - 149, y, 90, 26, IDOK, "Install changes and close dialog");
	vw_control (win, L"BUTTON", "Close", PB, W/2 - 45, y, 90, 26, IDCANCEL, "Close this menu without doing anything");
	helpButton (win, W/2 + 59, y, 90, 26, "NetSetup");
	vw_fit (win, W, y + 26 + M);
	place (win, "NetSetup");

	/* the resources, and for SOCKS netscape's variables (defaultSOCKS) */
	static const struct { int id; const char *n; } tb[] = {{NT_DIRECT, "Direct"}, {NT_SOCKS, "SOCKS"}, {NT_PROXY, "Proxy"}, {NT_AUTH, "Auth"}},
	    tf[] = {{NT_SPORT, "SOCKSPort"}, {NT_SHOST, "SOCKSHost"}, {NT_PPORT, "ProxyPort"}, {NT_PHOST, "ProxyHost"}, {NT_NAME, "AuthName"}};
	for (const auto &t : tb)
	    set (win, t.id, vr_flag ({"NetSetup", t.n, "set"}));
	for (const auto &t : tf)
	    vw_settext (GetDlgItem (win, t.id), vr_res ({"NetSetup", t.n, "value"}));
	if (const char *s = getenv ("SOCKS_PORT"))
	    vw_settext (GetDlgItem (win, NT_SPORT), s);
	if (const char *s = getenv ("SOCKS_NS"))
	    vw_settext (GetDlgItem (win, NT_SHOST), s);
	for (const auto &t : tb)
	    keep ({"NetSetup", t.n, "set"}, win, t.id);
	for (const auto &t : tf)
	    keep ({"NetSetup", t.n, "value"}, win, t.id);
}

} // namespace

void
net_start ()
{
	create();
	(void) apply();
}

void
net_open ()
{
	if (!IsWindowVisible (win))
	    fill();
	raise (win);
}
