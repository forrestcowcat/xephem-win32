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
/* webdb.h: Data > Download: a file with .edb or TLE lines from the web into the user's directory and into
 * memory, without a GUI.  64, requested by Forrest Cowcat: getURL of GUI/xephem/webdbmenu.cpp.
 */
#ifndef WEBDB_H
#define WEBDB_H

#include <string>

/* fetch url, keep what is an object in <dir>/<its name>.edb, read that and tell the program
 * (objectsChanged); the number of objects, or -1.  Trouble is reported here (host_msg). */
extern int webdb_get (const std::string &url, const std::string &dir);
/* the file it goes to */
extern std::string webdb_file (const std::string &url, const std::string &dir);

#endif /* WEBDB_H */
