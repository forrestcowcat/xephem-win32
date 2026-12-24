/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_posix: what POSIX / Unix gives a program and Windows does not (and the other way round),
 * written from scratch (first for Forrest Cowcat's Qt port of Consed, where it was the port's own
 * code; no Consed, MinGW or POSIX code is used). Names follow POSIX and the C library so that
 * ported code keeps its call sites. Uses only the C / C++ standard library and the system's own
 * API (Windows: windows.h).
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
/* CowKit 0.16.6: moved from the Consed Qt port (29.2.5.64, third_party/msvc_qt/strings.h), where it was the
 * port's own code (Consed's original code has nothing of it).  The comments still tell of
 * Consed, where it was first used. */
/* msvc_qt/strings.h -- [patched] Qt port (29.0.5.03), MSVC build only.
 *
 * MSVC has no <strings.h> (gui_get_selection.cpp includes it).  Like
 * MinGW's, it only brings in string.h; strcasecmp / strncasecmp are in
 * msvcPosix.h (CowKit 0.16.6: was msvcPosix_qt.h). */
#ifndef MSVC_QT_STRINGS_H
#define MSVC_QT_STRINGS_H
#include <string.h>
#endif
