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
// props.cpp -- atoms, window properties and selections on cowkit_x11.
#include "cowx11.h"

namespace cowx11 {

// the predefined atoms of X.h / Xatom.h, 1 = PRIMARY ... 68 = WM_TRANSIENT_FOR
static const char* const predefinedAtoms[] = {
    "PRIMARY",
    "SECONDARY",
    "ARC",
    "ATOM",
    "BITMAP",
    "CARDINAL",
    "COLORMAP",
    "CURSOR",
    "CUT_BUFFER0",
    "CUT_BUFFER1",
    "CUT_BUFFER2",
    "CUT_BUFFER3",
    "CUT_BUFFER4",
    "CUT_BUFFER5",
    "CUT_BUFFER6",
    "CUT_BUFFER7",
    "DRAWABLE",
    "FONT",
    "INTEGER",
    "PIXMAP",
    "POINT",
    "RECTANGLE",
    "RESOURCE_MANAGER",
    "RGB_COLOR_MAP",
    "RGB_BEST_MAP",
    "RGB_BLUE_MAP",
    "RGB_DEFAULT_MAP",
    "RGB_GRAY_MAP",
    "RGB_GREEN_MAP",
    "RGB_RED_MAP",
    "STRING",
    "VISUALID",
    "WINDOW",
    "WM_COMMAND",
    "WM_HINTS",
    "WM_CLIENT_MACHINE",
    "WM_ICON_NAME",
    "WM_ICON_SIZE",
    "WM_NAME",
    "WM_NORMAL_HINTS",
    "WM_SIZE_HINTS",
    "WM_ZOOM_HINTS",
    "MIN_SPACE",
    "NORM_SPACE",
    "MAX_SPACE",
    "END_SPACE",
    "SUPERSCRIPT_X",
    "SUPERSCRIPT_Y",
    "SUBSCRIPT_X",
    "SUBSCRIPT_Y",
    "UNDERLINE_POSITION",
    "UNDERLINE_THICKNESS",
    "STRIKEOUT_ASCENT",
    "STRIKEOUT_DESCENT",
    "ITALIC_ANGLE",
    "X_HEIGHT",
    "QUAD_WIDTH",
    "WEIGHT",
    "POINT_SIZE",
    "RESOLUTION",
    "COPYRIGHT",
    "NOTICE",
    "FONT_NAME",
    "FAMILY_NAME",
    "FULL_NAME",
    "CAP_HEIGHT",
    "WM_CLASS",
    "WM_TRANSIENT_FOR"
};

static void initAtoms()
{
    if (!g.atomNames.empty())
        return;
    g.atomNames.push_back("");   // None
    for (const char* n : predefinedAtoms) {
        g.atoms[n] = (Atom)g.atomNames.size();
        g.atomNames.push_back(n);
    }
}

Atom internAtom(const char* name, bool onlyIfExists)
{
    initAtoms();
    if (!name)
        return None;
    auto it = g.atoms.find(name);
    if (it != g.atoms.end())
        return it->second;
    if (onlyIfExists)
        return None;
    Atom a = (Atom)g.atomNames.size();
    g.atomNames.push_back(name);
    g.atoms[name] = a;
    return a;
}

const char* atomName(Atom a)
{
    initAtoms();
    return a < g.atomNames.size() && a != None ? g.atomNames[a].c_str() : nullptr;
}

static void propertyNotify(Win* w, Atom prop, int state)
{
    if (!selects(w, PropertyChangeMask))
        return;
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xproperty.type = PropertyNotify;
    ev.xproperty.window = w->id;
    ev.xproperty.atom = prop;
    ev.xproperty.time = now();
    ev.xproperty.state = state;
    enqueue(ev);
}

void changeProperty(Win* w, Atom prop, Atom type, int format, int mode, const unsigned char* data, int nItems)
{
    if (format != 8 && format != 16 && format != 32) {
        error(BadValue, (XID)format, X_ChangeProperty);
        return;
    }
    Prop np;
    np.type = type;
    np.format = format;
    size_t bytes = (size_t)(nItems > 0 ? nItems : 0) * np.itemSize();
    std::vector<unsigned char> in(data, data + (data ? bytes : 0));
    auto it = w->props.find(prop);
    if (mode != PropModeReplace && it != w->props.end()) {
        Prop& old = it->second;
        if (old.type != type || old.format != format) {
            error(BadMatch, w->id, X_ChangeProperty);
            return;
        }
        if (mode == PropModeAppend)
            old.data.insert(old.data.end(), in.begin(), in.end());
        else
            old.data.insert(old.data.begin(), in.begin(), in.end());
    } else {
        np.data = std::move(in);
        w->props[prop] = std::move(np);
    }
    propertyNotify(w, prop, PropertyNewValue);
    propertyChanged(w, prop);
    clipboardPropertyChanged(w, prop);   // [patched] qt3b_m4_01: an INCR piece for the clipboard bridge
}

bool deleteProperty(Win* w, Atom prop)
{
    if (!w->props.erase(prop))
        return false;
    propertyNotify(w, prop, PropertyDelete);
    return true;
}

// [patched] qt3b_m4_01 (requested by Forrest Cowcat): from Xlib/SetSOwner.cpp, for the clipboard
// bridge (core/clipboard.cpp) too
void setSelectionOwner(Atom selection, Window owner, Time time)
{
    State::Sel& s = g.selections[selection];
    if (s.owner != None && s.owner != owner && win(s.owner)) {
        XEvent ev;
        memset(&ev, 0, sizeof ev);
        ev.xselectionclear.type = SelectionClear;
        ev.xselectionclear.window = s.owner;
        ev.xselectionclear.selection = selection;
        ev.xselectionclear.time = s.time;
        enqueue(ev);
    }
    s.owner = owner;
    s.time = time == CurrentTime ? now() : time;
    clipboardOwnerSet(selection, owner);
}

void ownerGone(Window w)
{
    for (auto& s : g.selections)
        if (s.second.owner == w)
            s.second.owner = None;
}

}  // namespace cowx11
