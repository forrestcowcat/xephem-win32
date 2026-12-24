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
/* net_test.cpp: data/net.cpp with no GUI linked at all, against small servers on 127.0.0.1:
 * HTTP through a proxy with and without Auth, SOCKS 4 (accepted and refused), and a direct
 * connection to a closed port.  Prints "NET_TEST RESULT: PASS".  Requested by Forrest Cowcat (09).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "net.h"
#include "host.h"

static int bad;
#define CHECK(x) do { if (!(x)) { printf ("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)

/* a listening socket on 127.0.0.1, any free port */
static int
listener (int *port)
{
	struct sockaddr_in a;
	socklen_t l = sizeof(a);
	int s = socket (AF_INET, SOCK_STREAM, 0);

	memset (&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl (INADDR_LOOPBACK);
	if (s < 0 || bind (s, (struct sockaddr *)&a, sizeof(a)) < 0 || listen (s, 1) < 0)
	    return (-1);
	getsockname (s, (struct sockaddr *)&a, &l);
	*port = ntohs (a.sin_port);
	return (s);
}

static void
readn (int fd, char *buf, int n)
{
	int got = 0, r;

	while (got < n && (r = read (fd, buf + got, n - got)) > 0)
	    got += r;
}

/* a proxy: reads one request up to the empty line, answers, closes */
static void
proxy_serve (int ls, std::string *req)
{
	int c = accept (ls, NULL, NULL);
	char ch;
	const char reply[] = "HTTP/1.0 200 OK\r\nX: 1\r\n\r\nline1\r\nline2\n";

	while (read (c, &ch, 1) == 1) {
	    *req += ch;
	    if (req->size() >= 4 && req->compare (req->size() - 4, 4, "\r\n\r\n") == 0)
		break;
	}
	std::ignore = write (c, reply, sizeof(reply) - 1);
	close (c);
}

static void
setstr (char **pp, const char *s)
{
	free (*pp);
	*pp = s ? strdup (s) : NULL;
}

static void
http_through_proxy (int auth)
{
	NetState &ns = net_state();
	char msg[1024] = "", line[256];
	char cmd[] = "GET http://example.org/x HTTP/1.0\r\nUser-Agent: t\r\n\r\n";
	std::string req, want = "GET http://example.org/x HTTP/1.0\r\nUser-Agent: t\r\n";
	int port, ls = listener (&port), fd;

	CHECK (ls >= 0);
	std::thread t (proxy_serve, ls, &req);
	memset (&ns, 0, sizeof(ns));
	ns.proxy_on = 1;
	setstr (&ns.proxy_host, "127.0.0.1");
	ns.proxy_port = port;
	ns.auth_on = auth;
	setstr (&ns.auth_name, "cow");
	setstr (&ns.auth_pw, "cat:9");

	fd = httpGET ((char *)"example.org", cmd, msg);
	CHECK (fd >= 0);
	const char *lines[] = {"HTTP/1.0 200 OK\n", "X: 1\n", "\n", "line1\n", "line2\n"};
	for (const char *l : lines) {
	    int n = recvlineb (fd, line, sizeof(line));
	    CHECK (n == (int)strlen (l) && strcmp (line, l) == 0);
	}
	CHECK (recvlineb (fd, line, sizeof(line)) == 0);
	close (fd);
	t.join();
	close (ls);

	if (auth)
	    want += "Proxy-Authorization: Basic Y293OmNhdDo5\r\n";	/* base64 of cow:cat:9 */
	want += "\r\n";
	CHECK (req == want);
	if (req != want)
	    printf ("  request was:\n%s", req.c_str());
	printf ("  proxy, auth %s: %s\n", auth ? "on" : "off", req == want ? "ok" : "BAD");
}

/* a SOCKS 4 server: checks the request, answers cd, then (if 90) reads 2 bytes */
static void
socks_serve (int ls, int cd, int dport, std::string *got)
{
	int c = accept (ls, NULL, NULL);
	unsigned char p[8];
	char user[7], two[3] = "";

	readn (c, (char *)p, 8);
	readn (c, user, 7);
	*got = (p[0] == 4 && p[1] == 1 && ((p[2] << 8) | p[3]) == dport
		&& p[4] == 127 && p[5] == 0 && p[6] == 0 && p[7] == 1
		&& memcmp (user, "xephem", 7) == 0) ? "req ok" : "req BAD";
	memset (p, 0, 8);
	p[1] = (unsigned char)cd;
	std::ignore = write (c, p, 8);
	if (cd == 90) {
	    readn (c, two, 2);
	    *got += std::string (" ") + two;
	}
	close (c);
}

static void
socks (int cd)
{
	NetState &ns = net_state();
	char msg[1024] = "", port_s[16];
	std::string got;
	int port, ls = listener (&port), fd;

	CHECK (ls >= 0);
	std::thread t (socks_serve, ls, cd, 4321, &got);
	memset (&ns, 0, sizeof(ns));
	ns.socks_on = 1;
	setstr (&ns.socks_host, "127.0.0.1");
	snprintf (port_s, sizeof(port_s), "%d", port);
	setstr (&ns.socks_port, port_s);

	fd = mkconnection ("127.0.0.1", 4321, msg);
	if (cd == 90) {
	    CHECK (fd >= 0);
	    CHECK (fd >= 0 && sendbytes (fd, (unsigned char *)"hi", 2) == 0);
	} else {
	    CHECK (fd < 0);
	    CHECK (strcmp (msg, "SOCKS: Request rejected or failed") == 0);
	}
	t.join();
	if (fd >= 0)
	    close (fd);
	close (ls);
	CHECK (got == (cd == 90 ? "req ok hi" : "req ok"));
	printf ("  SOCKS 4, answer %d: %s%s%s\n", cd, got.c_str(), fd < 0 ? ", refused: " : "", fd < 0 ? msg : "");
}

static void
closed_port()
{
	NetState &ns = net_state();
	char msg[1024] = "";
	int port, ls = listener (&port), fd;

	close (ls);	/* nobody listens there now */
	memset (&ns, 0, sizeof(ns));
	fd = mkconnection ("127.0.0.1", port, msg);
	CHECK (fd < 0);
	CHECK (strncmp (msg, "127.0.0.1: ", 11) == 0);
	printf ("  direct to a closed port: %s\n", msg);
}

int
main()
{
	http_through_proxy (1);
	http_through_proxy (0);
	socks (90);
	socks (91);
	closed_port();
	printf ("NET_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
