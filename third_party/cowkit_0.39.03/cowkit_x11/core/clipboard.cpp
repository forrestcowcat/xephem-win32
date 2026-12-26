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
// clipboard.cpp -- the system clipboard for cowkit_x11's selections (3b-M4, requested by Forrest
// Cowcat). X keeps no clipboard text of its own: the CLIPBOARD selection belongs to a window, and
// whoever wants the text asks that window's program for it (XConvertSelection). The windowing
// system's clipboard (Windows', through QClipboard) is another world, so cowkit_x11 joins the two
// the way an X server's clipboard bridge does (VcXsrv's in tier 2), but inside this process:
//
//   X -> system: when a window of ours takes CLIPBOARD, cowkit_x11 asks it for the text at once
//     (UTF8_STRING, else STRING; INCR for large text, as Xt sends anything over 256 KB) from a
//     window of its own, the bridge window, and puts the text on the system clipboard.
//   system -> X: when another program puts text on the system clipboard, the bridge window takes
//     CLIPBOARD (the old owner gets its SelectionClear, as on X), and answers every
//     XConvertSelection for it itself, from the system clipboard's text at that moment: TARGETS,
//     TIMESTAMP, UTF8_STRING, STRING, TEXT, and COMPOUND_TEXT when the text is Latin-1.
//
// PRIMARY is joined the same way only where the windowing system has a selection clipboard of
// its own (X11 / Wayland desktops); on Windows it stays between this program's windows (select,
// then the middle button), as with tier 2's X server.
//
// Everything that has to wait for the other side (the owner's answer, each INCR piece) is done
// in clipboardWork(), called each time the event loop looks for X events, so it never runs in the
// middle of the owner's own Xt calls.
#include "cowx11.h"

