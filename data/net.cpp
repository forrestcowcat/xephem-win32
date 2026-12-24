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
/* net.cpp: the network -- HTTP, HTTPS, proxy, SOCKS 4, timeouts the user can cancel.
 * Taken out of GUI/xephem/netmenu.cpp, which keeps only the Network setup dialog;
 * the settings it saves live here (net_state). Requested by Forrest Cowcat.
 */

#include <tuple>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "net.h"
#include "xedata.h"
#include "host.h"
#include "patchlevel.h"

#define	TOUT	180		/* max secs to wait for socket data.
				 * default http timeout is 3 minutes.
				 */

static int tout (int maxt, int fd, int w);
static const char *herr (const char *errmsg);
static int connect_to (int sockfd, struct sockaddr *serv_addr, int addrlen);
#ifdef _WIN32
static void wsa_start (void);	/* [patched] 11: declared before mkconnection uses it (MSVC C3861) */
#endif

static NetState ns;		/* the settings saved by the Network setup dialog */

/* buffer for recvlineb() */
static char rb_linebuf[512];	/* [next .. bad-1] are good */
static int rb_next;		/* index of next good char */
static int rb_unk;		/* index of first unknown char */

#ifndef XEPHEM_NO_SSL
static const SSL_METHOD *ssl_method;	/* global ssl dispatch structure for creating a ssl context */
static SSL_CTX *ssl_ctx;		/* global ssl context structure for creating ssl connections */
#endif

NetState &
net_state()
{
	return (ns);
}

/* initalize the OpenSSL library.
 * return -1 and with excuse in msg[], else 0 if ok.
 * N.B. is called implicit in httpsGET.
 */
