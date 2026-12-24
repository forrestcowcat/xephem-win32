/*
 * config.h for Motif 2.3.8 (libXm), MSVC builds of the Consed 29 Motif line.
 * Written by hand for MSVC from the one configure made on Linux; requested by
 * Forrest Cowcat. Only what the Windows C runtime (plus CowKit posix_compat)
 * really has is switched on.
 */
#ifndef CONSED29_MOTIF_MSVC_XM_CONFIG_H
#define CONSED29_MOTIF_MSVC_XM_CONFIG_H

#define HAS_WIDECHAR_FUNCTIONS 1
#define HAVE_FCNTL_H 1
#define HAVE_GETCWD 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIBXMU 1
#define HAVE_LIMITS_H 1
#define HAVE_MALLOC_H 1
#define HAVE_MEMMOVE 1
#define HAVE_MKDIR 1
#define HAVE_PUTENV 1
#define HAVE_REGCOMP 1          /* CowKit posix_compat regex.h (std::regex) */
#define HAVE_SELECT 1           /* winsock select, through X11/Xpoll.h */
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRCASECMP 1       /* CowKit posix_compat strings.h */
#define HAVE_STRCOLL 1
#define HAVE_STRCSPN 1
#define HAVE_STRDUP 1
#define HAVE_STRERROR 1
#define HAVE_STRFTIME 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STRSTR 1
#define HAVE_STRTOD 1
#define HAVE_STRTOL 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1         /* CowKit posix_compat */
#define HAVE_VPRINTF 1
#define HAVE_WCHAR_H 1
#define HAVE_WCSCAT 1
#define HAVE_WCSCHR 1
#define HAVE_WCSCPY 1
#define HAVE_WCSLEN 1
#define HAVE_WCSNCAT 1
#define HAVE_WCSNCPY 1
#define HAVE_WCTYPE_H 1
#define HAVE_X11_XMU_EDITRES_H 1
#define HAVE_X11_XOS_R_H 1
#define HAVE_X11_XPOLL_H 1
#define HAVE_XMU_N_COPY_ISO 1
#define NO_MESSAGE_CATALOG 1
#define NO_OL_COMPAT 1
#define OM22_COMPATIBILITY 1
#define RETSIGTYPE void
#define STDC_HEADERS 1
/* Off on Windows: fork/vfork, uname, alloca.h, dirent.h-as-POSIX, sys/wait.h,
   sys/file.h, gettimeofday, UTF-8 (needs iconv), message catalogs, printing,
   Xft, JPEG, PNG. Also no XUSE_MTSAFE_API: the X headers then use the plain
   getpwnam / readdir forms, which CowKit posix_compat provides. */

/* [ours] Windows: the X builds define __STDC__, which hides the POSIX names
   (stat, open, close, getcwd, isascii, strdup ...) in the MSVC C runtime.
   X11/Xw32defs.h maps them to the runtime's _stat, _open ... ; most Motif files
   get it through <X11/Xos.h>, but some (FileSB.c: struct stat; DataF.c:
   strncasecmp; ResInd.c/ResEncod.c: isascii) do not. Every Motif file reads
   this config.h first, so the mapping is made here once, for all of them.
   Requested by Forrest Cowcat. */
#ifdef _WIN32
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <strings.h>
#include <X11/Xw32defs.h>
/* Xw32defs.h makes sleep(x) a macro for the Win32 Sleep(), which these files
   never declare (on x86 an undeclared __stdcall call would not link). Use
   CowKit posix_compat's sleep() from <unistd.h> instead. */
#undef sleep
#include <unistd.h>
/* fdopen: hidden by __STDC__ in the MSVC runtime too, and not mapped by
   Xw32defs.h. Without this, Motif's Xpm reader/writer (XpmRdFToI.c,
   XpmWrFFrI.c) called it undeclared, and its FILE* came back through an
   int: cut to 32 bits on x64 (C4013 + C4047 in the x64 log, m4_05).
   Requested by Forrest Cowcat. */
#ifndef fdopen
#define fdopen _fdopen
#endif
#endif

#endif