namespace cowx11 {

namespace {

struct Bridge {
    Atom selection = None;           // CLIPBOARD or PRIMARY
    int which = 0;                   // be:: clipboard: 0 the clipboard, 1 the selection
    bool wanted = false;             // an X window took it: ask it for the text
    bool asking = false;             // a SelectionRequest is out
    Atom asked = None;               // its target
    bool answered = false;           // its SelectionNotify came
    Atom answerProp = None;          // the property it names (None: refused)
    bool incr = false;               // the text comes in INCR pieces
    bool pieceReady = false;         // a piece is in the property
    std::string data;                // what came so far
    Atom dataType = None;
    Time started = 0;                // for giving up on an owner that never answers
};

Window bridgeWin = None;
Atom propAtom[2] = { None, None };   // where each selection's text is put on the bridge window
Bridge bridges[2];
int nBridges = 0;

Atom atom(const char* name) { return internAtom(name, false); }

// UTF-8 -> Latin-1; false (and '?' for each) where a character is not in Latin-1
bool utf8ToLatin1(const std::string& in, std::string& out)
{
    bool all = true;
    out.clear();
    for (size_t i = 0; i < in.size();) {
        unsigned char c = (unsigned char)in[i];
        unsigned long cp;
        int n;
        if (c < 0x80) { cp = c; n = 1; }
        else if ((c & 0xe0) == 0xc0) { cp = c & 0x1f; n = 2; }
        else if ((c & 0xf0) == 0xe0) { cp = c & 0x0f; n = 3; }
        else if ((c & 0xf8) == 0xf0) { cp = c & 0x07; n = 4; }
        else { cp = '?'; n = 1; }
        for (int k = 1; k < n; ++k)
            cp = (i + (size_t)k < in.size()) ? (cp << 6) | ((unsigned char)in[i + (size_t)k] & 0x3f) : '?';
        i += (size_t)n;
        if (cp > 0xff) {
            out += '?';
            all = false;
        } else {
            out += (char)cp;
        }
    }
    return all;
}

std::string latin1ToUtf8(const std::string& in)
{
    std::string out;
    for (unsigned char c : in) {
        if (c < 0x80) {
            out += (char)c;
        } else {
            out += (char)(0xc0 | (c >> 6));
            out += (char)(0x80 | (c & 0x3f));
        }
    }
    return out;
}

Bridge* bridgeOf(Atom selection)
{
    for (int i = 0; i < nBridges; ++i)
        if (bridges[i].selection == selection)
            return &bridges[i];
    return nullptr;
}

void finishFetch(Bridge& b)
{
    if (!b.data.empty() || b.dataType != None) {
        std::string utf8 = b.dataType == atom("UTF8_STRING") ? b.data : latin1ToUtf8(b.data);
        be::setClipboardText(b.which, utf8);
    }
    b.asking = b.answered = b.incr = b.pieceReady = false;
    b.data.clear();
    b.dataType = None;
    if (Win* w = win(bridgeWin))
        deleteProperty(w, propAtom[b.which]);
}

void ask(Bridge& b, Atom target)
{
    auto it = g.selections.find(b.selection);
    if (it == g.selections.end() || !win(it->second.owner) || it->second.owner == bridgeWin) {
        b.asking = false;
        return;
    }
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xselectionrequest.type = SelectionRequest;
    ev.xselectionrequest.owner = it->second.owner;
    ev.xselectionrequest.requestor = bridgeWin;
    ev.xselectionrequest.selection = b.selection;
    ev.xselectionrequest.target = target;
    ev.xselectionrequest.property = propAtom[b.which];
    ev.xselectionrequest.time = CurrentTime;
    b.asking = true;
    b.asked = target;
    b.answered = false;
    b.incr = false;
    b.pieceReady = false;
    b.data.clear();
    b.dataType = None;
    b.started = now();
    enqueue(ev);
}

}  // namespace

void clipboardInit()
{
    if (bridgeWin != None)
        return;
    Win* root = win(g.root);
    if (!root)
        return;
    Win* w = createWindow(root, -10, -10, 1, 1, 0, 0, true, nullptr);   // InputOnly, never mapped
    if (!w)
        return;
    bridgeWin = w->id;
    propAtom[0] = atom("_COWKIT_X11_CLIPBOARD");
    propAtom[1] = atom("_COWKIT_X11_PRIMARY");
    bridges[0].selection = atom("CLIPBOARD");
    bridges[0].which = 0;
    nBridges = 1;
    if (be::clipboardHasSelection()) {
        bridges[1].selection = XA_PRIMARY;
        bridges[1].which = 1;
        nBridges = 2;
    }
    // text already on the system clipboard (copied before this program started): ours to give
    for (int i = 0; i < nBridges; ++i) {
        std::string text;
        if (be::clipboardText(bridges[i].which, text))
            setSelectionOwner(bridges[i].selection, bridgeWin, now());
    }
}

Window clipboardBridgeWindow()
{
    return bridgeWin;
}

void clipboardOwnerSet(Atom selection, Window owner)
{
    Bridge* b = bridgeOf(selection);
    if (!b || owner == bridgeWin)
        return;
    if (owner == None || !win(owner)) {
        b->wanted = false;
        return;
    }
    b->wanted = true;   // clipboardWork asks it, once the owner's own calls are over
}

void systemClipboardChanged(int which)
{
    for (int i = 0; i < nBridges; ++i)
        if (bridges[i].which == which) {
            Bridge& b = bridges[i];
            b.wanted = false;
            b.asking = b.answered = b.incr = b.pieceReady = false;
            std::string text;
            if (be::clipboardText(which, text))
                setSelectionOwner(b.selection, bridgeWin, now());
        }
}

bool clipboardEvent(const XEvent& ev)
{
    if (bridgeWin == None)
        return false;
    if (ev.type == SelectionNotify && ev.xselection.requestor == bridgeWin) {
        if (Bridge* b = bridgeOf(ev.xselection.selection))
            if (b->asking) {
                b->answered = true;
                b->answerProp = ev.xselection.property;
            }
        return true;    // nobody else has to see it
    }
    if (ev.type == SelectionClear && ev.xselectionclear.window == bridgeWin)
        return true;
    if (ev.type == SelectionRequest && ev.xselectionrequest.owner == bridgeWin)
        return true;    // answered in XConvertSelection already
    return false;
}

void clipboardPropertyChanged(Win* w, Atom prop)
{
    if (!w || w->id != bridgeWin)
        return;
    for (int i = 0; i < nBridges; ++i)
        if (prop == propAtom[bridges[i].which] && bridges[i].incr)
            bridges[i].pieceReady = true;
}

void clipboardWork()
{
    Win* bw = win(bridgeWin);
    if (!bw)
        return;
    Atom utf8 = atom("UTF8_STRING"), incrAtom = atom("INCR");
    for (int i = 0; i < nBridges; ++i) {
        Bridge& b = bridges[i];
        Atom prop = propAtom[b.which];
        if (b.wanted && !b.asking) {
            b.wanted = false;
            ask(b, utf8);
            continue;
        }
        if (!b.asking)
            continue;
        if (b.answered && !b.incr) {
            b.answered = false;
            if (b.answerProp == None) {             // refused: try STRING once, then give up
                if (b.asked == utf8)
                    ask(b, XA_STRING);
                else
                    b.asking = false;
                continue;
            }
            auto it = bw->props.find(b.answerProp);
            if (it == bw->props.end()) {
                b.asking = false;
                continue;
            }
            if (it->second.type == incrAtom) {      // INCR: deleting the property asks for each piece
                b.incr = true;
                b.started = now();
                deleteProperty(bw, b.answerProp);
                continue;
            }
            b.dataType = it->second.type;
            b.data.assign(it->second.data.begin(), it->second.data.end());
            finishFetch(b);
            continue;
        }
        if (b.incr && b.pieceReady) {
            b.pieceReady = false;
            auto it = bw->props.find(prop);
            if (it == bw->props.end())
                continue;
            if (it->second.data.empty()) {           // the empty piece: all there
                finishFetch(b);
                continue;
            }
            b.dataType = it->second.type;
            b.data.append(it->second.data.begin(), it->second.data.end());
            b.started = now();
            deleteProperty(bw, prop);
            continue;
        }
        if (now() - b.started > 5000) {             // an owner that never answers
            b.asking = b.incr = b.answered = b.pieceReady = false;
            b.data.clear();
        }
    }
}

bool clipboardConvert(Atom selection, Atom target, Atom property, Window requestor, Time time)
{
    Bridge* b = bridgeOf(selection);
    if (!b || bridgeWin == None)
        return false;
    auto it = g.selections.find(selection);
    if (it == g.selections.end() || it->second.owner != bridgeWin)
        return false;
    Win* rw = win(requestor);
    if (!rw)
        return true;
    if (property == None)
        property = target;                          // ICCCM: an old client's request
    std::string utf8text;
    bool have = be::clipboardText(b->which, utf8text);
    std::string latin1;
    bool isLatin1 = utf8ToLatin1(utf8text, latin1);
    Atom utf8 = atom("UTF8_STRING"), targets = atom("TARGETS"), timestamp = atom("TIMESTAMP"),
         text = atom("TEXT"), ctext = atom("COMPOUND_TEXT");
    bool done = false;
    if (have) {
        if (target == targets) {
            std::vector<long> list = { (long)targets, (long)timestamp, (long)utf8, (long)XA_STRING, (long)text };
            if (isLatin1)
                list.push_back((long)ctext);
            changeProperty(rw, property, XA_ATOM, 32, PropModeReplace, (const unsigned char*)list.data(), (int)list.size());
            done = true;
        } else if (target == timestamp) {
            long t = (long)it->second.time;
            changeProperty(rw, property, XA_INTEGER, 32, PropModeReplace, (const unsigned char*)&t, 1);
            done = true;
        } else if (target == utf8 || (target == text && !isLatin1)) {
            changeProperty(rw, property, utf8, 8, PropModeReplace, (const unsigned char*)utf8text.data(), (int)utf8text.size());
            done = true;
        } else if (target == XA_STRING || target == text || (target == ctext && isLatin1)) {
            // Latin-1 bytes are COMPOUND_TEXT as they are (its starting state: ASCII left, Latin-1 right)
            Atom type = target == ctext ? ctext : XA_STRING;
            changeProperty(rw, property, type, 8, PropModeReplace, (const unsigned char*)latin1.data(), (int)latin1.size());
            done = true;
        }
    }
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xselection.type = SelectionNotify;
    ev.xselection.send_event = True;
    ev.xselection.requestor = requestor;
    ev.xselection.selection = selection;
    ev.xselection.target = target;
    ev.xselection.property = done ? property : None;
    ev.xselection.time = time;
    enqueue(ev);
    return true;
}

}  // namespace cowx11