int
init_ssl(char msg[])
{
#ifdef XEPHEM_NO_SSL
	/* [patched] 10: built without OpenSSL */
	(void) sprintf (msg, "https: this XEphem was built without OpenSSL");
	return (-1);
#else
	if (!ssl_ctx) {
#if OPENSSL_VERSION_NUMBER < 0x10100000L
	    if (SSL_library_init() < 0) {
#else
	    if (!OPENSSL_init_ssl (0, NULL)) {
#endif
		(void) sprintf (msg, "Could not initialize the OpenSSL library!");
		return (-1);
	    }
#if OPENSSL_VERSION_NUMBER < 0x10100000L
	    ssl_method = SSLv23_client_method();
#else
	    ssl_method = TLS_client_method();
#endif
	    ssl_ctx = SSL_CTX_new (ssl_method);
	    SSL_CTX_set_options (ssl_ctx, SSL_OP_NO_SSLv2);
	}
	return (0);
#endif
}


/* Base64 stuff lifted from downloader */

static void
three_to_four(unsigned char * what, unsigned char * where)
{
	static char Table64[64] = {
	    'A','B','C','D','E','F','G','H',
	    'I','J','K','L','M','N','O','P',
	    'Q','R','S','T','U','V','W','X',
	    'Y','Z','a','b','c','d','e','f',
	    'g','h','i','j','k','l','m','n',
	    'o','p','q','r','s','t','u','v',
	    'w','x','y','z','0','1','2','3',
	    '4','5','6','7','8','9','+','/'
	};
	int i;

	*where=(*what >> 2) & 63;
	*(where+1)=((*what << 4) | (*(what+1) >> 4)) & 63;
	*(where+2)=((*(what+1) << 2) | (*(what+2) >> 6)) & 63;
	*(where+3)=*(what+2) & 63;
	for (i=0;i<4;i++)
	    where[i]= Table64[where[i]];
}

static void
string_to_base64(char * plain, char * b64)
{
	unsigned char four[4];
	[[maybe_unused]] int len=(int)strlen(plain),len2=0;
	int i;

	if (len%3) len2=(len/3 +1)*4 +1;
	else len2=(len/3)*4 +1;
	while (len>=3) {
	    three_to_four((unsigned char *)plain,four);
	    for (i=0;i<4;i++)
		*(b64++)=four[i];
	    len-=3;
	    plain+=3;
	}
	if (len) {
	    unsigned char three[3]={0,0,0};
	    for (i=0;i<len;i++) {
		three[i]=*((unsigned char*)plain);
		plain++;
	    }
	    three_to_four(three,four);
	    for (i=3-(len==1);i<4;i++)
		four[i]='=';
	    for (i=0;i<4;i++)
		*(b64++)=four[i];
	}
	*b64=0;
}

/* add proxy-authorization to buf.
 * N.B. we assume buf[] ends with \r\n
 */
static void
addAuth (char * buf)
{
	char plainbuf[1024], b64buf[1024];

	snprintf (plainbuf, sizeof(plainbuf), "%s:%s", ns.auth_name ? ns.auth_name : "",
						ns.auth_pw ? ns.auth_pw : "");
	string_to_base64 (plainbuf, b64buf);

	/* insert before last \r\n */
	sprintf (buf+strlen(buf)-2, "Proxy-Authorization: Basic %s\r\n\r\n",
								    b64buf);
}

/* open the host, do the given GET cmd, and return a socket fd for the result.
 * return -1 and with excuse in msg[], else 0 if ok.
 * N.B. can be called before we are created if net set in app defaults.
 */
int
httpGET (char *host, char *GETcmd, char msg[])
{
	char buf[2048];
	int fd;
	int n;

	/* open connection */
	if (ns.proxy_on) {
	    fd = mkconnection (ns.proxy_host, ns.proxy_port, msg);
	    if (fd < 0)
		return (-1);
	} else {
	    /* SOCKS or direct are both handled by mkconnection() */
	    fd = mkconnection (host, 80, msg);
	    if (fd < 0)
		return (-1);
	}

	/* fill buf */
	(void) sprintf (buf, "%s", GETcmd);

	/* add proxy auth if enabled.
	 * [patched] Forrest Cowcat: the setting saved with Ok, as for proxy and SOCKS
	 * (BUGFIXES 15; was the dialog's toggle and name field, saved or not)
	 */
	if (ns.auth_on)
	    addAuth(buf);

	/* log it */
	host_msg (0, "http: %s", buf);

	/* send it */
	n = (int)strlen (buf);
	if (sendbytes(fd, (unsigned char *)buf, n) < 0) {
	    (void) sprintf (msg, "%s: send error: %s", host, syserrstr());
	    (void) net_close (fd);
	    return (-1);
	}

	/* caller can read response */
	return (fd);
}

/* establish a TCP connection to the named host on the given port.
 * if ok return file descriptor, else -1 with excuse in msg[].
 * try Socks if see ns.socks_on.
 * reset recvlineb() readahead in case old stuff left behind.
 * N.B. we assume SIGPIPE is SIG_IGN
 */
int
mkconnection (
const char *host,	/* name of server */
int port,	/* TCP port */
char msg[])	/* return diagnostic message here, if returning -1 */
{

	struct sockaddr_in serv_addr;
	struct hostent  *hp;
	int sockfd;

	/* lookup host address.
	 * TODO: time out but even SIGALRM doesn't awaken this if it's stuck.
	 *   I bet that's why netscape forks a separate dnshelper process!
	 */
#ifdef _WIN32
	wsa_start();	/* [patched] 10: Winsock wants starting first */
#endif
	hp = gethostbyname (host);
	if (!hp) {
	    (void) sprintf (msg, "Can not find IP of %s.\n%s", host, 
					    herr ("Try entering IP directly"));
	    return (-1);
	}

	/* connect -- use socks if on */
        if (ns.socks_on) {
            /* Connection over SOCKS server */
            struct {
		unsigned char  VN;	/* version number */
		unsigned char  CD;	/* command code */
		uint16_t       DSTPORT;	/* destination port */
		uint32_t       DSTIP;	/* destination IP address */
	    } SocksPacket;

	    struct hostent *hs = gethostbyname (ns.socks_host);
	    char *Socks_port_str = ns.socks_port;
	    int Socks_port = Socks_port_str ? atoi (Socks_port_str) : 1080;

            SocksPacket.VN = 4;		/* version 4 */
	    SocksPacket.CD = 1;		/* Command code 1 = connect request */
            SocksPacket.DSTPORT = htons((short)port);

            if (!hs) {
		(void) sprintf (msg, "SOCKS: %s:\nCan not get server IP:\n%s.",
				ns.socks_host, herr("Try entering IP directly"));
		return (-1);
            }

	    (void) memset ((char *)&serv_addr, 0, sizeof(serv_addr));
	    serv_addr.sin_family = AF_INET;
	    serv_addr.sin_addr.s_addr=
                              ((struct in_addr *)(hs->h_addr_list[0]))->s_addr;
	    serv_addr.sin_port = htons((short)Socks_port);
	    if ((sockfd = (int)socket (AF_INET, SOCK_STREAM, 0)) < 0) {
	        (void) sprintf (msg, "SOCKS: %s/%d:\n%s", ns.socks_host, port,
								syserrstr());
	        return (-1);
	    }

	    /* Yes, again. Some variables inside are static */
	    hp = gethostbyname (host);

            SocksPacket.DSTIP=((struct in_addr *)(hp->h_addr_list[0]))->s_addr;
	    if (connect_to (sockfd, (struct sockaddr *)&serv_addr,
						    sizeof(serv_addr)) < 0) {
	        (void) sprintf (msg, "SOCKS: %s: %s", ns.socks_host, syserrstr());
	        (void) net_close(sockfd);
	        return (-1);
            }
            std::ignore = net_write (sockfd, &SocksPacket, sizeof (SocksPacket));
            std::ignore = net_write (sockfd, "xephem", 7);	/* yes, include trailing \0 */
            std::ignore = net_read (sockfd, &SocksPacket, sizeof (SocksPacket));
            switch (SocksPacket.CD) {
                case 90:
                    break; /* yes! */
                case 92:
                    (void) sprintf (msg, "SOCKS: cannot connect to client");
		    (void) net_close(sockfd);
                    return (-1);
                case 93:
                    (void) sprintf (msg, "SOCKS: client program and ident report different user-ids");
		    (void) net_close(sockfd);
                    return (-1);
                default:
                    (void) sprintf (msg, "SOCKS: Request rejected or failed");
		    (void) net_close(sockfd);
                    return (-1);
            }
            
	} else {
            /* normal connection without SOCKS server */
	    /* create a socket to the host's server */
	    (void) memset ((char *)&serv_addr, 0, sizeof(serv_addr));
	    serv_addr.sin_family = AF_INET;
	    serv_addr.sin_addr.s_addr =
			((struct in_addr *)(hp->h_addr_list[0]))->s_addr;
	    serv_addr.sin_port = htons((short)port);
	    if ((sockfd = (int)socket (AF_INET, SOCK_STREAM, 0)) < 0) {
	        (void) sprintf (msg, "%s/%d: %s", host, port, syserrstr());
	        return (-1);
	    }
	    if (connect_to (sockfd, (struct sockaddr *)&serv_addr,
						    sizeof(serv_addr)) < 0) {
	        (void) sprintf (msg, "%s: %s", host, syserrstr());
	        (void) net_close(sockfd);
	        return (-1);
            }
	}

	/* reset readahead in case user uses recvlineb() */
	rb_next = rb_unk = 0;

	/* ok */
	return (sockfd);
}

/* send n bytes from buf to socket fd.
 * return 0 if ok else -1
 */
int
sendbytes (int fd, unsigned char buf[], int n)
{
	int ns, tot;

	for (tot = 0; tot < n; tot += ns) {
	    if (tout (TOUT, fd, 1) < 0)
		return (-1);
	    ns = net_write (fd, (void *)(buf+tot), n-tot);
	    if (ns <= 0)
		return (-1);
	}
	return (0);
}

/* receive exactly n bytes from socket fd into buf.
 * return -1, 0 or n.
 */
int
recvbytes (int fd, unsigned char buf[], int n)
{
	int ns, tot;

	for (tot = 0; tot < n; tot += ns) {
	    if (tout (TOUT, fd, 0) < 0)
		return (-1);
	    ns = net_read (fd, (void *)(buf+tot), n-tot);
	    if (ns <= 0)
		return (ns);
	}
	return (n);
}

/* like read(2) except we time out and allow user to cancel.
 * receive up to n bytes from socket fd into buf.
 * return count, or 0 on eof or -1 on error.
 */
int
readbytes (int fd, unsigned char buf[], int n)
{
	int ns;

	if (tout (TOUT, fd, 0) < 0)
	    return (-1);
	ns = net_read (fd, (void *)buf, n);
	return (ns);
}

/* read up to and including the next '\n' from socket fd into buf[max].
 * we silently ignore all '\r'. we add a trailing '\0'.
 * return line length (not counting \0) if all ok, else -1.
 * N.B. this never reads ahead -- if that's ok, recvlineb() is better
 */
int
recvline (int fd, char buf[], int max)
{
	unsigned char c;
	int n;

	max--;	/* leave room for trailing \0 */

	for (n = 0; n < max && recvbytes (fd, &c, 1) == 1; ) {
	    if (c != '\r') {
		buf[n++] = c;
		if (c == '\n') {
		    buf[n] = '\0';
		    return (n);
		}
	    }
	}

	return (-1);
}

/* rather like recvline but reads ahead in big chunk for efficiency.
 * return length if read a line ok, 0 if hit eof, -1 if error.
 * N.B. we silently swallow all '\r'.
 * N.B. we read ahead and can hide bytes after each call.
 */
int
recvlineb (int sock, char *buf, int size)
{
	char *origbuf = buf;		/* save to prevent overfilling buf */
	char c = '\0';
	int ok = 1;

	/* always leave room for trailing \n */
	size -= 1;

	/* read and copy linebuf[next] to buf until buf fills or copied a \n */
	do {

	    if (rb_next >= rb_unk) {
		/* linebuf is empty -- refill */

		int nr;

		if (tout (TOUT, sock, 0) < 0) {
		    nr = -1;
		    break;
		}
		nr = net_read (sock, rb_linebuf, sizeof(rb_linebuf));
		if (nr <= 0) {
		    ok = nr;
		    rb_next = 0;
		    rb_unk = 0;
		    break;
		}
		rb_next = 0;
		rb_unk = nr;
	    }

	    if ((c = rb_linebuf[rb_next++]) != '\r')
		*buf++ = c;

	} while (buf-origbuf < size && c != '\n');

	/* always give back a real line regardless, else status */
	if (ok > 0) {
	    *buf = '\0';
	    ok = (int)(buf - origbuf);
	}

	return (ok);
}

/* open the host, do the given GET cmd, and return a socket fd for the result.
 * on success it fills the XE_SSL_FD structure for later use by SSL_read() and necessary cleanup.
 * return -1 and with excuse in msg[], else 0 if ok.
 * N.B. can be called before we are created if net set in app defaults.
 */
int
httpsGET (const char *host, char *GETcmd, char msg[], XE_SSL_FD *ssl_fd)
{
#ifdef XEPHEM_NO_SSL
	/* [patched] 62: through Windows' own https (winhttps.cpp) */
#ifdef _WIN32
	int wfd;
	if (winhttps_get (host, GETcmd, msg, &wfd) < 0)
	    return (-1);
	ssl_fd->fd = wfd;
	ssl_fd->ssl = NULL;
	rb_next = rb_unk = 0;	/* as mkconnection */
	return (wfd);
#else
	(void) host; (void) GETcmd; (void) ssl_fd;
	return (init_ssl (msg));	/* says why, -1 */
#endif
#else
	char buf[2048];
	int fd;
	int connected;
	SSL *ssl;
	int n;
	int ret;
	int httpsport = 443;

	/* initialize the ssl library */
	if (init_ssl (msg) < 0) {
	    return (-1);
	}

	/* open connection */
	if (ns.proxy_on) {
	    fd = mkconnection (ns.proxy_host, ns.proxy_port, msg);
	    if (fd < 0)
		return (-1);

	    /* fill buf with CONNECT */
	    /* [patched] 10: the same text without numbered arguments (%1$s): MSVC's sprintf has none */
	    (void) sprintf (buf, "CONNECT %s:%d HTTP/1.0\r\nUser-Agent: xephem/%s\r\nHost: %s:%d\r\n\r\n", host, httpsport, PATCHLEVEL, host, httpsport);

	    /* add proxy auth if enabled (BUGFIXES 15, as in httpGET) */
	    if (ns.auth_on)
		addAuth(buf);

	    /* log it */
	    host_msg (0, "https proxy connect: %s", buf);

	    /* send it */
	    n = strlen (buf);
	    if (sendbytes(fd, (unsigned char *)buf, n) < 0) {
		(void) sprintf (msg, "%s: send error: %s", ns.proxy_host, syserrstr());
		(void) net_close (fd);
		return (-1);
	    }

	    connected = 0;
	    while (recvline (fd, buf, sizeof(buf)) > 1) {
		host_msg (0, "Rcv: %s", buf);
		if (strstr (buf, "200 "))
		    connected = 1;
	    }
	    if (!connected) {
		(void) sprintf (msg, "%s: connect error: %s", ns.proxy_host, syserrstr());
		(void) net_close (fd);
		return (-1);
	    }
	} else {
	    /* SOCKS or direct are both handled by mkconnection() */
	    fd = mkconnection (host, httpsport, msg);
	    if (fd < 0)
		return (-1);
	}

	/* fill buf with GETcmd */
	(void) sprintf (buf, "%s", GETcmd);

	/* start ssl connection */
	ssl = SSL_new (ssl_ctx);
	SSL_set_fd (ssl, fd);
	/* servers that share an address must hear whose they are to be: BUGFIXES 43 */
	(void) SSL_set_tlsext_host_name (ssl, host);
	SSL_connect (ssl);

	/* log it */
	host_msg (0, "https: %s", buf);

	/* send it */
	n = strlen (buf);
	ret = SSL_write (ssl, (unsigned char *)buf, n);
	if (ret <= 0) {
	    (void) sprintf (msg, "%s: ssl send error code: %d", host, SSL_get_error (ssl, ret));
	    (void) SSL_free (ssl);
	    (void) net_close (fd);
	    return (-1);
	}

	/* caller can read response */
	ssl_fd->fd = fd;
	ssl_fd->ssl = ssl;
	return (fd);
#endif
}

/* receive exactly n bytes from ssl connection ssl_fd into buf.
 * return -1, 0 or n.
 * N.B. with fallback to ordinary read from socket if ssl_fd->ssl is NULL
 */
/* whether OpenSSL holds decrypted bytes of ssl_fd not read yet */
static int
ssl_pending (XE_SSL_FD *ssl_fd)
{
	return (ssl_fd->ssl && SSL_pending (ssl_fd->ssl) > 0);
}

int
ssl_recvbytes (XE_SSL_FD *ssl_fd, unsigned char buf[], int n)
{
	int ns, tot;

	for (tot = 0; tot < n; tot += ns) {
	    /* [patched] 16, BUGFIXES 19: bytes OpenSSL has already decrypted are not on the socket */
	    if (!ssl_pending (ssl_fd) && tout (TOUT, ssl_fd->fd, 0) < 0)
		return (-1);
	    if (ssl_fd->ssl)
		ns = SSL_read (ssl_fd->ssl, (void *)(buf+tot), n-tot);
	    else
		ns = net_read (ssl_fd->fd, (void *)(buf+tot), n-tot);
	    if (ns <= 0)
		return (ns);
	}
	return (n);
}

/* like read(2) except we time out and allow user to cancel.
 * receive up to n bytes from ssl connection ssl_fd into buf.
 * return count, or 0 on eof or -1 on error.
 * N.B. with fallback to ordinary read from socket if ssl_fd->ssl is NULL
 */
int
ssl_readbytes (XE_SSL_FD *ssl_fd, unsigned char buf[], int n)
{
	int ns;

	if (!ssl_pending (ssl_fd) && tout (TOUT, ssl_fd->fd, 0) < 0)	/* 19 */
	    return (-1);
	if (ssl_fd->ssl)
	    ns = SSL_read (ssl_fd->ssl, (void *)buf, n);
	else
	    ns = net_read (ssl_fd->fd, (void *)buf, n);
	return (ns);
}

/* read up to and including the next '\n' from ssl into buf[max].
 * we silently ignore all '\r'. we add a trailing '\0'.
 * return line length (not counting \0) if all ok, else -1.
 * N.B. with fallback to ordinary read from socket if ssl_fd->ssl is NULL
 */
int
ssl_recvline (XE_SSL_FD *ssl_fd, char buf[], int max)
{
	unsigned char c;
	int n;

	max--;	/* leave room for trailing \0 */

	for (n = 0; n < max && ssl_recvbytes (ssl_fd, &c, 1) == 1; ) {
	    if (c != '\r') {
		buf[n++] = c;
		if (c == '\n') {
		    buf[n] = '\0';
		    return (n);
		}
	    }
	}

	return (-1);
}

/* rather like ssl_recvline but reads ahead in big chunk for efficiency.
 * return length if read a line ok, 0 if hit eof, -1 if error.
 * N.B. we silently swallow all '\r'.
 * N.B. we read ahead and can hide bytes after each call.
 * N.B. with fallback to ordinary read from socket if ssl_fd->ssl is NULL
 */
int
ssl_recvlineb (XE_SSL_FD *ssl_fd, char *buf, int size)
{
	char *origbuf = buf;		/* save to prevent overfilling buf */
	char c = '\0';
	int ok = 1;

	/* always leave room for trailing \n */
	size -= 1;

	/* read and copy linebuf[next] to buf until buf fills or copied a \n */
	do {

	    if (rb_next >= rb_unk) {
		/* linebuf is empty -- refill */

		int nr;

		if (tout (TOUT, ssl_fd->fd, 0) < 0) {
		    nr = -1;
		    break;
		}
		if (ssl_fd->ssl)
		    nr = SSL_read (ssl_fd->ssl, rb_linebuf, sizeof(rb_linebuf));
		else
		    nr = net_read (ssl_fd->fd, rb_linebuf, sizeof(rb_linebuf));
		if (nr <= 0) {
		    ok = nr;
		    rb_next = 0;
		    rb_unk = 0;
		    break;
		}
		rb_next = 0;
		rb_unk = nr;
	    }

	    if ((c = rb_linebuf[rb_next++]) != '\r')
		*buf++ = c;

	} while (buf-origbuf < size && c != '\n');

	/* always give back a real line regardless, else status */
	if (ok > 0) {
	    *buf = '\0';
	    ok = (int)(buf - origbuf);
	}

	return (ok);
}

/* wait at most maxt secs for the ability to read/write using fd and allow X
 *   processing in the mean time.
 * w is 0 is for reading, 1 for writing, 2 for either.
 * return 0 if ok to proceed, else -1 if trouble or timeout.
 */
static int
tout (int maxt, int fd, int w)
{
	int i;
	    
	for (i = 0; xehost().cancelled() == 0 && i < maxt; i++) {
	    fd_set rset, wset;
	    struct timeval tv;
	    int ret;

	    FD_ZERO (&rset);
	    FD_ZERO (&wset);
	    switch (w) {
	    case 0:
	    	FD_SET (fd, &rset);
		break;
	    case 1:
	    	FD_SET (fd, &wset);
		break;
	    case 2:
	    	FD_SET (fd, &rset);
	    	FD_SET (fd, &wset);
		break;
	    default:
		printf ("Bug: tout() called with %d\n", w);
		abort();
	    }

	    tv.tv_sec = 1;
	    tv.tv_usec = 0;

	    ret = select (fd+1, &rset, &wset, NULL, &tv);
	    if (ret > 0)
		return (0);
	    if (ret < 0)
		return (-1);
	}

	errno = i == maxt ? ETIMEDOUT : EINTR;
	return (-1);
}

/* a networking error has occured. if we can dig out more details about why
 * using h_errno, return its message, otherwise just return errmsg unchanged.
 * we do this because we don't know how portable is h_errno?
 */
static const char *
herr (const char * errmsg)
{
#if defined(HOST_NOT_FOUND) && defined(TRY_AGAIN)
	switch (h_errno) {
	case HOST_NOT_FOUND:
	    errmsg = "Host Not Found";
	    break;
	case TRY_AGAIN:
	    errmsg = "Might be a temporary condition -- try again later";
	    break;
	}
#endif
	return (errmsg);
}

#ifdef _WIN32
/* [patched] Windows (10, requested by Forrest Cowcat): Winsock's errors as errno, so syserrstr()
 * says what happened */
static void
wsa_errno (void)
{
	switch (WSAGetLastError()) {
	case WSAECONNREFUSED: errno = ECONNREFUSED; break;
	case WSAETIMEDOUT: errno = ETIMEDOUT; break;
	case WSAEHOSTUNREACH: errno = EHOSTUNREACH; break;
	case WSAENETUNREACH: errno = ENETUNREACH; break;
	case WSAECONNRESET: errno = ECONNRESET; break;
	case WSAECONNABORTED: errno = ECONNABORTED; break;
	default: errno = EIO; break;
	}
}

/* Winsock is started once, before the first socket */
static void
wsa_start (void)
{
	static int started;

	if (!started) {
	    WSADATA wd;
	    started = WSAStartup (MAKEWORD(2,2), &wd) == 0;
	}
}

int
net_read (int fd, void *buf, int n)
{
	int r = recv ((SOCKET)fd, (char *)buf, n, 0);

	if (r == SOCKET_ERROR) {
	    wsa_errno();
	    return (-1);
	}
	return (r);
}

int
net_write (int fd, const void *buf, int n)
{
	int r = send ((SOCKET)fd, (const char *)buf, n, 0);

	if (r == SOCKET_ERROR) {
	    wsa_errno();
	    return (-1);
	}
	return (r);
}

int
net_close (int fd)
{
	return (closesocket ((SOCKET)fd) == SOCKET_ERROR ? -1 : 0);
}

/* connect(2) with a time out the user can cancel.  Windows reports a failed connect in
 * select()'s exception set, not as writable (tout() would wait the whole TOUT).
 * return 0 if ok, else -1.
 */
static int
connect_to (int sockfd, struct sockaddr *serv_addr, int addrlen)
{
	SOCKET s = (SOCKET)sockfd;
	u_long on = 1, off = 0;
	int i, ret;

	(void) ioctlsocket (s, FIONBIO, &on);
	ret = connect (s, serv_addr, addrlen);
	if (ret == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK) {
	    wsa_errno();
	    return (-1);
	}

	for (i = 0; ret != 0 && xehost().cancelled() == 0 && i < TOUT; i++) {
	    fd_set wset, eset;
	    struct timeval tv;

	    FD_ZERO (&wset);
	    FD_ZERO (&eset);
	    FD_SET (s, &wset);
	    FD_SET (s, &eset);
	    tv.tv_sec = 1;
	    tv.tv_usec = 0;
	    if (select (0, NULL, &wset, &eset, &tv) == SOCKET_ERROR) {
		wsa_errno();
		return (-1);
	    }
	    if (FD_ISSET (s, &eset)) {
		int err = 0, len = sizeof(err);

		(void) getsockopt (s, SOL_SOCKET, SO_ERROR, (char *)&err, &len);
		WSASetLastError (err);
		wsa_errno();
		return (-1);
	    }
	    if (FD_ISSET (s, &wset))
		ret = 0;
	}
	if (ret != 0) {
	    errno = i == TOUT ? ETIMEDOUT : EINTR;
	    return (-1);
	}

	(void) ioctlsocket (s, FIONBIO, &off);
	return (0);
}

#else /* !_WIN32 */

int
net_read (int fd, void *buf, int n)
{
	return (read (fd, buf, n));
}

int
net_write (int fd, const void *buf, int n)
{
	return (write (fd, buf, n));
}

int
net_close (int fd)
{
	return (close (fd));
}

/* just like connect(2) but tries to time out after TOUT yet let X continue.
 * return 0 if ok, else -1.
 */
static int
connect_to (int sockfd, struct sockaddr *serv_addr, int addrlen)
{
#ifdef O_NONBLOCK               /* _POSIX_SOURCE */
#define NOBLOCK O_NONBLOCK
#else
#define NOBLOCK O_NDELAY
#endif
	socklen_t len;
	int err;
	int flags;
	int ret;

	/* set socket non-blocking */
	flags = fcntl (sockfd, F_GETFL, 0);
	(void) fcntl (sockfd, F_SETFL, flags | NOBLOCK);

	/* start the connect */
	ret = connect (sockfd, serv_addr, addrlen);
	if (ret < 0 && errno != EINPROGRESS)
	    return (-1);

	/* wait for sockfd to become useable */
	ret = tout (TOUT, sockfd, 2);
	if (ret < 0)
	    return (-1);

	/* verify connection really completed */
	len = sizeof(err);
	err = 0;
	ret = getsockopt (sockfd, SOL_SOCKET, SO_ERROR, (char *) &err, &len);
	if (ret < 0)
	    return (-1);
	if (err != 0) {
	    errno = err;
	    return (-1);
	}

	/* looks good - restore blocking */
	(void) fcntl (sockfd, F_SETFL, flags);
	return (0);
}

#endif /* _WIN32 */
