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
// keymap.cpp -- cowkit_x11's keyboard as X sees it: a US layout, two keysyms per keycode (plain,
// shifted), and the Latin-1 letters beyond ASCII on keycodes of their own, so that XLookupString
// (libX11's KeyBind.c, used as it is) turns key events into text as on X.
#include "cowx11.h"

#include <X11/keysym.h>

namespace cowx11 {

static const int minKeycode = 8, maxKeycode = 255, perCode = 2;
static std::vector<KeySym> table;   // (maxKeycode - minKeycode + 1) * perCode

static void add(KeySym plain, KeySym shifted)
{
    table.push_back(plain);
    table.push_back(shifted);
}

static void build()
{
    if (!table.empty())
        return;
    // keycode 8 first
    for (char c = 'a'; c <= 'z'; ++c)
        add((KeySym)c, (KeySym)(c - 'a' + 'A'));
    static const char pairs[][2] = { { '1', '!' }, { '2', '@' }, { '3', '#' }, { '4', '$' }, { '5', '%' },
        { '6', '^' }, { '7', '&' }, { '8', '*' }, { '9', '(' }, { '0', ')' }, { '-', '_' }, { '=', '+' },
        { '[', '{' }, { ']', '}' }, { '\\', '|' }, { ';', ':' }, { '\'', '"' }, { ',', '<' }, { '.', '>' },
        { '/', '?' }, { '`', '~' } };
    for (const auto& p : pairs)
        add((KeySym)(unsigned char)p[0], (KeySym)(unsigned char)p[1]);
    add(XK_space, NoSymbol);
    static const KeySym specials[][2] = {
        { XK_Return, NoSymbol }, { XK_BackSpace, NoSymbol }, { XK_Tab, XK_ISO_Left_Tab }, { XK_Escape, NoSymbol },
        { XK_Delete, NoSymbol }, { XK_Insert, NoSymbol }, { XK_Home, NoSymbol }, { XK_End, NoSymbol },
        { XK_Prior, NoSymbol }, { XK_Next, NoSymbol }, { XK_Left, NoSymbol }, { XK_Up, NoSymbol },
        { XK_Right, NoSymbol }, { XK_Down, NoSymbol },
        { XK_F1, NoSymbol }, { XK_F2, NoSymbol }, { XK_F3, NoSymbol }, { XK_F4, NoSymbol }, { XK_F5, NoSymbol },
        { XK_F6, NoSymbol }, { XK_F7, NoSymbol }, { XK_F8, NoSymbol }, { XK_F9, NoSymbol }, { XK_F10, NoSymbol },
        { XK_F11, NoSymbol }, { XK_F12, NoSymbol },
        { XK_Shift_L, NoSymbol }, { XK_Shift_R, NoSymbol }, { XK_Control_L, NoSymbol }, { XK_Control_R, NoSymbol },
        { XK_Alt_L, XK_Meta_L }, { XK_Alt_R, XK_Meta_R }, { XK_Caps_Lock, NoSymbol }, { XK_Num_Lock, NoSymbol },
        { XK_Super_L, NoSymbol }, { XK_Super_R, NoSymbol }, { XK_Menu, NoSymbol }, { XK_Print, NoSymbol },
        { XK_Pause, NoSymbol }, { XK_Scroll_Lock, NoSymbol }, { XK_Help, NoSymbol },
        { XK_KP_Enter, NoSymbol }, { XK_KP_Add, NoSymbol }, { XK_KP_Subtract, NoSymbol },
        { XK_KP_Multiply, NoSymbol }, { XK_KP_Divide, NoSymbol }, { XK_KP_Decimal, NoSymbol },
        { XK_KP_0, NoSymbol }, { XK_KP_1, NoSymbol }, { XK_KP_2, NoSymbol }, { XK_KP_3, NoSymbol },
        { XK_KP_4, NoSymbol }, { XK_KP_5, NoSymbol }, { XK_KP_6, NoSymbol }, { XK_KP_7, NoSymbol },
        { XK_KP_8, NoSymbol }, { XK_KP_9, NoSymbol } };
    for (const auto& s : specials)
        add(s[0], s[1]);
    // Latin-1 0xa0 .. 0xff: a letter with its capital (0xe0 .. 0xfe, but not 0xf7 the division sign)
    // on one keycode, every other character on its own
    for (KeySym k = 0xa0; k <= 0xff; ++k) {
        if (k >= 0xc0 && k <= 0xde && k != 0xd7)
            continue;   // capitals: with their small letter
        if (k >= 0xe0 && k <= 0xfe && k != 0xf7)
            add(k, k - 0x20);
        else
            add(k, NoSymbol);
    }
    while ((int)table.size() < (maxKeycode - minKeycode + 1) * perCode)
        add(NoSymbol, NoSymbol);
}

unsigned int keycodeOf(unsigned long keysym, bool& shifted)
{
    build();
    for (int col = 0; col < perCode; ++col)
        for (size_t i = (size_t)col; i < table.size(); i += perCode)
            if (table[i] == keysym && keysym != NoSymbol) {
                shifted = col == 1;
                return (unsigned int)(minKeycode + (int)(i / perCode));
            }
    shifted = false;
    return 0;
}

void keyboardMapping(int first, int count, int& per, std::vector<KeySym>& out)
{
    build();
    per = perCode;
    out.clear();
    for (int k = first; k < first + count; ++k)
        for (int c = 0; c < perCode; ++c)
            out.push_back((k >= minKeycode && k <= maxKeycode) ? table[(size_t)((k - minKeycode) * perCode + c)] : NoSymbol);
}

XModifierKeymap* modifierMapping()
{
    build();
    XModifierKeymap* m = (XModifierKeymap*)Xmalloc(sizeof(XModifierKeymap));
    if (!m)
        return nullptr;
    m->max_keypermod = 2;
    m->modifiermap = (KeyCode*)Xcalloc(8 * 2, sizeof(KeyCode));
    if (!m->modifiermap) {
        Xfree(m);
        return nullptr;
    }
    // Shift, Lock, Control, Mod1 (Alt), Mod2 (Num Lock), Mod3, Mod4 (Super), Mod5
    static const KeySym mods[8][2] = { { XK_Shift_L, XK_Shift_R }, { XK_Caps_Lock, NoSymbol },
        { XK_Control_L, XK_Control_R }, { XK_Alt_L, XK_Alt_R }, { XK_Num_Lock, NoSymbol },
        { NoSymbol, NoSymbol }, { XK_Super_L, XK_Super_R }, { NoSymbol, NoSymbol } };
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 2; ++j) {
            bool s;
            m->modifiermap[i * 2 + j] = (KeyCode)(mods[i][j] != NoSymbol ? keycodeOf(mods[i][j], s) : 0);
        }
    return m;
}

}  // namespace cowx11
