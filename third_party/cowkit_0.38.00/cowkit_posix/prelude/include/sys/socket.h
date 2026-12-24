/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_SYS_SOCKET_H
#define COWKIT_POSIX_SYS_SOCKET_H
#if defined(__has_include)
#if __has_include(<X11/Xwinsock.h>)
/* X programs: Xwinsock.h keeps winsock2.h from clashing with Xlib names (None, Status, BOOL...). */
#include <X11/Xwinsock.h>
#else
#include <winsock2.h>
#endif
#else
#include <winsock2.h>
#endif
#include <ws2tcpip.h>
typedef unsigned in_addr_t;
typedef unsigned short sa_family_t;
typedef unsigned short in_port_t;
#endif
