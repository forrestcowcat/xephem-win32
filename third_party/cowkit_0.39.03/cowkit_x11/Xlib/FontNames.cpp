/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// FontNames.cpp -- cowkit_x11 (requested by Forrest Cowcat): XFreeFontNames, XListFonts, in place of libX11's FontNames.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
// [patched] qt3b_m5_01 (requested by Forrest Cowcat): the names lie in ONE block, one after
// another, each ended by a NUL, as libX11's FontNames.c leaves them (it turns each name's
// length byte into the NUL before it, so list[0] - 1 is the block's start).  Consed's
// GuiApp::getFonts walks list[0] past each NUL to the next name; with one block per name it
// read past the first one ("XLoadQueryFont failed for font @@", Windows, 2026-12-17).
char** XListFonts(Display* dpy, const char* pattern, int maxnames, int* actual_count_return)
{
    (void)dpy;
    std::vector<std::string> names = listFonts(pattern, maxnames);
    *actual_count_return = (int)names.size();
    if (names.empty())
        return nullptr;
    size_t total = 1;                     // the leading NUL (libX11's first length byte)
    for (const std::string& n : names)
        total += n.size() + 1;
    char** list = (char**)Xcalloc(names.size() + 1, sizeof(char*));
    char* block = (char*)Xmalloc(total);
    if (!list || !block) {
        Xfree(list);
        Xfree(block);
        *actual_count_return = 0;
        return nullptr;
    }
    block[0] = '\0';
    size_t pos = 1;
    for (size_t i = 0; i < names.size(); ++i) {
        list[i] = block + pos;
        memcpy(block + pos, names[i].c_str(), names[i].size() + 1);
        pos += names[i].size() + 1;
    }
    return list;
}

int XFreeFontNames(char** list)
{
    if (list) {
        if (list[0])
            Xfree(list[0] - 1);           // the block (see XListFonts)
        Xfree(list);
    }
    return 1;
}

}  // extern "C"
