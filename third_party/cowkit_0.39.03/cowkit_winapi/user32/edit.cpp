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
// The EDIT control (W6, CowKit 0.38.04).  One string with \r\n between the paragraphs, as Windows gives it out, and a
// table of the lines shown.  A change lays out only its own paragraph and the ones beside it: XEphem's lists and logs are long.
#include "controls.h"
#include <climits>
#include <cwctype>
namespace yours {
struct Line {
    int start, len; // without the \r\n
    bool soft;      // broken here only because the window is narrow
    int width;      // -1: not measured yet
};
struct EditState {
    std::wstring text;
    std::vector<Line> lines{{0, 0, false, 0}};
    int anchor{}, caret{}, top{}, left{}, want{-1};
    int height{16}, average{7}, marginLeft{}, marginRight{}, wheel{};
    UINT limit{30000};
    wchar_t mask{};
    bool modified{}, dragging{}, lit{};
    // One step, as Windows' own: undo and undo again
    struct { int at{-1}, added{}; std::wstring removed; bool typing{}; } undo;
};
namespace {
constexpr UINT_PTR blink = 0xe017;
struct Ruler { // a DC only to measure with
    HDC d;
    HGDIOBJ old{};
    explicit Ruler(HFONT f) : d(CreateCompatibleDC(nullptr)) { if (f) old = SelectObject(d, f); }
    ~Ruler() { if (old) SelectObject(d, old); DeleteDC(d); }
    Ruler(const Ruler &) = delete;
    Ruler &operator=(const Ruler &) = delete;
};
bool multi(const Ref &w) { return w->style & ES_MULTILINE; }
bool wraps(const Ref &w) { return multi(w) && !(w->style & (ES_AUTOHSCROLL | WS_HSCROLL)); }
bool bordered(const Ref &w) { return (w->style & WS_BORDER) || (w->ex & WS_EX_CLIENTEDGE); }
bool fixedText(const Ref &w) { return w->style & ES_READONLY; }
// Where the text is.  The border is drawn inside the client area here, so 1 more than nothing
RECT area(const Ref &w, const EditState &e) {
    auto r = client(w->id);
    int b = bordered(w);
    r = {r.left + 2 * b + e.marginLeft, r.top + (multi(w) ? b : 2 * b), r.right - 2 * b - e.marginRight, r.bottom - b};
    r.right = std::max(r.left, r.right);
    r.bottom = std::max(r.top, r.bottom);
    return r;
}
int rows(const Ref &w, const EditState &e) {
    auto r = area(w, e);
    return std::max(1, int(r.bottom - r.top) / e.height);
}
int plain(HDC d, const std::wstring &s) {
    SIZE z{};
    return !s.empty() && GetTextExtentPoint32W(d, s.c_str(), int(s.size()), &z) ? z.cx : 0;
}
// Runs between tabs; put(piece, x) for each; the end's x comes back.  Tab stops: every 8 average letters
template<class Put> int runs(HDC d, const EditState &e, int at, int len, Put put) {
    if (e.mask) {
        std::wstring s(size_t(len), e.mask);
        put(s, 0);
        return plain(d, s);
    }
    int x = 0, end = at + len;
    while (at < end) {
        auto tab = e.text.find(L'\t', size_t(at));
        int stop = tab == e.text.npos || int(tab) > end ? end : int(tab);
        auto s = e.text.substr(size_t(at), size_t(stop - at));
        put(s, x);
        x += plain(d, s);
        if (stop < end)
            x = (x / (8 * e.average) + 1) * 8 * e.average;
        at = stop + 1;
    }
    return x;
}
int advance(HDC d, const EditState &e, int at, int len) {
    return runs(d, e, at, len, [](const std::wstring &, int) {});
}
// The most letters that fit into room
int fitting(HDC d, const EditState &e, int at, int len, int room) {
    int lo = 0, hi = std::min(len, 64);
    while (hi < len && advance(d, e, at, hi) <= room) { // a paragraph can be much longer than a window is wide
        lo = hi;
        hi = std::min(len, hi * 2);
    }
    while (lo < hi) {
        int mid = lo + (hi - lo + 1) / 2;
        if (advance(d, e, at, mid) <= room)
            lo = mid;
        else
            hi = mid - 1;
    }
    return lo;
}
// The lines of the paragraph at pos go to out; the next paragraph's start, or -1 after the last
int paragraph(HDC d, const EditState &e, int pos, int room, bool many, std::vector<Line> &out) {
    auto found = many ? e.text.find(L"\r\n", size_t(pos)) : e.text.npos;
    int stop = found == e.text.npos ? int(e.text.size()) : int(found);
    for (int s = pos;;) {
        int n = stop - s, fits = room > 0 && n ? fitting(d, e, s, n, room) : n;
        if (fits == n) {
            out.push_back({s, n, false, -1});
            break;
        }
        int cut = std::max(1, fits);
        if (e.text[size_t(s + cut)] != L' ') {
            int k = cut;
            while (k && e.text[size_t(s + k - 1)] != L' ')
                --k;
            if (k)
                cut = k;
        }
        while (s + cut < stop && e.text[size_t(s + cut)] == L' ') // blanks may stand out at the end
            ++cut;
        bool more = s + cut < stop;
        out.push_back({s, cut, more, -1});
        s += cut;
        if (!more)
            break;
    }
    return found == e.text.npos ? -1 : stop + 2;
}
int roomToWrap(const Ref &w, const EditState &e) {
    if (!wraps(w))
        return 0;
    auto r = area(w, e);
    return std::max(1, int(r.right - r.left) - 1);
}
void layout(const Ref &w, EditState &e) {
    Ruler m(w->control->font);
    e.lines.clear();
    for (int pos = 0; pos >= 0;)
        pos = paragraph(m.d, e, pos, roomToWrap(w, e), multi(w), e.lines);
}
int lineOf(const EditState &e, int pos) {
    auto i = std::upper_bound(e.lines.begin(), e.lines.end(), pos, [](int p, const Line &l) { return p < l.start; });
    return std::max(0, int(i - e.lines.begin()) - 1);
}
// Text and lines only.  One paragraph more on each side: a change can make or break a \r\n at its edges
void splice(const Ref &w, EditState &e, int a, int b, const std::wstring &s) {
    int first = lineOf(e, a), last = lineOf(e, b), n = int(e.lines.size());
    auto head = [&](int i) { while (i && e.lines[size_t(i - 1)].soft) --i; return i; };
    auto tail = [&](int i) { while (i + 1 < n && e.lines[size_t(i)].soft) ++i; return i + 1; };
    first = head(first);
    if (first)
        first = head(first - 1);
    last = tail(last);
    if (last < n)
        last = tail(last);
    int from = e.lines[size_t(first)].start, delta = int(s.size()) - (b - a);
    int until = last < n ? e.lines[size_t(last)].start + delta : INT_MAX;
    e.text.replace(size_t(a), size_t(b - a), s);
    std::vector<Line> fresh;
    Ruler m(w->control->font);
    for (int pos = from; pos >= 0 && pos < until;)
        pos = paragraph(m.d, e, pos, roomToWrap(w, e), multi(w), fresh);
    for (int i = last; i < n; ++i)
        e.lines[size_t(i)].start += delta;
    e.lines.erase(e.lines.begin() + first, e.lines.begin() + last);
    e.lines.insert(e.lines.begin() + first, fresh.begin(), fresh.end());
}
int widest(const Ref &w, EditState &e) {
    Ruler m(w->control->font);
    int most = 0;
    for (auto &l : e.lines) {
        if (l.width < 0)
            l.width = advance(m.d, e, l.start, l.len);
        most = std::max(most, l.width);
    }
    return most;
}
// ES_CENTER, ES_RIGHT: how far a line shorter than the window is moved
int shift(HDC d, const Ref &w, const EditState &e, const Line &l) {
    auto how = w->style & (ES_CENTER | ES_RIGHT);
    if (!how)
        return 0;
    auto r = area(w, e);
    int spare = int(r.right - r.left) - 1 - advance(d, e, l.start, l.len);
    return std::max(0, how & ES_CENTER ? spare / 2 : spare);
}
POINT place(const Ref &w, const EditState &e, int pos) {
    Ruler m(w->control->font);
    int i = lineOf(e, pos);
    auto &l = e.lines[size_t(i)];
    auto r = area(w, e);
    int in = std::clamp(pos - l.start, 0, l.len);
    return {int(r.left) - e.left + shift(m.d, w, e, l) + advance(m.d, e, l.start, in),
            int(r.top) + (i - e.top) * e.height};
}
int inLine(const Ref &w, const EditState &e, int line, int x) { // x: the control's; the nearest gap between letters
    Ruler m(w->control->font);
    auto &l = e.lines[size_t(line)];
    x -= int(area(w, e).left) - e.left + shift(m.d, w, e, l);
    int k = fitting(m.d, e, l.start, l.len, std::max(0, x));
    if (k < l.len) {
        int a = advance(m.d, e, l.start, k), b = advance(m.d, e, l.start, k + 1);
        if (x - a > b - x)
            ++k;
    }
    if (l.soft && k == l.len && k) // that gap belongs to the next line
        --k;
    return l.start + k;
}
int hit(const Ref &w, const EditState &e, int x, int y) {
    int dy = y - int(area(w, e).top), line = e.top + (dy < 0 ? -1 : dy / e.height);
    return inLine(w, e, std::clamp(line, 0, int(e.lines.size()) - 1), x);
}
void bars(const Ref &w, EditState &e) {
    auto r = area(w, e);
    int page = rows(w, e), room = int(r.right - r.left);
    e.top = std::clamp(e.top, 0, std::max(0, int(e.lines.size()) - page));
    auto set = [&](int axis, int size, int seen, int pos) {
        auto &s = w->bars[axis];
        s.nMin = 0;
        s.nMax = std::max(0, size - 1);
        s.nPage = UINT(std::clamp(seen, 1, std::max(1, size)));
        s.nPos = pos;
        if (!w->thumbDrag || w->scrollAxis != axis)
            s.nTrackPos = pos;
    };
    set(SB_VERT, int(e.lines.size()), page, e.top);
    if (w->style & WS_HSCROLL) {
        int size = widest(w, e) + 2; // 2: the caret behind the last letter
        e.left = std::clamp(e.left, 0, std::max(0, size - room));
        set(SB_HORZ, size, room, e.left);
    } else
        w->bars[SB_HORZ].nPos = e.left;
    if (w->style & (WS_VSCROLL | WS_HSCROLL))
        paintScroll(w->id);
}
void reveal(const Ref &w, EditState &e) {
    int line = lineOf(e, e.caret), page = rows(w, e);
    if (line < e.top)
        e.top = line;
    if (line >= e.top + page)
        e.top = line - page + 1;
    if (!wraps(w)) {
        auto r = area(w, e);
        int room = int(r.right - r.left), x = int(place(w, e, e.caret).x - r.left);
        if (x < 0)
            e.left = std::max(0, e.left + x - room / 4);
        else if (x > room - 1)
            e.left += x - room + 1;
    }
    bars(w, e);
    e.lit = true;
    redraw(w->id);
}
void select(const Ref &w, EditState &e, int pos, bool extend) {
    e.caret = std::clamp(pos, 0, int(e.text.size()));
    if (!extend)
        e.anchor = e.caret;
    e.undo.typing = false;
    reveal(w, e);
}
// The one way the text changes, but for WM_SETTEXT
void change(const Ref &w, EditState &e, int a, int b, const std::wstring &s, bool typing, bool keep) {
    auto h = w->id;
    auto &u = e.undo;
    if (!keep)
        u = {};
    else if (typing && u.typing && a == b && u.at + u.added == a)
        u.added += int(s.size());
    else {
        u.at = a;
        u.added = int(s.size());
        u.removed = e.text.substr(size_t(a), size_t(b - a));
        u.typing = typing;
    }
    splice(w, e, a, b, s);
    e.anchor = e.caret = a + int(s.size());
    e.modified = true;
    e.want = -1;
    notify(h, EN_UPDATE);
    if (!get(h))
        return;
    reveal(w, e);
    notify(h, EN_CHANGE);
}
// Typed, pasted or EM_REPLACESEL: what the control's limits leave of it
void insert(const Ref &w, EditState &e, std::wstring s, bool typing, bool keep) {
    int a = std::min(e.anchor, e.caret), b = std::max(e.anchor, e.caret);
    bool full = false;
    if (w->style & ES_UPPERCASE)
        for (auto &c : s) c = wchar_t(std::towupper(wint_t(c)));
    if (w->style & ES_LOWERCASE)
        for (auto &c : s) c = wchar_t(std::towlower(wint_t(c)));
    size_t rest = e.text.size() - size_t(b - a), space = e.limit > rest ? e.limit - rest : 0;
    if (s.size() > space) {
        s.resize(space);
        if (!s.empty() && s.back() == L'\r')
            s.pop_back();
        full = true;
    }
    if (!multi(w) && !(w->style & ES_AUTOHSCROLL) && !s.empty()) { // no more than the window shows
        EditState t;
        t.text = e.text;
        t.text.replace(size_t(a), size_t(b - a), s);
        t.mask = e.mask;
        t.average = e.average;
        Ruler m(w->control->font);
        auto r = area(w, e);
        if (advance(m.d, t, 0, int(t.text.size())) >= r.right - r.left) {
            s.clear();
            full = true;
        }
    }
    if (full && s.empty() && a == b) {
        notify(w->id, EN_MAXTEXT);
        return;
    }
    change(w, e, a, b, s, typing, keep);
    if (full && get(w->id))
        notify(w->id, EN_MAXTEXT);
}
bool copy(const Ref &w, const EditState &e) {
    int a = std::min(e.anchor, e.caret), b = std::max(e.anchor, e.caret);
    if (a == b || e.mask || !OpenClipboard(w->id))
        return false;
    auto g = GlobalAlloc(GMEM_MOVEABLE, size_t(b - a + 1) * sizeof(wchar_t));
    if (auto p = g ? static_cast<wchar_t *>(GlobalLock(g)) : nullptr) {
        e.text.copy(p, size_t(b - a), size_t(a));
        p[b - a] = 0;
        GlobalUnlock(g);
        EmptyClipboard();
        if (!SetClipboardData(CF_UNICODETEXT, g))
            GlobalFree(g);
    }
    CloseClipboard();
    return true;
}
void paste(const Ref &w, EditState &e) {
    std::wstring s;
    if (!OpenClipboard(w->id))
        return;
    auto g = HGLOBAL(GetClipboardData(CF_UNICODETEXT));
    if (auto p = g ? static_cast<const wchar_t *>(GlobalLock(g)) : nullptr) {
        s = p;
        GlobalUnlock(g);
    }
    CloseClipboard();
    if (!multi(w)) // the first line only
        s.erase(std::min(s.size(), s.find_first_of(L"\r\n")));
    if (!s.empty())
        insert(w, e, s, false, true);
}
bool undo(const Ref &w, EditState &e) {
    if (e.undo.at < 0)
        return false;
    int at = e.undo.at;
    auto back = e.undo.removed;
    change(w, e, at, at + e.undo.added, back, false, true);
    if (get(w->id) && !back.empty()) {
        e.anchor = at;
        redraw(w->id);
    }
    return true;
}
int before(const Ref &w, const EditState &e, int p) {
    return p > 1 && multi(w) && !e.text.compare(size_t(p - 2), 2, L"\r\n") ? p - 2 : std::max(0, p - 1);
}
int behind(const Ref &w, const EditState &e, int p) {
    return multi(w) && !e.text.compare(size_t(p), 2, L"\r\n") ? p + 2 : std::min(int(e.text.size()), p + 1);
}
bool blank(wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; }
int word(const EditState &e, int p, bool forward) {
    int n = int(e.text.size());
    if (forward) {
        while (p < n && !blank(e.text[size_t(p)])) ++p;
        while (p < n && blank(e.text[size_t(p)])) ++p;
    } else {
        while (p && blank(e.text[size_t(p - 1)])) --p;
        while (p && !blank(e.text[size_t(p - 1)])) --p;
    }
    return p;
}
void paintEdit(const Ref &w, EditState &e, HDC d) {
    auto h = w->id;
    bool grey = fixedText(w) || !IsWindowEnabled(h);
    auto brush = HBRUSH(SendMessageW(w->parent, grey ? WM_CTLCOLORSTATIC : WM_CTLCOLOREDIT, WPARAM(d), LPARAM(h)));
    if (!get(h))
        return;
    if (!brush)
        brush = GetSysColorBrush(grey ? COLOR_BTNFACE : COLOR_WINDOW);
    auto all = client(h), r = area(w, e);
    FillRect(d, &all, brush);
    if (bordered(w))
        outline(d, all, 0x808080);
    SaveDC(d);
    IntersectClipRect(d, r.left, r.top, r.right, r.bottom);
    auto ink = SetTextColor(d, 0);
    bool mine = GetFocus() == h;
    int a = std::min(e.anchor, e.caret), b = std::max(e.anchor, e.caret);
    if (!mine && !(w->style & ES_NOHIDESEL))
        a = b = 0;
    int y = int(r.top);
    for (int i = e.top; i < int(e.lines.size()) && y < r.bottom; ++i, y += e.height) {
        auto &l = e.lines[size_t(i)];
        int x0 = int(r.left) - e.left + shift(d, w, e, l), end = l.start + l.len;
        auto part = [&](int from, int to, bool chosen) {
            from = std::max(from, l.start);
            to = std::min(to, end);
            if (from >= to)
                return;
            int x = x0 + advance(d, e, l.start, from - l.start);
            if (chosen)
                fill(d, {x, y, x0 + advance(d, e, l.start, to - l.start), y + e.height}, GetSysColor(COLOR_HIGHLIGHT));
            SetTextColor(d, chosen ? GetSysColor(COLOR_HIGHLIGHTTEXT) : ink);
            // Tabs count from the line's start
            if (from > l.start && !e.mask && e.text.find(L'\t', size_t(l.start)) < size_t(to)) {
                SaveDC(d);
                IntersectClipRect(d, x, y, x0 + advance(d, e, l.start, to - l.start), y + e.height);
                runs(d, e, l.start, to - l.start,
                     [&](const std::wstring &s, int at) { TextOutW(d, x0 + at, y, s.c_str(), int(s.size())); });
                RestoreDC(d, -1);
                return;
            }
            runs(d, e, from, to - from,
                 [&](const std::wstring &s, int at) { TextOutW(d, x + at, y, s.c_str(), int(s.size())); });
        };
        part(l.start, a, false);
        part(a, b, true);
        part(std::max(b, l.start), end, false);
    }
    if (mine && e.lit) {
        auto p = place(w, e, e.caret);
        fill(d, {p.x, p.y, p.x + 1, p.y + e.height}, ink);
    }
    RestoreDC(d, -1);
}
void menu(const Ref &w, EditState &e, POINT at) {
    auto h = w->id;
    bool chosen = e.anchor != e.caret, open = !fixedText(w);
    auto m = CreatePopupMenu();
    auto add = [&](UINT id, LPCWSTR s, bool on) { AppendMenuW(m, on ? MF_STRING : MF_STRING | MF_GRAYED, id, s); };
    add(WM_UNDO, L"&Undo", open && e.undo.at >= 0);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    add(WM_CUT, L"Cu&t", open && chosen && !e.mask);
    add(WM_COPY, L"&Copy", chosen && !e.mask);
    add(WM_PASTE, L"&Paste", open && IsClipboardFormatAvailable(CF_UNICODETEXT));
    add(WM_CLEAR, L"&Delete", open && chosen);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    add(EM_SETSEL, L"Select &All", !e.text.empty());
    auto what = UINT(TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, at.x, at.y, 0, h, nullptr));
    DestroyMenu(m);
    if (what && get(h))
        SendMessageW(h, what, 0, what == EM_SETSEL ? -1 : 0);
}
void vertical(const Ref &w, EditState &e, int top) {
    int old = e.top;
    e.top = top;
    bars(w, e);
    if (e.top != old) {
        redraw(w->id);
        notify(w->id, EN_VSCROLL);
    }
}
} // namespace
bool wantsText(HWND h) {
    auto w = get(h);
    return GetPropW(h, L"YOURS.WantsText") || (w && w->control && w->control->edit && !fixedText(w));
}
bool caretBox(HWND h, RECT *r) {
    auto w = get(h);
    if (!w || !w->control || !w->control->edit)
        return false;
    auto p = place(w, *w->control->edit, w->control->edit->caret);
    MapWindowPoints(h, GetAncestor(h, GA_ROOT), &p, 1);
    *r = {p.x, p.y, p.x + 1, p.y + w->control->edit->height};
    return true;
}
LRESULT editProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &c, HDC d) {
    auto w = get(h);
    auto font = [&](EditState &e) {
        Ruler r(c.font);
        TEXTMETRICW t{};
        if (GetTextMetricsW(r.d, &t)) {
            e.height = std::max(1, int(t.tmHeight));
            e.average = std::max(1, int(t.tmAveCharWidth));
        }
        layout(w, e);
    };
    if (m == WM_NCCREATE) {
        c.edit = std::make_shared<EditState>();
        c.edit->text = w->title;
        w->title.clear();
        if (w->style & ES_PASSWORD)
            c.edit->mask = L'*';
        font(*c.edit);
        return TRUE;
    }
    auto &e = *c.edit;
    if (d) {
        paintEdit(w, e, d);
        return 0;
    }
    const int size = int(e.text.size()), lo = std::min(e.anchor, e.caret), hi = std::max(e.anchor, e.caret);
    const bool open = !fixedText(w);
    auto held = [](int k) { return GetKeyState(k) < 0; };
    switch (m) {
    case WM_SETFONT:
        font(e);
        bars(w, e);
        if (b)
            redraw(h);
        return 0;
    case WM_SIZE:
        if (wraps(w))
            layout(w, e);
        bars(w, e);
        redraw(h);
        return 0;
    case WM_SETTEXT: {
        std::wstring s = b ? LPCWSTR(b) : L"";
        bool same = s == e.text;
        e.text = std::move(s);
        e.anchor = e.caret = e.top = e.left = 0;
        e.want = -1;
        e.undo = {};
        e.modified = false;
        if (!same)
            layout(w, e);
        if (!multi(w))
            notify(h, EN_UPDATE);
        if (!get(h))
            return TRUE;
        bars(w, e);
        redraw(h);
        if (!multi(w)) // a multi-line control says nothing here
            notify(h, EN_CHANGE);
        return TRUE;
    }
    case WM_GETTEXTLENGTH:
        return size;
    case WM_GETTEXT: {
        if (!b || int(a) <= 0)
            return 0;
        auto n = e.text.copy(LPWSTR(b), a - 1);
        reinterpret_cast<LPWSTR>(b)[n] = 0;
        return LRESULT(n);
    }
    case WM_GETDLGCODE: {
        LRESULT code = DLGC_WANTCHARS | DLGC_HASSETSEL | DLGC_WANTARROWS;
        auto msg = reinterpret_cast<const MSG *>(b);
        if (multi(w) && (!msg || (msg->wParam == VK_RETURN && (w->style & ES_WANTRETURN))))
            code |= DLGC_WANTALLKEYS;
        return code;
    }
    case WM_SETFOCUS:
        e.lit = true;
        SetTimer(h, blink, 530, nullptr);
        redraw(h);
        notify(h, EN_SETFOCUS);
        return 0;
    case WM_KILLFOCUS:
        KillTimer(h, blink);
        e.lit = e.dragging = false;
        if (GetCapture() == h)
            ReleaseCapture();
        redraw(h);
        notify(h, EN_KILLFOCUS);
        return 0;
    case WM_TIMER:
        if (a != blink)
            break;
        e.lit = !e.lit;
        if (auto p = place(w, e, e.caret); true) {
            RECT r{p.x, p.y, p.x + 1, p.y + e.height};
            InvalidateRect(h, &r, FALSE);
        }
        return 0;
    case WM_CAPTURECHANGED:
        e.dragging = false;
        return 0;
    // ---- the text
    case EM_GETSEL:
        if (a)
            *reinterpret_cast<DWORD *>(a) = DWORD(lo);
        if (b)
            *reinterpret_cast<DWORD *>(b) = DWORD(hi);
        return lo > 65535 || hi > 65535 ? -1 : MAKELONG(lo, hi);
    case EM_SETSEL: {
        auto cut = [&](DWORD v) { return v > DWORD(size) ? size : int(v); };
        if (DWORD(a) == DWORD(-1))
            e.anchor = e.caret;
        else {
            e.anchor = cut(DWORD(a));
            e.caret = cut(DWORD(b));
        }
        e.want = -1;
        e.undo.typing = false;
        if (multi(w)) // EM_SCROLLCARET is the program's to send
            redraw(h);
        else
            reveal(w, e);
        return 0;
    }
    case EM_REPLACESEL:
        insert(w, e, b ? LPCWSTR(b) : L"", false, a != 0);
        return 0;
    case WM_CLEAR:
        if (lo != hi && open)
            change(w, e, lo, hi, L"", false, true);
        return 0;
    case WM_COPY:
        return copy(w, e);
    case WM_CUT:
        if (open && copy(w, e))
            change(w, e, lo, hi, L"", false, true);
        return 0;
    case WM_PASTE:
        if (open)
            paste(w, e);
        return 0;
    case WM_UNDO: case EM_UNDO:
        return open && undo(w, e);
    case EM_CANUNDO:
        return e.undo.at >= 0;
    case EM_EMPTYUNDOBUFFER:
        e.undo = {};
        return 0;
    case EM_GETMODIFY:
        return e.modified;
    case EM_SETMODIFY:
        e.modified = a != 0;
        return 0;
    case EM_SETLIMITTEXT:
        e.limit = a ? UINT(std::min<WPARAM>(a, 0x7ffffffe)) : multi(w) ? 0xffffffffu : 0x7ffffffeu;
        return 0;
    case EM_GETLIMITTEXT:
        return LRESULT(e.limit);
    case EM_SETREADONLY:
        w->style = a ? w->style | ES_READONLY : w->style & ~DWORD(ES_READONLY);
        if (GetFocus() == h)
            platform::focus(h); // the phone's keyboard comes or goes
        redraw(h);
        return TRUE;
    case EM_SETPASSWORDCHAR:
        e.mask = wchar_t(a);
        layout(w, e);
        reveal(w, e);
        return 0;
    case EM_GETPASSWORDCHAR:
        return e.mask;
    // ---- the lines
    case EM_GETLINECOUNT:
        return LRESULT(e.lines.size());
    case EM_GETFIRSTVISIBLELINE:
        return multi(w) ? e.top : 0;
    case EM_LINEINDEX: {
        int i = int(a) == -1 ? lineOf(e, e.caret) : int(a);
        return i < 0 || i >= int(e.lines.size()) ? -1 : e.lines[size_t(i)].start;
    }
    case EM_LINEFROMCHAR:
        return lineOf(e, int(a) == -1 ? lo : std::clamp(int(a), 0, size));
    case EM_LINELENGTH: {
        if (int(a) != -1)
            return int(a) < 0 || int(a) > size ? 0 : e.lines[size_t(lineOf(e, int(a)))].len;
        auto &x = e.lines[size_t(lineOf(e, lo))], &y = e.lines[size_t(lineOf(e, hi))]; // what is not selected of its lines
        return lo - x.start + std::max(0, y.start + y.len - hi);
    }
    case EM_GETLINE: {
        if (!b)
            return 0;
        int i = multi(w) ? int(a) : 0;
        if (i < 0 || i >= int(e.lines.size()))
            return 0;
        auto cap = *reinterpret_cast<const WORD *>(b);
        auto &l = e.lines[size_t(i)];
        return LRESULT(e.text.copy(LPWSTR(b), size_t(std::min<int>(cap, l.len)), size_t(l.start)));
    }
    case EM_POSFROMCHAR: {
        if (int(a) < 0 || int(a) > size)
            return -1;
        auto p = place(w, e, int(a));
        return MAKELONG(p.x, p.y);
    }
    case EM_CHARFROMPOS: {
        int p = hit(w, e, SHORT(LOWORD(b)), SHORT(HIWORD(b)));
        return MAKELONG(p, lineOf(e, p));
    }
    // ---- the view
    case EM_GETRECT:
        if (b)
            *reinterpret_cast<RECT *>(b) = area(w, e);
        return 0;
    case EM_SETMARGINS:
        if (a & EC_LEFTMARGIN)
            e.marginLeft = LOWORD(b) == EC_USEFONTINFO ? 0 : LOWORD(b);
        if (a & EC_RIGHTMARGIN)
            e.marginRight = HIWORD(b) == EC_USEFONTINFO ? 0 : HIWORD(b);
        layout(w, e);
        reveal(w, e);
        return 0;
    case EM_GETMARGINS:
        return MAKELONG(e.marginLeft, e.marginRight);
    case EM_SCROLLCARET:
        reveal(w, e);
        return TRUE;
    case EM_LINESCROLL:
        if (!multi(w))
            return FALSE;
        if (!wraps(w))
            e.left = std::clamp(e.left + int(a) * e.average, 0, std::max(0, widest(w, e)));
        e.top = int(std::clamp<int64_t>(int64_t(e.top) + int(b), 0, INT_MAX));
        bars(w, e);
        redraw(h);
        return TRUE;
    case EM_SCROLL: case WM_VSCROLL: {
        if (!multi(w))
            return 0;
        int page = rows(w, e), to = e.top;
        switch (LOWORD(a)) {
        case SB_LINEUP: --to; break;
        case SB_LINEDOWN: ++to; break;
        case SB_PAGEUP: to -= page; break;
        case SB_PAGEDOWN: to += page; break;
        case SB_TOP: to = 0; break;
        case SB_BOTTOM: to = INT_MAX; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION:
            to = w->thumbDrag && w->scrollAxis == SB_VERT ? w->bars[SB_VERT].nTrackPos : HIWORD(a);
            break;
        }
        int old = e.top;
        vertical(w, e, to);
        return m == EM_SCROLL ? MAKELONG(e.top - old, TRUE) : 0;
    }
    case WM_HSCROLL: {
        if (wraps(w))
            return 0;
        auto r = area(w, e);
        int room = int(r.right - r.left), to = e.left;
        switch (LOWORD(a)) {
        case SB_LINELEFT: to -= e.average; break;
        case SB_LINERIGHT: to += e.average; break;
        case SB_PAGELEFT: to -= room; break;
        case SB_PAGERIGHT: to += room; break;
        case SB_LEFT: to = 0; break;
        case SB_RIGHT: to = INT_MAX; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION:
            to = w->thumbDrag && w->scrollAxis == SB_HORZ ? w->bars[SB_HORZ].nTrackPos : HIWORD(a);
            break;
        }
        e.left = std::clamp(to, 0, std::max(0, widest(w, e) + 2 - room));
        bars(w, e);
        redraw(h);
        notify(h, EN_HSCROLL);
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (!multi(w))
            break;
        e.wheel += SHORT(HIWORD(a));
        if (int n = e.wheel / 120) {
            e.wheel %= 120;
            vertical(w, e, e.top - 3 * n);
        }
        return 0;
    // ---- the mouse
    case WM_LBUTTONDOWN:
        if (GetFocus() != h)
            SetFocus(h);
        if (!get(h) || GetFocus() != h)
            return 0;
        SetCapture(h);
        e.dragging = GetCapture() == h;
        e.want = -1;
        select(w, e, hit(w, e, SHORT(LOWORD(b)), SHORT(HIWORD(b))), a & MK_SHIFT);
        return 0;
    case WM_MOUSEMOVE:
        if (e.dragging)
            select(w, e, hit(w, e, SHORT(LOWORD(b)), SHORT(HIWORD(b))), true);
        return 0;
    case WM_LBUTTONUP:
        e.dragging = false;
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_LBUTTONDBLCLK: {
        int p = hit(w, e, SHORT(LOWORD(b)), SHORT(HIWORD(b))), from = p, to = p;
        while (from && !blank(e.text[size_t(from - 1)])) --from;
        while (to < size && !blank(e.text[size_t(to)])) ++to;
        while (to < size && e.text[size_t(to)] == L' ') ++to; // Windows takes the blank behind the word too
        e.anchor = e.mask ? 0 : from;
        select(w, e, e.mask ? size : to, true);
        return 0;
    }
    case WM_RBUTTONUP: {
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        ClientToScreen(h, &p);
        SendMessageW(h, WM_CONTEXTMENU, WPARAM(h), MAKELPARAM(p.x, p.y));
        return 0;
    }
    case WM_CONTEXTMENU: {
        POINT at{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        if (b == -1) {
            at = place(w, e, e.caret);
            ClientToScreen(h, &at);
        }
        if (GetFocus() != h)
            SetFocus(h);
        if (get(h))
            menu(w, e, at);
        return 0;
    }
    // ---- the keyboard
    case WM_KEYDOWN: {
        bool ctrl = held(VK_CONTROL), more = held(VK_SHIFT);
        int line = lineOf(e, e.caret);
        auto &l = e.lines[size_t(line)];
        auto upDown = [&](int by) {
            if (!multi(w))
                return;
            if (e.want < 0)
                e.want = int(place(w, e, e.caret).x) + e.left;
            int x = e.want, to = std::clamp(line + by, 0, int(e.lines.size()) - 1);
            select(w, e, to == line ? e.caret : inLine(w, e, to, x - e.left), more);
            e.want = x;
        };
        if (a != VK_UP && a != VK_DOWN && a != VK_PRIOR && a != VK_NEXT)
            e.want = -1;
        switch (a) {
        case VK_LEFT:
            select(w, e, !more && lo != hi ? lo : ctrl ? word(e, e.caret, false) : before(w, e, e.caret), more);
            return 0;
        case VK_RIGHT:
            select(w, e, !more && lo != hi ? hi : ctrl ? word(e, e.caret, true) : behind(w, e, e.caret), more);
            return 0;
        case VK_HOME:
            select(w, e, ctrl ? 0 : l.start, more);
            return 0;
        case VK_END:
            select(w, e, ctrl ? size : l.start + l.len - (l.soft ? 1 : 0), more);
            return 0;
        case VK_UP: upDown(-1); return 0;
        case VK_DOWN: upDown(1); return 0;
        case VK_PRIOR:
            e.top -= std::min(e.top, rows(w, e));
            upDown(-rows(w, e));
            return 0;
        case VK_NEXT:
            e.top += rows(w, e);
            upDown(rows(w, e));
            return 0;
        case VK_DELETE:
            if (!open)
                return 0;
            if (more) {
                SendMessageW(h, WM_CUT, 0, 0);
                return 0;
            }
            if (lo != hi || e.caret < size)
                change(w, e, lo, lo != hi ? hi : behind(w, e, e.caret), L"", false, true);
            return 0;
        case VK_INSERT:
            if (ctrl || more)
                SendMessageW(h, ctrl ? WM_COPY : WM_PASTE, 0, 0);
            return 0;
        }
        break;
    }
    case WM_CHAR: {
        auto k = wchar_t(a);
        e.want = -1;
        switch (k) {
        case 1: e.anchor = 0; select(w, e, size, true); return 0;
        case 3: SendMessageW(h, WM_COPY, 0, 0); return 0;
        }
        if (!open)
            return 0;
        switch (k) {
        case 22: SendMessageW(h, WM_PASTE, 0, 0); return 0;
        case 24: SendMessageW(h, WM_CUT, 0, 0); return 0;
        case 26: SendMessageW(h, WM_UNDO, 0, 0); return 0;
        case 8:
            if (lo != hi || lo)
                change(w, e, lo != hi ? lo : before(w, e, lo), hi, L"", false, true);
            return 0;
        case 10: case 13:
            if (multi(w))
                insert(w, e, L"\r\n", true, true);
            return 0;
        case 9:
            if (multi(w))
                insert(w, e, L"\t", true, true);
            return 0;
        }
        if (k < 32 || k == 127 || ((w->style & ES_NUMBER) && (k < L'0' || k > L'9')))
            return 0;
        insert(w, e, std::wstring(1, k), true, true);
        return 0;
    }
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
