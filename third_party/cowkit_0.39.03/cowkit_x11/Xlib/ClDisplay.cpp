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
// ClDisplay.cpp -- cowkit_x11 (requested by Forrest Cowcat): XCloseDisplay, in place of libX11's ClDisplay.c.
#include "../core/cowx11.h"

using namespace cowx11;

extern "C" {
int XCloseDisplay(Display* dpy)
{
    if (!dpy)
        return 0;
    if (dpy != g.dpy) {
        // [patched] 3b-M3 (requested by Forrest Cowcat): a second display (OpenDis.cpp) goes alone;
        // the windows made through it stay, as X keeps them with RetainPermanent (Motif's drag
        // window). Other close-down modes would destroy them: NOT PORTED YET.
        _XFreeFuncRec* ff2 = dpy->free_funcs;
        if (ff2) {
            if (ff2->key_bindings) ff2->key_bindings(dpy);
            if (ff2->context_db) ff2->context_db(dpy);
            if (ff2->im_filters) ff2->im_filters(dpy);
            if (ff2->modifiermap && dpy->modifiermap) ff2->modifiermap(dpy->modifiermap);
            if (ff2->xkb) ff2->xkb(dpy);
        }
        if (dpy->keysyms)
            Xfree(dpy->keysyms);
        while (_XQEvent* q = dpy->head) {
            dpy->head = q->next;
            Xfree(q);
        }
        while (_XQEvent* q = dpy->qfree) {
            dpy->qfree = q->next;
            Xfree(q);
        }
        closeDisplayStruct(dpy);
        --g.displays;
        return 0;
    }
    // the top-level windows go, and their windows of the windowing system with them
    if (Win* r = win(g.root)) {
        std::vector<Window> kids = r->kids;
        for (Window k : kids)
            destroyWindow(win(k));
    }
    _XFreeFuncRec* ff = dpy->free_funcs;
    if (ff) {
        if (ff->key_bindings) ff->key_bindings(dpy);
        if (ff->context_db) ff->context_db(dpy);
        if (ff->im_filters) ff->im_filters(dpy);
        if (ff->modifiermap && dpy->modifiermap) ff->modifiermap(dpy->modifiermap);
        if (ff->xkb) ff->xkb(dpy);
    }
    if (dpy->keysyms)
        Xfree(dpy->keysyms);
    while (_XQEvent* q = dpy->head) {
        dpy->head = q->next;
        Xfree(q);
    }
    while (_XQEvent* q = dpy->qfree) {
        dpy->qfree = q->next;
        Xfree(q);
    }
    for (auto& p : g.pixmaps) {
        be::freeSurface(p.second->surface);
        delete p.second;
    }
    g.pixmaps.clear();
    for (auto& w : g.wins)
        delete w.second;
    g.wins.clear();
    closeDisplayStruct(dpy);
    g.dpy = nullptr;
    --g.displays;
    textShutdown();   // [patched] 0.37.17, requested by Forrest Cowcat: the glyph surface goes before the backend
    be::shutdown();
    return 0;
}

}  // extern "C"
