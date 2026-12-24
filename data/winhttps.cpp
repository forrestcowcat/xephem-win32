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
/* winhttps.cpp: HTTPS on Windows without OpenSSL, through the system's own WinHTTP.
 * [patched] 62, requested by Forrest Cowcat: httpsGET (net.cpp) used to refuse in a build without
 * OpenSSL, and so did the DSS images, the .edb downloads and the weather map.  The request and the
 * reply's header are done in the caller's time, as before; the body is passed on by a thread
 * through a loopback socket, so whoever reads it (net.h's ssl_*, select) sees a plain socket: the
 * same bytes as from the server, header lines first.  Unlike OpenSSL's side of net.cpp the server's
 * certificate is checked, by Windows.
 */
#include "net.h"

#if defined(_WIN32) && defined(XEPHEM_NO_SSL)

#include <winhttp.h>	/* (on what winsock2.h, in net.h, brings) */

#include <stdio.h>
#include <string.h>
#include <string>

#include "host.h"

#ifdef _MSC_VER
#pragma comment(lib, "winhttp")
#endif

namespace {

struct Job {
    HINTERNET session = NULL, connection = NULL, request = NULL;
    SOCKET out = INVALID_SOCKET;
    std::string head;

    ~Job ()
    {
	for (HINTERNET h : {request, connection, session})
	    if (h)
		WinHttpCloseHandle (h);
	if (out != INVALID_SOCKET)
	    closesocket (out);
    }
};

std::wstring
wide (const std::string &s)
{
	return (std::wstring (s.begin(), s.end()));	/* host names, header lines: ASCII */
}

/* two connected sockets on this machine: [0] is read by the program, [1] written by the thread */
bool
socketPair (SOCKET s[2])
{
	sockaddr_in a, peer, me;
	int l = sizeof(a), pl = sizeof(peer), ml = sizeof(me);
	SOCKET lis = socket (AF_INET, SOCK_STREAM, 0);

	s[0] = s[1] = INVALID_SOCKET;
	memset (&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl (INADDR_LOOPBACK);
	bool ok = lis != INVALID_SOCKET && bind (lis, (sockaddr *)&a, sizeof(a)) == 0 && listen (lis, 1) == 0
	    && getsockname (lis, (sockaddr *)&a, &l) == 0 && (s[0] = socket (AF_INET, SOCK_STREAM, 0)) != INVALID_SOCKET
	    && connect (s[0], (sockaddr *)&a, sizeof(a)) == 0
	    && (s[1] = accept (lis, (sockaddr *)&peer, &pl)) != INVALID_SOCKET
	    /* it is ours, not another program's that was quicker */
	    && getsockname (s[0], (sockaddr *)&me, &ml) == 0 && me.sin_port == peer.sin_port;
	if (lis != INVALID_SOCKET)
	    closesocket (lis);
	if (!ok)
	    for (int i = 0; i < 2; i++)
		if (s[i] != INVALID_SOCKET)
		    closesocket (s[i]);
	return (ok);
}

bool
put (SOCKET s, const char *p, size_t n)
{
	while (n > 0) {
	    int w = send (s, p, (int)(n < 65536 ? n : 65536), 0);
	    if (w <= 0)
		return (false);		/* the reader has closed: cancelled */
	    p += w;
	    n -= (size_t)w;
	}
	return (true);
}

DWORD WINAPI
pump (void *arg)
{
	Job *j = (Job *)arg;
	static const DWORD N = 32768;
	char *buf = new char[N];
	DWORD n;

	if (put (j->out, j->head.data(), j->head.size()))
	    while (WinHttpReadData (j->request, buf, N, &n) && n > 0 && put (j->out, buf, n))
		continue;
	shutdown (j->out, SD_SEND);
	delete[] buf;
	delete j;
	return (0);
}

const char *
why (DWORD e)
{
	switch (e) {
	case ERROR_WINHTTP_NAME_NOT_RESOLVED:	return ("host name not found");
	case ERROR_WINHTTP_CANNOT_CONNECT:	return ("can not connect");
	case ERROR_WINHTTP_TIMEOUT:		return ("timed out");
	case ERROR_WINHTTP_CONNECTION_ERROR:	return ("connection lost");
	case ERROR_WINHTTP_SECURE_FAILURE:	return ("the server's certificate is not valid");
	default:				return ("https error");
	}
}

} // namespace

/* httpsGET's work: 0, with a socket in *fdp to read the whole reply from, or -1 and msg */
int
winhttps_get (const char *host, const char *cmd, char msg[], int *fdp)
{
	const NetState &ns = net_state();
	const std::string c = cmd;
	size_t e = c.find ("\r\n"), sp = c.find (' '), sp2 = c.find (' ', sp + 1);
	Job *j;

	if (sp == std::string::npos) {
	    (void) sprintf (msg, "%s: bad request", host);
	    return (-1);
	}
	std::string verb = c.substr (0, sp), path = c.substr (sp + 1, (sp2 < e ? sp2 : e) - sp - 1), agent = "xephem", more;
	/* the other lines; Host and Connection are WinHTTP's */
	while (e != std::string::npos) {
	    size_t s = e + 2;
	    e = c.find ("\r\n", s);
	    std::string l = c.substr (s, e == std::string::npos ? e : e - s);
	    if (_strnicmp (l.c_str(), "User-Agent:", 11) == 0) {
		size_t v = l.find_first_not_of (' ', 11);
		if (v != std::string::npos)
		    agent = l.substr (v);
	    } else if (!l.empty() && _strnicmp (l.c_str(), "Host:", 5) && _strnicmp (l.c_str(), "Connection:", 11))
		more += l + "\r\n";
	}

	if (ns.socks_on) {
	    (void) sprintf (msg, "%s: https does not go through SOCKS in this build; use a proxy or a direct connection", host);
	    return (-1);
	}
	j = new Job;
	std::wstring proxy;
	if (ns.proxy_on && ns.proxy_host)
	    proxy = wide (std::string (ns.proxy_host) + ":" + std::to_string (ns.proxy_port));
	host_msg (0, "https: %s", cmd);
	bool ok = (j->session = WinHttpOpen (wide (agent).c_str(), proxy.empty() ? WINHTTP_ACCESS_TYPE_DEFAULT_PROXY :
		    WINHTTP_ACCESS_TYPE_NAMED_PROXY, proxy.empty() ? WINHTTP_NO_PROXY_NAME : proxy.c_str(),
		    WINHTTP_NO_PROXY_BYPASS, 0)) != NULL
	    && WinHttpSetTimeouts (j->session, 30000, 30000, 30000, 60000)
	    && (j->connection = WinHttpConnect (j->session, wide (host).c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0)) != NULL
	    && (j->request = WinHttpOpenRequest (j->connection, wide (verb).c_str(), wide (path).c_str(), NULL,
		    WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_ESCAPE_DISABLE)) != NULL;
	if (ok && !proxy.empty() && ns.auth_on) {
	    std::wstring n = wide (ns.auth_name ? ns.auth_name : ""), p = wide (ns.auth_pw ? ns.auth_pw : "");
	    WinHttpSetCredentials (j->request, WINHTTP_AUTH_TARGET_PROXY, WINHTTP_AUTH_SCHEME_BASIC, n.c_str(), p.c_str(), NULL);
	}
	std::wstring h = wide (more);
	ok = ok && WinHttpSendRequest (j->request, h.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : h.c_str(), (DWORD)-1,
		    WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
	    && WinHttpReceiveResponse (j->request, NULL);
	if (!ok) {
	    DWORD err = GetLastError();
	    (void) sprintf (msg, "%s: %s (%lu)", host, why (err), (unsigned long)err);
	    delete j;
	    return (-1);
	}

	/* the header as it came, down to its empty line */
	DWORD n = 0;
	WinHttpQueryHeaders (j->request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, NULL, &n, WINHTTP_NO_HEADER_INDEX);
	std::wstring raw (n/sizeof(wchar_t) + 1, L'\0');
	if (n && WinHttpQueryHeaders (j->request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, &raw[0], &n,
									WINHTTP_NO_HEADER_INDEX))
	    for (size_t i = 0; i < n/sizeof(wchar_t) && raw[i]; i++)
		j->head += raw[i] < 256 ? (char)raw[i] : '?';
	while (j->head.size() >= 2 && j->head.compare (j->head.size() - 2, 2, "\r\n") == 0)
	    j->head.erase (j->head.size() - 2);
	j->head += "\r\n\r\n";

	SOCKET s[2];
	WSADATA wsa;
	(void) WSAStartup (MAKEWORD (2, 2), &wsa);
	if (!socketPair (s)) {
	    (void) sprintf (msg, "%s: no local socket (%d)", host, WSAGetLastError());
	    delete j;
	    return (-1);
	}
	j->out = s[1];
	HANDLE t = CreateThread (NULL, 0, pump, j, 0, NULL);
	if (!t) {
	    (void) sprintf (msg, "%s: no thread", host);
	    closesocket (s[0]);
	    delete j;
	    return (-1);
	}
	CloseHandle (t);
	*fdp = (int)s[0];
	return (0);
}

#endif /* _WIN32 && XEPHEM_NO_SSL */
