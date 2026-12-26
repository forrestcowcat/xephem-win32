/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
// yours.h -- what YOURS says of itself (CowKit 0.38.12, requested by Forrest Cowcat, for a program's HUD).  Not in Windows.
#ifndef YOURS_H
#define YOURS_H
struct YoursReport {
    const char *way;       // how pictures reach the screen: "Vulkan", "OpenGL", "X11 SHM", "X11", "Qt"
    unsigned messageMs;    // the longest a message waited for the program, of late (qt: NOT PORTED YET, 0)
};
YoursReport yoursReport();
#endif
