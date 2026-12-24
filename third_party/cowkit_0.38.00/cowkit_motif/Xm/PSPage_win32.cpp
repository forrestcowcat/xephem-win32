/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
/* PSPage_win32.cpp: see PSPage_win32.h.  A stack machine, as PostScript is; procedures and dictionaries
 * are real, so a program's own prologue works as it is.
 */
#include "PSPage_win32.h"

#include <commdlg.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

namespace cowkit::motif::win32 {

namespace {

constexpr double DEG = 3.14159265358979323846/180;

struct Mat {
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

    POINTFLOAT at (double x, double y) const { return (POINTFLOAT{(float)(a*x + c*y + e), (float)(b*x + d*y + f)}); }
    Mat in (const Mat &m) const		/* this first, then m */
    {
	return (Mat{a*m.a + b*m.c, a*m.b + b*m.d, c*m.a + d*m.c, c*m.b + d*m.d, e*m.a + f*m.c + m.e, e*m.b + f*m.d + m.f});
    }
    double size (void) const { return (sqrt (fabs (a*d - b*c))); }
};

struct Value;
typedef std::vector<Value> Values;
typedef std::map<std::string, Value> Dict;

struct Value {
    enum Kind { NUM, STR, NAME, EXEC, ARRAY, PROC, DICT, MARK, FONT, MATRIX, NOTHING } k = NOTHING;
    double n = 0;
    std::string s;
    std::shared_ptr<Values> v;
    std::shared_ptr<Dict> d;
    std::shared_ptr<Mat> m;

    Value () {}
    Value (double x) : k(NUM), n(x) {}
    Value (Kind kind, const std::string &str = "") : k(kind), s(str) {}
};

struct Seg { char op; double x[6]; };		/* m l c z, in device pixels */

struct State {
    Mat ctm;
    COLORREF color = RGB (0, 0, 0);
    double lw = 1;
    std::vector<double> dash;
    std::string font = "Helvetica";
    double fsize = 1;
    std::vector<Seg> path;
    double cx = 0, cy = 0;		/* the current point, user space */
};

class Page
{
    public:
	Page (HDC h, const std::string &text, const Mat &base) : dc(h), ps(text) { g.ctm = base; dicts.push_back (std::make_shared<Dict>()); }

	void run (void)
	{
	    Value t;

	    while (!done && token (t))
		exec (t);
	}

    private:
	HDC dc;
	const std::string &ps;
	size_t pos = 0;
	State g;
	std::vector<State> saved;
	Values st;
	std::vector<std::shared_ptr<Dict>> dicts;
	bool done = false;
	int deep = 0;

	[[noreturn]] void bad (const std::string &what) { throw std::runtime_error (what); }

	/* ---- reading */

