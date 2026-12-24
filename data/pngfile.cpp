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
/* pngfile.cpp: see pngfile.h */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <vector>

#include "png.h"
#include "pngfile.h"

/* libpng jumps back here on an error: nothing with a destructor in this function */
static bool
encode (FILE *fp, png_bytepp rows, int w, int h)
{
	png_structp png;
	png_infop info;

	png = png_create_write_struct (PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png)
	    return (false);
	info = png_create_info_struct (png);
	if (!info || setjmp (png_jmpbuf (png))) {
	    png_destroy_write_struct (&png, &info);
	    return (false);
	}

	png_init_io (png, fp);
	png_set_IHDR (png, info, (png_uint_32)w, (png_uint_32)h, 8, PNG_COLOR_TYPE_RGB,
			    PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
			                PNG_FILTER_TYPE_DEFAULT);
	png_write_info (png, info);
	png_write_image (png, rows);
	png_write_end (png, info);
	png_destroy_write_struct (&png, &info);
	return (true);
}

int
png_write (const char *fn, const unsigned char *rgb, int w, int h, std::string &msg)
{
	std::vector<png_bytep> rows ((size_t)h);
	bool ok;
	FILE *fp;

	/* create file */
	fp = fopen (fn, "wb");
	if (!fp) {
	    msg = std::string ("Can not create ") + fn + ":\n" + strerror (errno);
	    return (-1);
	}

	for (size_t i = 0; i < rows.size(); i++)
	    rows[i] = const_cast<png_bytep> (rgb + i*(size_t)w*3);
	ok = encode (fp, rows.data(), w, h);
	if (!ok)
	    msg = "PNG error";
	else if (ferror (fp)) {
	    msg = std::string ("Write error ") + fn + ":\n" + strerror (errno);
	    ok = false;
	}
	if (fclose (fp) != 0 && ok) {
	    msg = std::string ("Write error ") + fn + ":\n" + strerror (errno);
	    ok = false;
	}
	return (ok ? 0 : -1);
}
