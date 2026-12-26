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
// FontInfo.cpp -- cowkit_x11 (requested by Forrest Cowcat): XFreeFontInfo, XListFontsWithInfo, in place of libX11's FontInfo.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
char** XListFontsWithInfo(Display* dpy, const char* pattern, int maxnames, int* actual_count, XFontStruct** info)
{
    (void)dpy;
    std::vector<std::string> names = listFonts(pattern, maxnames);
    *actual_count = 0;
    *info = nullptr;
    if (names.empty())
        return nullptr;
    char** list = (char**)Xcalloc(names.size() + 1, sizeof(char*));
    XFontStruct* fs = (XFontStruct*)Xcalloc(names.size(), sizeof(XFontStruct));
    int n = 0;
    for (const std::string& name : names) {
        FontRec* f = openFont(name.c_str());
        if (!f)
            continue;
        XFontStruct* one = makeFontStruct(f, false);   // no per_char, as XListFontsWithInfo gives
        closeFont(f);
        if (!one)
            continue;
        fs[n] = *one;
        fs[n].fid = None;
        Xfree(one);
        list[n] = (char*)Xmalloc(name.size() + 1);
        memcpy(list[n], name.c_str(), name.size() + 1);
        ++n;
    }
    *actual_count = n;
    *info = fs;
    return list;
}

int XFreeFontInfo(char** names, XFontStruct* info, int actualCount)
{
    if (names) {
        for (int i = 0; i < actualCount; ++i)
            Xfree(names[i]);
        Xfree(names);
    }
    if (info) {
        for (int i = 0; i < actualCount; ++i)
            if (info[i].properties)
                Xfree(info[i].properties);
        Xfree(info);
    }
    return 1;
}

}  // extern "C"
