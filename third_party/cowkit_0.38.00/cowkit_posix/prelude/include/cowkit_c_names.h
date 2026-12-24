/*
 * CowKit posix_compat -- the names MSVC wants, for C libraries compiled unchanged (cowkit_c_names.h).
 * Written from scratch for the Consed 29 builds (CowKit 0.37.28, Consed 29.4.0.08), requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_C_NAMES_H
#define COWKIT_C_NAMES_H
/* Forced (cl /FI) into third-party C libraries that a program builds from their own, unchanged sources (Motif,
   Xt, Xmu, Xpm, libX11, zlib ...), so MSVC's C4996 ("This function or variable may be unsafe" / "The POSIX name
   for this item is deprecated") is fixed, not hidden -- no _CRT_SECURE_NO_WARNINGS.  Each call keeps its meaning
   exactly: the same function under a name MSVC does not deprecate, or the same few lines it does, written out.
   No bounds are added (the libraries do not pass sizes; their own buffers are as large as before).

   cowkit_posix_prelude.h does this for a program's own C++ files (with Consed's CONSED_SCANF_ROOM sizes); this is
   the C-library half: plain C, no sizes needed.  Function-like macros, so only calls change, never declarations
   (every C runtime header these names live in is included first; each name is #undef'd before, in case the C
   runtime made it a macro -- the UCRT's _ftime is one).

     strcpy strcat strncpy strncat, wcscpy wcscat wcsncat   written out (memcpy / loops), same results
     sprintf                        the UCRT's own __stdio_common_vsprintf, as its sprintf inline does
     sscanf                         the UCRT's own __stdio_common_vsscanf, as its sscanf inline does
     strtok                         strtok_s with one save pointer per thread (and per file, as strtok's own
                                    state is per thread; callers here keep a tokenization within one function)
     mbstowcs wcstombs wctomb       mbstowcs_s / wcstombs_s / wctomb_s, with the plain functions' results
                                    (count without the 0; no 0 written when the output is full; -1 on a bad
                                    character)
     fopen                          _fsopen( ..., _SH_DENYNO ): fopen's sharing (fopen_s would lock the file)
     getenv strerror                CowKit's cowkit_getenv / cowkit_strerror (src/posix_files_compat.cpp; link
                                    cowkit_posix_prelude)
     _open                          _sopen_s( ..., _SH_DENYNO, mode ): _open's sharing and mode
     _ftime                         _ftime64_s (X's Xos.h gettimeofday() uses _ftime)
   With COWKIT_C_NAMES_POSIX_IO defined (a library that calls the POSIX I/O names itself, e.g. zlib):
     open read write close _wopen   _sopen_s / _read / _write / _close / _wsopen_s
   Not here: winsock's inet_addr / gethostbyname (C4996 of their own, _WINSOCK_DEPRECATED_NO_WARNINGS). */
#ifdef _MSC_VER

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <stdarg.h>
#include <limits.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <share.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/timeb.h>

/* ---- strings, written out ---- */
static __inline char *cowkit_c_strcpy(char *d, const char *s)
{
    memcpy(d, s, strlen(s) + 1);
    return d;
}
static __inline char *cowkit_c_strcat(char *d, const char *s)
{
    memcpy(d + strlen(d), s, strlen(s) + 1);
    return d;
}
static __inline char *cowkit_c_strncpy(char *d, const char *s, size_t n)
{
    size_t i = 0;
    for (; i < n && s[i] != '\0'; ++i) d[i] = s[i];
    for (; i < n; ++i) d[i] = '\0';
    return d;
}
static __inline char *cowkit_c_strncat(char *d, const char *s, size_t n)
{
    char *p = d + strlen(d);
    size_t i = 0;
    for (; i < n && s[i] != '\0'; ++i) p[i] = s[i];
    p[i] = '\0';
    return d;
}
static __inline wchar_t *cowkit_c_wcscpy(wchar_t *d, const wchar_t *s)
{
    wmemcpy(d, s, wcslen(s) + 1);
    return d;
}
static __inline wchar_t *cowkit_c_wcscat(wchar_t *d, const wchar_t *s)
{
    wmemcpy(d + wcslen(d), s, wcslen(s) + 1);
    return d;
}
static __inline wchar_t *cowkit_c_wcsncat(wchar_t *d, const wchar_t *s, size_t n)
{
    wchar_t *p = d + wcslen(d);
    size_t i = 0;
    for (; i < n && s[i] != L'\0'; ++i) p[i] = s[i];
    p[i] = L'\0';
    return d;
}
#undef strcpy
#define strcpy(d, s)     cowkit_c_strcpy((d), (s))
#undef strcat
#define strcat(d, s)     cowkit_c_strcat((d), (s))
#undef strncpy
#define strncpy(d, s, n) cowkit_c_strncpy((d), (s), (n))
#undef strncat
#define strncat(d, s, n) cowkit_c_strncat((d), (s), (n))
#undef wcscpy
#define wcscpy(d, s)     cowkit_c_wcscpy((d), (s))
#undef wcscat
#define wcscat(d, s)     cowkit_c_wcscat((d), (s))
#undef wcsncat
#define wcsncat(d, s, n) cowkit_c_wcsncat((d), (s), (n))

