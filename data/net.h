#ifndef _NET_H
#define _NET_H

#ifdef VMS
#include <types.h>
#include <socket.h>
#include <in.h>
#include <netdb.h>
#include <time.h>
#else
/* [patched] 10: on Windows these come from CowKit's POSIX prelude (cowkit_posix/prelude/include):
 * Winsock, through X11/Xwinsock.h where the X headers are there */
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netdb.h>
#endif

#if !defined(FD_ZERO) || defined(_AIX)
/* one last place to look for select() stuff */
#include <sys/select.h>
#endif

#ifdef XEPHEM_NO_SSL
/* [patched] built without OpenSSL (10: allowed on Windows, where it is not part of the system; 62:
 * httpsGET uses Windows' own https there, winhttps.cpp) */
typedef struct ssl_st SSL;
static inline void SSL_free (SSL *) {}
static inline int SSL_read (SSL *, void *, int) { return (-1); }
static inline int SSL_get_error (const SSL *, int) { return (0); }
static inline int SSL_pending (const SSL *) { return (0); }
#else
#include <openssl/ssl.h>
#endif

typedef struct {
	int fd;		//file desciptor for the underlying connection socket
	SSL *ssl;	//ssl connection for use with SSL_read( )and SSL_write()
} XE_SSL_FD;

/* the settings the Network setup dialog saves (a GUI fills them in; with none: direct).
 * Strings are malloc()ed; whoever replaces one frees the old.
 */
typedef struct {
	int proxy_on;		/* whether proxy network connection is on */
	char *proxy_host;	/* proxy host */
	int proxy_port;		/* proxy port */
	int socks_on;		/* whether SOCKS network connection is on */
	char *socks_host;	/* SOCKS host */
	char *socks_port;	/* SOCKS port (as a string) */
	int auth_on;		/* whether to add proxy Auth info */
	char *auth_name;	/* Auth name */
	char *auth_pw;		/* Auth password, plain text */
} NetState;

extern NetState &net_state (void);

/* support functions */

/* [patched] 10, requested by Forrest Cowcat: a socket from mkconnection / httpGET / httpsGET is
 * read, written and closed with these -- on Windows a socket is not a C runtime file descriptor,
 * so read(), write() and close() do not work on it.  Elsewhere they are read(), write(), close().
 */
extern int net_read (int fd, void *buf, int n);
extern int net_write (int fd, const void *buf, int n);
extern int net_close (int fd);

extern int init_ssl (char msg[]);

extern int httpGET (char *host, char *GETcmd, char msg[]);
extern int mkconnection (const char *host, int port, char msg[]);
extern int recvbytes (int fd, unsigned char buf[], int n);
extern int readbytes (int fd, unsigned char buf[], int n);
extern int recvline (int fd, char buf[], int max);
extern int recvlineb (int sock, char *buf, int size);
extern int sendbytes (int fd, unsigned char buf[], int n);
extern int httpsGET (const char *host, char *GETcmd, char msg[], XE_SSL_FD *ssl_fd);
#if defined(_WIN32) && defined(XEPHEM_NO_SSL)
extern int winhttps_get (const char *host, const char *cmd, char msg[], int *fdp);	/* winhttps.cpp: for httpsGET */
#endif
extern int ssl_recvbytes (XE_SSL_FD *ssl_fd, unsigned char buf[], int n);
extern int ssl_readbytes (XE_SSL_FD *ssl_fd, unsigned char buf[], int n);
extern int ssl_recvline (XE_SSL_FD *ssl_fd, char buf[], int max);
extern int ssl_recvlineb (XE_SSL_FD *ssl_fd, char *buf, int size);

#endif /* _NET_H */
