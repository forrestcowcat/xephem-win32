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
/* strfill.h: strncpy() for fixed-size fields that are zero-filled and may
 * legitimately end up without a trailing '\0'. Same result as strncpy().
 * Requested by Forrest Cowcat.
 */
#ifndef STRFILL_H
#define STRFILL_H

#include <stddef.h>

inline char *
str_fill (char *to, const char *from, size_t n)
{
	size_t i = 0;

	for (; i < n && from[i] != '\0'; i++)
	    to[i] = from[i];
	for (; i < n; i++)
	    to[i] = '\0';
	return (to);
}

#endif /* STRFILL_H */
