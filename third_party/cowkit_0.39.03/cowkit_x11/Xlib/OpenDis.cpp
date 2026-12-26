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
// OpenDis.cpp -- cowkit_x11 (requested by Forrest Cowcat): XOpenDisplay, _XFreeDisplayLock_fn, _XInitDisplayLock_fn, in place of libX11's OpenDis.c.
// The display is libX11's own struct (Xlibint.h), filled as a server's connection setup would fill
// it: one screen, 24-bit TrueColor, no connection behind it.
#include "../core/cowx11.h"

#include <X11/XKBlib.h>

using namespace cowx11;

extern "C" {
// set by XInitThreads (libX11's locking.c, used as it is)
int (*_XInitDisplayLock_fn)(Display* dpy) = NULL;
void (*_XFreeDisplayLock_fn)(Display* dpy) = NULL;

static XID allocId(Display* dpy)
{
    (void)dpy;
    return newId();
}

static void allocIds(Display* dpy, XID* ids, int count)
{
    (void)dpy;
    for (int i = 0; i < count; ++i)
        ids[i] = newId();
}

static char* copyString(const char* s)
{
    char* c = (char*)Xmalloc(strlen(s) + 1);
    if (c)
        memcpy(c, s, strlen(s) + 1);
    return c;
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): libX11's XStringToKeysym (StrKeysym.c,
// reused) reads the names of the vendor keysyms Motif's translations use (osfActivate, osfCancel,
// osfUp ... ) from the file XKeysymDB: $XKEYSYMDB, else "XKeysymDB" in the current folder. Without
// it Motif's menus and text fields lose Escape, Return, the arrow keys. Unless XKEYSYMDB is set
// or the current folder has one, the XKeysymDB next to the program is used (the build copies it there).
static void findKeysymDB()
{
    if (!environmentValue("XKEYSYMDB").empty() || fileReadable("XKeysymDB"))
        return;
    std::string path = be::programDir() + "/XKeysymDB";
    if (fileReadable(path.c_str())) {
#ifdef _WIN32
        _putenv_s("XKEYSYMDB", path.c_str());
#else
        setenv("XKEYSYMDB", path.c_str(), 1);
#endif
    }
}

Display* XOpenDisplay(const char* display_name)
{
    // [patched] 3b-M3 (requested by Forrest Cowcat): more than one display. cowkit_x11 has one
    // "server", this process's own state, so a second XOpenDisplay gets a Display of its own that
    // sees the same windows, atoms and properties (Motif's drag-and-drop, DragBS.c, opens one to
    // make its lasting drag window on the root). Events are all queued on the first display.
    bool first = g.dpy == nullptr;
    if (first) {
        be::init();
        findKeysymDB();
    }
    Display* dpy = (Display*)Xcalloc(1, sizeof(Display));
    if (!dpy)
        return nullptr;
    if (first)
        g.dpy = dpy;
    ++g.displays;
    dpy->fd = -1;   // no connection: Xt's wait for input is patched to run the backend's event loop (3b-M2)
    dpy->proto_major_version = X_PROTOCOL;
    dpy->proto_minor_version = X_PROTOCOL_REVISION;
    // [patched] 0.37.17, requested by Forrest Cowcat: the window system the backend uses ("CowKit X11 (Win32)" with tier 3a)
    dpy->vendor = copyString((std::string("CowKit X11 (") + be::windowSystemName() + ")").c_str());
    dpy->release = COWKIT_X11_VENDOR_RELEASE;
    dpy->display_name = copyString(display_name && *display_name ? display_name : ":0");
    dpy->byte_order = LSBFirst;
    dpy->bitmap_unit = 32;
    dpy->bitmap_pad = 32;
    dpy->bitmap_bit_order = LSBFirst;
    dpy->nformats = 2;
    dpy->pixmap_format = (ScreenFormat*)Xcalloc(2, sizeof(ScreenFormat));
    dpy->pixmap_format[0].depth = 1;  dpy->pixmap_format[0].bits_per_pixel = 1;  dpy->pixmap_format[0].scanline_pad = 32;
    dpy->pixmap_format[1].depth = 24; dpy->pixmap_format[1].bits_per_pixel = 32; dpy->pixmap_format[1].scanline_pad = 32;
    dpy->default_screen = 0;
    dpy->nscreens = 1;
    dpy->motion_buffer = 256;
    dpy->max_request_size = 65535;
    dpy->bigreq_size = 4194303;
    dpy->min_keycode = 8;
    dpy->max_keycode = 255;
    dpy->resource_base = 0x00400000;
    dpy->resource_mask = 0x001fffff;
    dpy->resource_shift = 0;
    dpy->resource_alloc = allocId;
    dpy->idlist_alloc = allocIds;
    dpy->free_funcs = (_XFreeFuncRec*)Xcalloc(1, sizeof(_XFreeFuncRec));
    dpy->buffer = (char*)Xmalloc(BUFSIZE);
    dpy->bufptr = dpy->buffer;
    dpy->bufmax = dpy->buffer + BUFSIZE;
    dpy->last_req = dpy->buffer;
    dpy->flags = XlibDisplayNoXkb;   // XLookupString and friends use the core keyboard mapping
    dpy->lock_meaning = NoSymbol;
    dpy->next_event_serial_num = 1;
    for (int i = 0; i < 128; ++i) {
        dpy->event_vec[i] = _XUnknownWireEvent;
        dpy->wire_vec[i] = _XUnknownNativeEvent;
    }

    // the visual, the root window and the default colormap: made once, by the first display
    int sw = 1920, sh = 1080, mmw = 508, mmh = 286;
    be::screenSize(sw, sh, mmw, mmh);
    Win* root = win(g.root);
    if (first) {
        memset(&g.visual, 0, sizeof g.visual);
        g.visual.visualid = 0x21;
        g.visual.c_class = TrueColor;
        g.visual.red_mask = 0xff0000;
        g.visual.green_mask = 0x00ff00;
        g.visual.blue_mask = 0x0000ff;
        g.visual.bits_per_rgb = 8;
        g.visual.map_entries = 256;

        root = new Win;
        root->id = newId();
        root->w = sw;
        root->h = sh;
        root->visual = &g.visual;
        root->mapped = true;
        root->bgKind = BgPixel;
        g.root = root->id;
        g.wins[root->id] = root;
        g.defaultCmap = newId();
        root->cmap = g.defaultCmap;
    }

    Screen* sp = (Screen*)Xcalloc(1, sizeof(Screen));
    Depth* depths = (Depth*)Xcalloc(2, sizeof(Depth));
    depths[0].depth = 24; depths[0].nvisuals = 1; depths[0].visuals = &g.visual;
    depths[1].depth = 1;  depths[1].nvisuals = 0; depths[1].visuals = nullptr;
    sp->display = dpy;
    sp->root = root->id;
    sp->width = sw; sp->height = sh;
    sp->mwidth = mmw; sp->mheight = mmh;
    sp->ndepths = 2;
    sp->depths = depths;
    sp->root_depth = 24;
    sp->root_visual = &g.visual;
    sp->cmap = g.defaultCmap;
    sp->white_pixel = 0xffffff;
    sp->black_pixel = 0x000000;
    sp->max_maps = sp->min_maps = 1;
    sp->backing_store = NotUseful;
    sp->save_unders = False;
    sp->root_input_mask = 0;
    dpy->screens = sp;
    XGCValues v;
    v.foreground = sp->black_pixel;
    v.background = sp->white_pixel;
    sp->default_gc = XCreateGC(dpy, root->id, GCForeground | GCBackground, &v);

    XkbUseExtension(dpy, nullptr, nullptr);   // as libX11's XOpenDisplay: no XKB here (XKBUse.cpp)
    if (first)
        clipboardInit();   // [patched] qt3b_m4_01: the system clipboard's bridge window (core/clipboard.cpp)
    if (_XInitDisplayLock_fn)
        _XInitDisplayLock_fn(dpy);
    return dpy;
}

}  // extern "C"

namespace cowx11 {

void closeDisplayStruct(Display* dpy)
{
    if (_XFreeDisplayLock_fn)
        _XFreeDisplayLock_fn(dpy);
    if (dpy->screens) {
        if (dpy->screens[0].default_gc)
            XFreeGC(dpy, dpy->screens[0].default_gc);
        Xfree(dpy->screens[0].depths);
        Xfree(dpy->screens);
    }
    Xfree(dpy->pixmap_format);
    Xfree(dpy->vendor);
    Xfree(dpy->display_name);
    Xfree(dpy->buffer);
    Xfree(dpy->scratch_buffer);
    Xfree(dpy->free_funcs);
    Xfree(dpy);
}

}  // namespace cowx11
