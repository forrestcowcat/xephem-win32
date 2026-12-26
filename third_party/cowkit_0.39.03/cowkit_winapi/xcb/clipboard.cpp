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
// The CLIPBOARD selection (W6, CowKit 0.38.04).  In X the text stays with its program: others ask us for it, and it
// goes with us.  One unmapped window of our own owns it and gets the answers.
#include "../core/drawing.h"
#include "platform.h"
#include <cstdlib>
namespace yours::platform {
namespace {
xcb_window_t desk{};
xcb_atom_t clip, targets, utf, plain, any, mimeUtf, mimePlain, incr, place;
std::string mine;
bool have{};
void ready(const Link &l) {
    if (desk)
        return;
    desk = xcb_generate_id(l.c);
    uint32_t mask = XCB_EVENT_MASK_PROPERTY_CHANGE; // a long text comes in pieces
    xcb_create_window(l.c, XCB_COPY_FROM_PARENT, desk, l.screen->root, -9, -9, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                      l.screen->root_visual, XCB_CW_EVENT_MASK, &mask);
    clip = atom("CLIPBOARD");
    targets = atom("TARGETS");
    utf = atom("UTF8_STRING");
    plain = XCB_ATOM_STRING;
    any = atom("TEXT");
    mimeUtf = atom("text/plain;charset=utf-8");
    mimePlain = atom("text/plain");
    incr = atom("INCR");
    place = atom("YOURS_CLIPBOARD");
}
std::wstring wide(const std::string &s) {
    std::wstring out;
    for (size_t i = 0; i < s.size();) {
        auto b = static_cast<unsigned char>(s[i++]);
        int n = b < 0x80 ? 0 : b < 0xc0 ? -1 : b < 0xe0 ? 1 : b < 0xf0 ? 2 : b < 0xf8 ? 3 : -1;
        uint32_t v = n < 1 ? b : b & (0x3fu >> n);
        for (int k = 0; k < n; ++k) {
            if (i >= s.size() || (s[i] & 0xc0) != 0x80) {
                n = -1;
                break;
            }
            v = v << 6 | (static_cast<unsigned char>(s[i++]) & 0x3f);
        }
        out += n < 0 || v > 0x10ffff || (v >= 0xd800 && v < 0xe000) ? L'\xfffd' : wchar_t(v);
    }
    return out;
}
std::string latin(const std::string &s) {
    std::string out;
    for (auto c : wide(s))
        out += c < 256 ? char(c) : '?';
    return out;
}
void answer(const Link &l, const xcb_selection_request_event_t &q) {
    auto to = q.property ? q.property : q.target; // old programs name no property
    // The whole text in one request; the 64 bytes are the request's own
    auto most = size_t(xcb_get_maximum_request_length(l.c)) * 4 - 64;
    if (!have || q.selection != clip)
        to = XCB_ATOM_NONE;
    else if (q.target == targets) {
        xcb_atom_t list[]{targets, utf, mimeUtf, mimePlain, any, plain};
        xcb_change_property(l.c, XCB_PROP_MODE_REPLACE, q.requestor, to, XCB_ATOM_ATOM, 32, 6, list);
    } else if (q.target == utf || q.target == mimeUtf || q.target == mimePlain || q.target == any || q.target == plain) {
        auto s = q.target == plain ? latin(mine) : mine;
        if (s.size() > most) {
            missing("clipboard text longer than one X request");
            to = XCB_ATOM_NONE;
        } else
            xcb_change_property(l.c, XCB_PROP_MODE_REPLACE, q.requestor, to, q.target == any ? utf : q.target, 8,
                                uint32_t(s.size()), s.data());
    } else
        to = XCB_ATOM_NONE;
    union { xcb_selection_notify_event_t e; char room[32]; } u{};
    u.e.response_type = XCB_SELECTION_NOTIFY;
    u.e.time = q.time;
    u.e.requestor = q.requestor;
    u.e.selection = q.selection;
    u.e.target = q.target;
    u.e.property = to;
    xcb_send_event(l.c, 0, q.requestor, 0, u.room);
    xcb_flush(l.c);
}
// The property's bytes, which are taken away with it; its type
xcb_atom_t take(const Link &l, std::string &out) {
    auto r = xcb_get_property_reply(l.c, xcb_get_property(l.c, 1, desk, place, XCB_ATOM_ANY, 0, 0x1fffffff), nullptr);
    if (!r)
        return XCB_ATOM_NONE;
    auto type = r->type;
    out.append(static_cast<const char *>(xcb_get_property_value(r)), size_t(xcb_get_property_value_length(r)));
    std::free(r);
    return type;
}
bool ask(const Link &l, xcb_atom_t what, std::wstring &out) {
    xcb_delete_property(l.c, desk, place);
    xcb_convert_selection(l.c, desk, clip, what, place, l.time);
    auto g = waitFor([](const xcb_generic_event_t *g) {
        return (g->response_type & 0x7f) == XCB_SELECTION_NOTIFY &&
               reinterpret_cast<const xcb_selection_notify_event_t *>(g)->requestor == desk;
    }, 1000);
    if (!g)
        return false;
    bool given = reinterpret_cast<xcb_selection_notify_event_t *>(g)->property != XCB_ATOM_NONE;
    std::free(g);
    if (!given)
        return false;
    std::string s;
    auto type = take(l, s);
    if (type == incr) { // in pieces: each one is put there when we have deleted the one before; an empty one ends it
        s.clear();
        for (;;) {
            auto n = waitFor([](const xcb_generic_event_t *g) {
                auto p = reinterpret_cast<const xcb_property_notify_event_t *>(g);
                return (g->response_type & 0x7f) == XCB_PROPERTY_NOTIFY && p->window == desk && p->atom == place &&
                       p->state == XCB_PROPERTY_NEW_VALUE;
            }, 1000);
            if (!n)
                return false;
            std::free(n);
            auto before = s.size();
            type = take(l, s);
            if (s.size() == before)
                break;
        }
    }
    if (what == plain)
        for (auto c : s)
            out += wchar_t(static_cast<unsigned char>(c));
    else
        out = wide(s);
    return true;
}
} // namespace
void copyText(const std::wstring &s) {
    auto l = link();
    ready(l);
    mine = utf8(s);
    have = !s.empty();
    xcb_set_selection_owner(l.c, have ? desk : xcb_window_t(XCB_WINDOW_NONE), clip, l.time);
    xcb_flush(l.c);
}
std::wstring pasteText() {
    auto l = link();
    ready(l);
    auto r = xcb_get_selection_owner_reply(l.c, xcb_get_selection_owner(l.c, clip), nullptr);
    auto owner = r ? r->owner : xcb_window_t(XCB_WINDOW_NONE);
    std::free(r);
    if (owner == desk)
        return wide(mine);
    std::wstring s;
    if (owner && !ask(l, utf, s))
        ask(l, plain, s);
    return s;
}
bool clipboardEvent(const xcb_generic_event_t *g) {
    if (!desk)
        return false;
    switch (g->response_type & 0x7f) {
    case XCB_SELECTION_REQUEST:
        answer(link(), *reinterpret_cast<const xcb_selection_request_event_t *>(g));
        return true;
    case XCB_SELECTION_CLEAR: // another program has copied something
        have = false;
        mine.clear();
        return true;
    case XCB_SELECTION_NOTIFY: // an answer that came too late
    case XCB_PROPERTY_NOTIFY:
        return true;
    }
    return false;
}
void closeClipboard() { desk = 0; }
} // namespace yours::platform