/* ---- sprintf / sscanf: the UCRT's own calls, as its inline sprintf / sscanf make them ---- */
static __inline int cowkit_c_sprintf(char *buffer, const char *format, ...)
{
    int r;
    va_list ap;
    va_start(ap, format);
    r = __stdio_common_vsprintf(_CRT_INTERNAL_LOCAL_PRINTF_OPTIONS | _CRT_INTERNAL_PRINTF_LEGACY_VSPRINTF_NULL_TERMINATION,
                                buffer, (size_t)-1, format, NULL, ap);
    va_end(ap);
    return r < 0 ? -1 : r;
}
static __inline int cowkit_c_sscanf(const char *buffer, const char *format, ...)
{
    int r;
    va_list ap;
    va_start(ap, format);
    r = __stdio_common_vsscanf(_CRT_INTERNAL_LOCAL_SCANF_OPTIONS, buffer, (size_t)-1, format, NULL, ap);
    va_end(ap);
    return r;
}
#undef sprintf
#define sprintf(...) cowkit_c_sprintf(__VA_ARGS__)
#undef sscanf
#define sscanf(...)  cowkit_c_sscanf(__VA_ARGS__)

/* ---- strtok ---- */
static __inline char *cowkit_c_strtok(char *s, const char *delim)
{
    static __declspec(thread) char *save;
    return strtok_s(s, delim, &save);
}
#undef strtok
#define strtok(s, delim) cowkit_c_strtok((s), (delim))

/* ---- multibyte <-> wide, the plain functions' results ---- */
static __inline size_t cowkit_c_mbstowcs(wchar_t *dst, const char *src, size_t n)
{
    size_t total = 0;   /* with the 0 */
    if (mbstowcs_s(&total, NULL, 0, src, 0) != 0)
        return (size_t)-1;
    if (dst == NULL)
        return total - 1;
    if (total - 1 < n) {   /* all of it and its 0 fit */
        size_t done = 0;
        if (mbstowcs_s(&done, dst, n, src, _TRUNCATE) != 0)
            return (size_t)-1;
        return total - 1;
    } else {               /* n wide characters, no 0 */
        wchar_t *tmp = (wchar_t *)malloc(total * sizeof(wchar_t));
        size_t done = 0;
        if (tmp == NULL || mbstowcs_s(&done, tmp, total, src, _TRUNCATE) != 0) {
            free(tmp);
            return (size_t)-1;
        }
        wmemcpy(dst, tmp, n);
        free(tmp);
        return n;
    }
}
static __inline size_t cowkit_c_wcstombs(char *dst, const wchar_t *src, size_t n)
{
    size_t total = 0;   /* bytes, with the 0 */
    if (wcstombs_s(&total, NULL, 0, src, 0) != 0)
        return (size_t)-1;
    if (dst == NULL)
        return total - 1;
    if (total - 1 < n) {
        size_t done = 0;
        if (wcstombs_s(&done, dst, n, src, _TRUNCATE) != 0)
            return (size_t)-1;
        return total - 1;
    } else {
        /* as many whole characters as fit in n bytes, no 0 (wcstombs never splits a character) */
        char one[MB_LEN_MAX];
        size_t used = 0;
        for (; *src != L'\0'; ++src) {
            int k = 0;
            if (wctomb_s(&k, one, sizeof one, *src) != 0 || k < 0)
                return (size_t)-1;
            if (used + (size_t)k > n)
                break;
            memcpy(dst + used, one, (size_t)k);
            used += (size_t)k;
        }
        return used;
    }
}
static __inline int cowkit_c_wctomb(char *mb, wchar_t wc)
{
    int k = 0;
    if (mb == NULL)
        return 0;   /* no shift states in the C runtime's encodings */
    if (wctomb_s(&k, mb, MB_CUR_MAX, wc) != 0)
        return -1;
    return k;
}
#undef mbstowcs
#define mbstowcs(d, s, n) cowkit_c_mbstowcs((d), (s), (n))
#undef wcstombs
#define wcstombs(d, s, n) cowkit_c_wcstombs((d), (s), (n))
#undef wctomb
#define wctomb(m, w)      cowkit_c_wctomb((m), (w))

/* ---- files, environment, errors, time ---- */
static __inline FILE *cowkit_c_fopen(const char *path, const char *mode)
{
    return _fsopen(path, mode, _SH_DENYNO);
}
#undef fopen
#define fopen(path, mode) cowkit_c_fopen((path), (mode))
#ifdef __cplusplus
extern "C" {
#endif
char *cowkit_getenv(const char *name);      /* src/posix_files_compat.cpp */
char *cowkit_strerror(int errnum);          /* src/posix_files_compat.cpp; one buffer per thread */
#ifdef __cplusplus
}
#endif
#undef getenv
#define getenv(name)     cowkit_getenv(name)
#undef strerror
#define strerror(errnum) cowkit_strerror(errnum)
static __inline int cowkit_c_open(const char *path, int flags, ...)
{
    int fd = -1, mode = 0;
    if (flags & _O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    if (_sopen_s(&fd, path, flags, _SH_DENYNO, mode & (_S_IREAD | _S_IWRITE)) != 0)
        return -1;
    return fd;
}
#undef _open
#define _open(...) cowkit_c_open(__VA_ARGS__)
#undef _ftime
#define _ftime(tb) ((void)_ftime64_s((struct __timeb64 *)(tb)))

#ifdef COWKIT_C_NAMES_POSIX_IO
static __inline int cowkit_c_wopen(const wchar_t *path, int flags, ...)
{
    int fd = -1, mode = 0;
    if (flags & _O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    if (_wsopen_s(&fd, path, flags, _SH_DENYNO, mode & (_S_IREAD | _S_IWRITE)) != 0)
        return -1;
    return fd;
}
#undef open
#define open(...)  cowkit_c_open(__VA_ARGS__)
#undef _wopen
#define _wopen(...) cowkit_c_wopen(__VA_ARGS__)
#undef read
#define read(fd, buf, n)  _read((fd), (buf), (n))
#undef write
#define write(fd, buf, n) _write((fd), (buf), (n))
#undef close
#define close(fd)         _close(fd)
#endif

#endif /* _MSC_VER */
#endif /* COWKIT_C_NAMES_H */