	static bool delim (char c) { return (strchr ("()<>[]{}/%", c) != NULL); }
	static bool space (char c) { return (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\0'); }

	bool token (Value &t)
	{
	    for (;;) {
		while (pos < ps.size() && space (ps[pos]))
		    pos++;
		if (pos >= ps.size())
		    return (false);
		if (ps[pos] != '%')
		    break;
		while (pos < ps.size() && ps[pos] != '\n')
		    pos++;
	    }
	    char c = ps[pos++];
	    if (c == '(') {
		int level = 1;
		t = Value (Value::STR);
		while (pos < ps.size()) {
		    c = ps[pos++];
		    if (c == '\\' && pos < ps.size()) {
			c = ps[pos++];
			if (c >= '0' && c <= '7') {
			    int v = c - '0';
			    for (int i = 0; i < 2 && pos < ps.size() && ps[pos] >= '0' && ps[pos] <= '7'; i++)
				v = v*8 + ps[pos++] - '0';
			    c = (char)v;
			} else if (c == 'n')
			    c = '\n';
			else if (c == 't')
			    c = '\t';
		    } else if (c == '(')
			level++;
		    else if (c == ')' && --level == 0)
			break;
		    t.s += c;
		}
		return (true);
	    }
	    if (c == '{') {
		t = Value (Value::PROC);
		t.v = std::make_shared<Values>();
		for (;;) {
		    Value u;
		    if (!token (u))
			bad ("unfinished {");
		    if (u.k == Value::EXEC && u.s == "}")
			return (true);
		    t.v->push_back (u);
		}
	    }
	    if (c == '}' || c == '[' || c == ']') {
		t = Value (Value::EXEC, std::string (1, c));
		return (true);
	    }
	    std::string w;
	    bool name = c == '/';
	    if (!name)
		w = c;
	    while (pos < ps.size() && !space (ps[pos]) && !delim (ps[pos]))
		w += ps[pos++];
	    if (name) {
		t = Value (Value::NAME, w);
		return (true);
	    }
	    char *end;
	    double n = strtod (w.c_str(), &end);
	    if (!*end && (isdigit ((unsigned char)w[0]) || strchr ("+-.", w[0])))
		t = Value (n);
	    else
		t = Value (Value::EXEC, w);
	    return (true);
	}

	/* ---- the stack */

	Value pop (void)
	{
	    if (st.empty())
		bad ("stack underflow");
	    Value v = st.back();
	    st.pop_back();
	    return (v);
	}
	double num (void)
	{
	    Value v = pop();
	    if (v.k != Value::NUM)
		bad ("a number expected");
	    return (v.n);
	}
	void push (double n) { st.push_back (Value (n)); }

	void call (const Value &p)
	{
	    if (p.k != Value::PROC) {
		exec (p);
		return;
	    }
	    if (++deep > 100)
		bad ("too deep");
	    std::shared_ptr<Values> keep = p.v;
	    for (const Value &t : *keep)
		exec (t);
	    deep--;
	}

	void exec (const Value &t)
	{
	    if (t.k != Value::EXEC) {
		st.push_back (t);		/* a procedure in a procedure too */
		return;
	    }
	    for (size_t i = dicts.size(); i-- > 0; ) {
		Dict::iterator f = dicts[i]->find (t.s);
		if (f != dicts[i]->end()) {
		    Value v = f->second;
		    if (v.k == Value::PROC)
			call (v);
		    else
			st.push_back (v);
		    return;
		}
	    }
	    op (t.s);
	}

	/* ---- drawing */

	void add (char o, std::initializer_list<double> xy)
	{
	    Seg s;
	    int i = 0;

	    s.op = o;
	    for (const double *p = xy.begin(); p + 1 < xy.end(); p += 2) {
		POINTFLOAT q = g.ctm.at (p[0], p[1]);
		s.x[i++] = q.x;
		s.x[i++] = q.y;
		g.cx = p[0];
		g.cy = p[1];
	    }
	    g.path.push_back (s);
	}

	void arc (double x, double y, double r, double a1, double a2)
	{
	    while (a2 < a1)
		a2 += 360;
	    int n = (int)ceil ((a2 - a1)/45 - 1e-9);
	    double h = n ? (a2 - a1)/n*DEG : 0, k = 4/3.0*tan (h/4), a = a1*DEG;

	    add (g.path.empty() ? 'm' : 'l', {x + r*cos (a), y + r*sin (a)});
	    for (int i = 0; i < n; i++, a += h)
		add ('c', {x + r*(cos (a) - k*sin (a)), y + r*(sin (a) + k*cos (a)),
		    x + r*(cos (a+h) + k*sin (a+h)), y + r*(sin (a+h) - k*cos (a+h)), x + r*cos (a+h), y + r*sin (a+h)});
	}

	static POINT px (double x, double y)
	{
	    auto r = [] (double v) { return ((LONG)floor (fmax (fmin (v, 1e6), -1e6) + .5)); };
	    return (POINT{r (x), r (y)});
	}

	void paint (bool fill)
	{
	    BeginPath (dc);
	    for (const Seg &s : g.path) {
		POINT p[3] = {px (s.x[0], s.x[1]), {0, 0}, {0, 0}};
		switch (s.op) {
		case 'm': MoveToEx (dc, p[0].x, p[0].y, NULL); break;
		case 'l': LineTo (dc, p[0].x, p[0].y); break;
		case 'c':
		    p[1] = px (s.x[2], s.x[3]);
		    p[2] = px (s.x[4], s.x[5]);
		    PolyBezierTo (dc, p, 3);
		    break;
		default: CloseFigure (dc); break;
		}
	    }
	    EndPath (dc);
	    LOGBRUSH lb = {BS_SOLID, g.color, 0};
	    if (fill) {
		HGDIOBJ b = SelectObject (dc, CreateSolidBrush (g.color));
		SetPolyFillMode (dc, WINDING);
		FillPath (dc);
		DeleteObject (SelectObject (dc, b));
	    } else {
		double k = g.ctm.size();
		DWORD w = (DWORD)fmax (1, floor (g.lw*k + .5));
		std::vector<DWORD> d;
		for (double x : g.dash)
		    d.push_back ((DWORD)fmax (1, floor (x*k + .5)));
		HPEN pen = ExtCreatePen (PS_GEOMETRIC | (d.empty() ? PS_SOLID : PS_USERSTYLE) | PS_ENDCAP_FLAT | PS_JOIN_MITER,
							    w, &lb, (DWORD)d.size(), d.empty() ? NULL : d.data());
		HGDIOBJ o = SelectObject (dc, pen);
		StrokePath (dc);
		SelectObject (dc, o);
		DeleteObject (pen);
	    }
	    g.path.clear();
	}

	/* Windows' nearest font, k device pixels to a point of it, turned as the axes are */
	HFONT font (bool turn, double &k)
	{
	    static const struct { const char *ps, *win; BYTE set; } names[] = {
		{"Times", "Times New Roman", ANSI_CHARSET}, {"Courier", "Courier New", ANSI_CHARSET}, {"Symbol", "Symbol", SYMBOL_CHARSET},
		{"Palatino", "Palatino Linotype", ANSI_CHARSET}, {"NewCentury", "Century Schoolbook", ANSI_CHARSET},
		{"Bookman", "Bookman Old Style", ANSI_CHARSET}, {"AvantGarde", "Century Gothic", ANSI_CHARSET},
		{"", "Arial", ANSI_CHARSET}};
	    LOGFONTA lf;

	    memset (&lf, 0, sizeof(lf));
	    for (const auto &n : names)
		if (g.font.compare (0, strlen (n.ps), n.ps) == 0) {
		    strcpy (lf.lfFaceName, n.win);
		    lf.lfCharSet = n.set;
		    break;
		}
	    lf.lfWeight = strstr (g.font.c_str(), "Bold") || strstr (g.font.c_str(), "Demi") ? FW_BOLD : FW_NORMAL;
	    lf.lfItalic = strstr (g.font.c_str(), "Oblique") || strstr (g.font.c_str(), "Italic");
	    k = g.ctm.size();
	    lf.lfHeight = -(LONG)fmax (1, floor (g.fsize*k + .5));
	    if (turn) {
		/* device y goes down */
		double a = atan2 (-g.ctm.b, g.ctm.a)/DEG;
		lf.lfEscapement = lf.lfOrientation = (LONG)floor (a*10 + .5);
	    }
	    lf.lfOutPrecision = OUT_TT_PRECIS;
	    return (CreateFontIndirectA (&lf));
	}

	/* its width and (capitals') height, user space */
	void extent (const std::string &s, double &w, double &h)
	{
	    double k;
	    HGDIOBJ o = SelectObject (dc, font (false, k));
	    SIZE sz = {0, 0};

	    GetTextExtentPoint32A (dc, s.c_str(), (int)s.size(), &sz);
	    DeleteObject (SelectObject (dc, o));
	    w = k > 0 ? sz.cx/k : 0;
	    h = s.empty() ? 0 : .72*g.fsize;
	}

	void show (const std::string &s)
	{
	    double k, w, h;

	    extent (s, w, h);
	    HGDIOBJ o = SelectObject (dc, font (true, k));
	    POINTFLOAT q = g.ctm.at (g.cx, g.cy);
	    POINT p = px (q.x, q.y);
	    SetTextAlign (dc, TA_LEFT | TA_BASELINE);
	    SetBkMode (dc, TRANSPARENT);
	    SetTextColor (dc, g.color);
	    TextOutA (dc, p.x, p.y, s.c_str(), (int)s.size());
	    DeleteObject (SelectObject (dc, o));
	    g.cx += w;
	}

	/* w h bits [matrix] {currentfile w string readhexstring pop} image: what follows is hexadecimal */
	void image (int ncolors)
	{
	    (void) pop();
	    Value mv = pop();
	    double bits = num();
	    int h = (int)num(), w = (int)num();

	    if (bits != 8 || w <= 0 || h <= 0 || w > 100000 || h > 100000 || (mv.k != Value::ARRAY || mv.v->size() != 6))
		bad ("this kind of image");
	    std::vector<unsigned> px32 ((size_t)w*(size_t)h);
	    for (unsigned &p : px32) {
		unsigned v[3] = {0, 0, 0};
		for (int c = 0; c < ncolors; c++)
		    for (int n = 0; n < 2; ) {
			if (pos >= ps.size())
			    bad ("the image ends early");
			char x = ps[pos++];
			int d = x >= '0' && x <= '9' ? x - '0' : x >= 'a' && x <= 'f' ? x - 'a' + 10 : x >= 'A' && x <= 'F' ? x - 'A' + 10 : -1;
			if (d >= 0) {
			    v[c] = v[c]*16 + (unsigned)d;
			    n++;
			}
		    }
		if (ncolors == 1)
		    v[1] = v[2] = v[0];
		p = v[0] << 16 | v[1] << 8 | v[2];
	    }
	    /* the matrix takes the unit square to the image's pixels: find where that lands */
	    auto a = [&] (size_t i) { return ((*mv.v)[i].n); };
	    if (a (1) != 0 || a (2) != 0 || a (0) == 0 || a (3) == 0)
		bad ("a turned image");
	    double x0 = -a (4)/a (0), x1 = (w - a (4))/a (0), y0 = -a (5)/a (3), y1 = (h - a (5))/a (3);
	    POINTFLOAT p = g.ctm.at (x0, y0), q = g.ctm.at (x1, y1);
	    POINT tl = px (p.x, p.y), br = px (q.x, q.y);
	    if (tl.y > br.y) {		/* the first row is at the bottom */
		for (int y = 0; y < h/2; y++)
		    for (int x = 0; x < w; x++)
			std::swap (px32[(size_t)y*w + x], px32[(size_t)(h-1-y)*w + x]);
		std::swap (tl.y, br.y);
	    }
	    BITMAPINFO bi;
	    memset (&bi, 0, sizeof(bi));
	    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	    bi.bmiHeader.biWidth = w;
	    bi.bmiHeader.biHeight = -h;
	    bi.bmiHeader.biPlanes = 1;
	    bi.bmiHeader.biBitCount = 32;
	    SetStretchBltMode (dc, HALFTONE);
	    SetBrushOrgEx (dc, 0, 0, NULL);
	    StretchDIBits (dc, tl.x, tl.y, br.x - tl.x, br.y - tl.y, 0, 0, w, h, px32.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
	}

	void setrgb (double r, double gr, double b)
	{
	    auto c = [] (double v) { return ((BYTE)floor (fmin (fmax (v, 0), 1)*255 + .5)); };
	    g.color = RGB (c (r), c (gr), c (b));
	}

	/* ---- the operators */

	static const std::map<std::string, std::function<void (Page &)>> &ops (void);

	void op (const std::string &name)
	{
	    auto f = ops().find (name);
	    if (f == ops().end())
		bad (name);
	    f->second (*this);
	}
};

const std::map<std::string, std::function<void (Page &)>> &
Page::ops (void)
{
	typedef Page &P;
#define TWO(expr) [] (P p) { double b = p.num(), a = p.num(); p.push (expr); }
#define ONE(expr) [] (P p) { double a = p.num(); p.push (expr); }
	static const std::map<std::string, std::function<void (Page &)>> t = {
	    {"add", TWO (a + b)}, {"sub", TWO (a - b)}, {"mul", TWO (a*b)}, {"div", TWO (b != 0 ? a/b : 0)},
	    {"eq", TWO (a == b)}, {"ne", TWO (a != b)}, {"gt", TWO (a > b)}, {"ge", TWO (a >= b)}, {"lt", TWO (a < b)}, {"le", TWO (a <= b)},
	    {"neg", ONE (-a)}, {"abs", ONE (fabs (a))}, {"sqrt", ONE (sqrt (fmax (a, 0)))}, {"sin", ONE (sin (a*DEG))}, {"cos", ONE (cos (a*DEG))},
	    {"round", ONE (floor (a + .5))}, {"cvi", ONE (trunc (a))}, {"floor", ONE (floor (a))},
	    {"atan", [] (P p) { double x = p.num(), y = p.num(), a = atan2 (y, x)/DEG; p.push (a < 0 ? a + 360 : a); }},
	    {"true", [] (P p) { p.push (1); }}, {"false", [] (P p) { p.push (0); }},
	    {"dup", [] (P p) { Value v = p.pop(); p.st.push_back (v); p.st.push_back (v); }},
	    {"pop", [] (P p) { (void) p.pop(); }},
	    {"exch", [] (P p) { Value b = p.pop(), a = p.pop(); p.st.push_back (b); p.st.push_back (a); }},
	    {"index", [] (P p) { size_t n = (size_t)p.num(); if (n >= p.st.size()) p.bad ("index"); p.st.push_back (Value (p.st[p.st.size() - 1 - n])); }},
	    {"roll", [] (P p) {
		int j = (int)p.num(), n = (int)p.num();
		if (n < 0 || (size_t)n > p.st.size()) p.bad ("roll");
		if (n < 2) return;
		Values top (p.st.end() - n, p.st.end());
		for (int i = 0; i < n; i++)
		    p.st[p.st.size() - (size_t)n + (size_t)(((i + j)%n + n)%n)] = top[(size_t)i];
	    }},
	    {"clear", [] (P p) { p.st.clear(); }},
	    {"[", [] (P p) { p.st.push_back (Value (Value::MARK)); }},
	    {"]", [] (P p) {
		Value a (Value::ARRAY);
		size_t i = p.st.size();
		while (i > 0 && p.st[i-1].k != Value::MARK) i--;
		if (!i) p.bad ("]");
		a.v = std::make_shared<Values> (p.st.begin() + (long)i, p.st.end());
		p.st.resize (i - 1);
		p.st.push_back (a);
	    }},
	    {"length", [] (P p) { Value v = p.pop(); p.push (v.v ? (double)v.v->size() : (double)v.s.size()); }},
	    {"get", [] (P p) {
		Value i = p.pop(), a = p.pop();
		if (a.k == Value::ARRAY && i.n >= 0 && i.n < (double)a.v->size()) p.st.push_back ((*a.v)[(size_t)i.n]);
		else p.bad ("get");
	    }},
	    {"put", [] (P p) { Value v = p.pop(), i = p.pop(), a = p.pop(); if (a.k == Value::DICT) (*a.d)[i.s] = v; else p.bad ("put"); }},
	    {"def", [] (P p) { Value v = p.pop(), n = p.pop(); (*p.dicts.back())[n.s] = v; }},
	    {"bind", [] (P) {}}, {"load", [] (P p) { Value n = p.pop(); p.exec (Value (Value::EXEC, n.s)); }},
	    {"dict", [] (P p) { (void) p.num(); Value d (Value::DICT); d.d = std::make_shared<Dict>(); p.st.push_back (d); }},
	    {"begin", [] (P p) { Value d = p.pop(); if (d.k != Value::DICT) p.bad ("begin"); p.dicts.push_back (d.d); }},
	    {"end", [] (P p) { if (p.dicts.size() > 1) p.dicts.pop_back(); }},
	    {"if", [] (P p) { Value a = p.pop(); if (p.num() != 0) p.call (a); }},
	    {"ifelse", [] (P p) { Value b = p.pop(), a = p.pop(); p.call (p.num() != 0 ? a : b); }},
	    {"for", [] (P p) {
		Value a = p.pop();
		double hi = p.num(), step = p.num(), lo = p.num();
		if (step == 0) p.bad ("for");
		for (double i = lo; step > 0 ? i <= hi : i >= hi; i += step) { p.push (i); p.call (a); }
	    }},
	    {"repeat", [] (P p) { Value a = p.pop(); for (int n = (int)p.num(); n > 0; n--) p.call (a); }},
	    /* the axes */
	    {"matrix", [] (P p) { Value m (Value::MATRIX); m.m = std::make_shared<Mat>(); p.st.push_back (m); }},
	    {"currentmatrix", [] (P p) { Value m = p.pop(); if (!m.m) p.bad ("currentmatrix"); *m.m = p.g.ctm; p.st.push_back (m); }},
	    {"setmatrix", [] (P p) { Value m = p.pop(); if (!m.m) p.bad ("setmatrix"); p.g.ctm = *m.m; }},
	    {"translate", [] (P p) { double y = p.num(), x = p.num(); p.g.ctm = Mat{1, 0, 0, 1, x, y}.in (p.g.ctm); }},
	    {"scale", [] (P p) { double y = p.num(), x = p.num(); p.g.ctm = Mat{x, 0, 0, y, 0, 0}.in (p.g.ctm); if (x && y) { p.g.cx /= x; p.g.cy /= y; } }},
	    {"rotate", [] (P p) {
		double a = p.num()*DEG, c = cos (a), s = sin (a), x = p.g.cx, y = p.g.cy;
		p.g.ctm = Mat{c, s, -s, c, 0, 0}.in (p.g.ctm);
		p.g.cx = c*x + s*y;
		p.g.cy = -s*x + c*y;
	    }},
	    {"gsave", [] (P p) { p.saved.push_back (p.g); SaveDC (p.dc); }},
	    {"grestore", [] (P p) { if (!p.saved.empty()) { p.g = p.saved.back(); p.saved.pop_back(); RestoreDC (p.dc, -1); } }},
	    /* paths */
	    {"newpath", [] (P p) { p.g.path.clear(); }},
	    {"moveto", [] (P p) { double y = p.num(), x = p.num(); p.add ('m', {x, y}); }},
	    {"rmoveto", [] (P p) { double y = p.num(), x = p.num(); p.add ('m', {p.g.cx + x, p.g.cy + y}); }},
	    {"lineto", [] (P p) { double y = p.num(), x = p.num(); p.add ('l', {x, y}); }},
	    {"rlineto", [] (P p) { double y = p.num(), x = p.num(); p.add ('l', {p.g.cx + x, p.g.cy + y}); }},
	    {"curveto", [] (P p) {
		double c[6];
		for (int i = 5; i >= 0; i--) c[i] = p.num();
		p.add ('c', {c[0], c[1], c[2], c[3], c[4], c[5]});
	    }},
	    {"arc", [] (P p) { double b = p.num(), a = p.num(), r = p.num(), y = p.num(), x = p.num(); p.arc (x, y, r, a, b); }},
	    {"closepath", [] (P p) { p.g.path.push_back (Seg{'z', {}}); }},
	    {"stroke", [] (P p) { p.paint (false); }},
	    {"fill", [] (P p) { p.paint (true); }},
	    {"clip", [] (P p) {
		/* only the rectangle around it */
		if (p.g.path.empty()) return;
		double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
		for (const Seg &s : p.g.path)
		    if (s.op != 'z') { x0 = fmin (x0, s.x[0]); x1 = fmax (x1, s.x[0]); y0 = fmin (y0, s.x[1]); y1 = fmax (y1, s.x[1]); }
		IntersectClipRect (p.dc, px (x0, 0).x, px (0, y0).y, px (x1, 0).x + 1, px (0, y1).y + 1);
	    }},
	    {"initclip", [] (P p) { SelectClipRgn (p.dc, NULL); }},
	    {"setlinewidth", [] (P p) { p.g.lw = p.num(); }},
	    {"setdash", [] (P p) { (void) p.num(); Value a = p.pop(); p.g.dash.clear(); if (a.v) for (const Value &v : *a.v) p.g.dash.push_back (v.n); }},
	    {"setlinecap", [] (P p) { (void) p.num(); }}, {"setlinejoin", [] (P p) { (void) p.num(); }},
	    {"setgray", [] (P p) { double a = p.num(); p.setrgb (a, a, a); }},
	    {"setrgbcolor", [] (P p) { double b = p.num(), g = p.num(), r = p.num(); p.setrgb (r, g, b); }},
	    /* text */
	    {"findfont", [] (P p) { Value f = p.pop(); f.k = Value::FONT; f.n = 1; p.st.push_back (f); }},
	    {"scalefont", [] (P p) { double k = p.num(); Value f = p.pop(); f.n *= k; p.st.push_back (f); }},
	    {"setfont", [] (P p) { Value f = p.pop(); p.g.font = f.s; p.g.fsize = f.n; }},
	    {"show", [] (P p) { p.show (p.pop().s); }},
	    {"stringwidth", [] (P p) { double w, h; p.extent (p.pop().s, w, h); p.push (w); p.push (0); }},
	    /* the box of a text: remembered as a path from here to there */
	    {"charpath", [] (P p) { (void) p.num(); double w, h, x = p.g.cx, y = p.g.cy; p.extent (p.pop().s, w, h); p.add ('l', {x + w, y + h}); }},
	    {"flattenpath", [] (P) {}},
	    {"pathbbox", [] (P p) {
		/* back through the axes, which are not turned where this is used */
		double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
		const Mat &m = p.g.ctm;
		double det = m.a*m.d - m.b*m.c;
		for (const Seg &s : p.g.path) {
		    if (s.op == 'z' || det == 0) continue;
		    double u = s.x[0] - m.e, v = s.x[1] - m.f, x = (u*m.d - v*m.c)/det, y = (v*m.a - u*m.b)/det;
		    x0 = fmin (x0, x); x1 = fmax (x1, x); y0 = fmin (y0, y); y1 = fmax (y1, y);
		}
		p.push (x0); p.push (y0); p.push (x1); p.push (y1);
	    }},
	    {"image", [] (P p) { p.image (1); }},
	    {"colorimage", [] (P p) {
		int n = (int)p.num();
		if (p.num() != 0) p.bad ("colorimage with several sources");
		p.image (n);
	    }},
	    {"showpage", [] (P p) { p.done = true; }},
	};
#undef ONE
#undef TWO
	return (t);
}

} // namespace

bool
psPage (HDC dc, const std::string &ps, double x0, double y0, double sx, double sy, std::string &err)
{
	int save = SaveDC (dc);
	bool ok = true;

	SetMapMode (dc, MM_TEXT);
	try {
	    Page (dc, ps, Mat{sx, 0, 0, -sy, x0, y0}).run();
	} catch (const std::exception &e) {
	    err = std::string ("PostScript: ") + e.what();
	    ok = false;
	}
	RestoreDC (dc, save);
	return (ok);
}

int
psPrint (HWND owner, const std::string &ps, const wchar_t *docname, bool a4, std::string &err)
{
	PRINTDLGW pd;
	int r = -1;

	/* the default printer's settings, to ask for our paper; there may be none, the dialog says so */
	memset (&pd, 0, sizeof(pd));
	pd.lStructSize = sizeof(pd);
	pd.Flags = PD_RETURNDEFAULT;
	if (PrintDlgW (&pd) && pd.hDevMode) {
	    if (DEVMODEW *dm = (DEVMODEW *)GlobalLock (pd.hDevMode)) {
		dm->dmPaperSize = a4 ? DMPAPER_A4 : DMPAPER_LETTER;
		dm->dmOrientation = DMORIENT_PORTRAIT;
		dm->dmFields |= DM_PAPERSIZE | DM_ORIENTATION;
		GlobalUnlock (pd.hDevMode);
	    }
	}
	pd.hwndOwner = owner;
	pd.Flags = PD_RETURNDC | PD_NOPAGENUMS | PD_NOSELECTION | PD_USEDEVMODECOPIESANDCOLLATE;
	pd.nCopies = 1;
	if (!PrintDlgW (&pd)) {
	    DWORD e = CommDlgExtendedError();
	    if (e == 0)
		r = 0;
	    else if (e == PDERR_NODEFAULTPRN || e == PDERR_NODEVICES)
		err = "Windows has no printer";
	    else
		err = "Windows' print dialog: error " + std::to_string (e);
	} else if (!pd.hDC)
	    err = "Windows gave no access to that printer";
	else {
	    HDC dc = pd.hDC;
	    DOCINFOW di;
	    memset (&di, 0, sizeof(di));
	    di.cbSize = sizeof(di);
	    di.lpszDocName = docname;
	    if (StartDocW (dc, &di) <= 0) {
		/* a printer to a file asks for its name: cancelled there */
		r = GetLastError() == ERROR_CANCELLED ? 0 : -1;
		err = "The printer did not start";
	    } else {
		bool ok = StartPage (dc) > 0 && psPage (dc, ps, -GetDeviceCaps (dc, PHYSICALOFFSETX),
		    GetDeviceCaps (dc, PHYSICALHEIGHT) - GetDeviceCaps (dc, PHYSICALOFFSETY),
		    GetDeviceCaps (dc, LOGPIXELSX)/72.0, GetDeviceCaps (dc, LOGPIXELSY)/72.0, err);
		ok = ok && EndPage (dc) > 0;
		if (ok && EndDoc (dc) > 0)
		    r = 1;
		else {
		    if (!ok)
			AbortDoc (dc);
		    if (err.empty())
			err = "The printer stopped";
		}
	    }
	}
	if (pd.hDC)
	    DeleteDC (pd.hDC);
	if (pd.hDevMode)
	    GlobalFree (pd.hDevMode);
	if (pd.hDevNames)
	    GlobalFree (pd.hDevNames);
	return (r);
}

} // namespace cowkit::motif::win32
