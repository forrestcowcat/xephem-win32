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
/* XText_win32.cpp: see XText_win32.h.  CowKit 0.37.35.06, requested by Forrest Cowcat. */

#include <windows.h>

#include "XText_win32.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <tuple>

namespace cowkit::motif::win32 {

namespace {

struct Spec {
    bool ours = false;
    int px = 12;			/* the em, as XLFD's pixel size */
    bool bold = false, italic = false;
};

/* an XLFD ("-adobe-helvetica-bold-r-normal--10-..."), one with fewer fields or an alias */
Spec
parse (const std::string &name)
{
	Spec s;
	std::vector<std::string> f;
	std::string cur;

	if (name.find ("symbol") != std::string::npos || name.find ("cursor") != std::string::npos)
	    return (s);
	s.ours = true;
	for (char c : name)
	    if (c == '-' || c == '*') {
		f.push_back (cur);
		cur.clear();
	    } else
		cur += c;
	f.push_back (cur);
	for (const std::string &t : f) {
	    if (t == "bold" || t == "demibold")
		s.bold = true;
	    else if (t == "i" || t == "o")
		s.italic = true;
	}
	/* the first number that can be a size: the fields before it hold words */
	for (const std::string &t : f)
	    if (!t.empty() && t.find_first_not_of ("0123456789") == std::string::npos) {
		int v = std::atoi (t.c_str());
		if (v >= 5 && v <= 100) {
		    s.px = v;
		    break;
		}
	    }
	return (s);
}

struct Font {
    bool ours = false;
    HFONT f = NULL;
    TEXTMETRICW tm;
};

class Engine : public XTextEngine
{
    public:
	bool
	font (const std::string &name, XFontInfo &i) override
	{
	    const Font &f = get (name, 0, 1);
	    if (!f.ours)
		return (false);
	    i.ascent = i.maxAscent = f.tm.tmAscent;
	    i.descent = i.maxDescent = f.tm.tmDescent;
	    i.maxWidth = f.tm.tmMaxCharWidth;
	    return (true);
	}

	bool
	extents (const std::string &name, const char *s, int n, XTextExtent &e) override
	{
	    const Font &f = get (name, 0, 1);
	    if (!f.ours)
		return (false);
	    e.ascent = f.tm.tmAscent;
	    e.descent = f.tm.tmDescent;
	    e.cascent = f.tm.tmAscent - f.tm.tmInternalLeading;
	    e.cdescent = f.tm.tmDescent;
	    e.lbearing = 0;
	    e.rbearing = e.width = width (f, wide (s, n));
	    return (true);
	}

	bool
	mask (const std::string &name, const char *s, int n, double angle, double mag, XTextMask &m) override
	{
	    std::wstring t = wide (s, n);
	    const Font &flat = get (name, 0, mag);
	    if (!flat.ours)
		return (false);
	    const int w = width (flat, t);
	    const Font &f = get (name, angle, mag);	/* (may throw flat away) */
	    if (!f.ours)
		return (false);
	    /* the box round the text, turned about where it starts */
	    const double a = angle*3.14159265358979323846/180, c = std::cos (a), si = std::sin (a);
	    double x0 = 0, x1 = 0, y0 = 0, y1 = 0;
	    for (int k = 0; k < 4; k++) {
		double x = k & 1 ? w + 3 : -3, y = k & 2 ? f.tm.tmDescent + 1 : -f.tm.tmAscent - 1;
		double xx = x*c + y*si, yy = -x*si + y*c;
		x0 = xx < x0 ? xx : x0;
		x1 = xx > x1 ? xx : x1;
		y0 = yy < y0 ? yy : y0;
		y1 = yy > y1 ? yy : y1;
	    }
	    m.left = (int)std::floor (x0);
	    m.top = (int)std::floor (y0);
	    m.w = (int)std::ceil (x1) - m.left;
	    m.h = (int)std::ceil (y1) - m.top;
	    m.a.assign ((size_t)m.w*(size_t)m.h, 0);
	    if (n <= 0 || !room (m.w, m.h))
		return (true);

	    /* white on black: the brightness is the coverage */
	    RECT r = {0, 0, m.w, m.h};
	    HGDIOBJ old = SelectObject (dc, f.f);
	    SetBkColor (dc, RGB(0, 0, 0));
	    SetTextColor (dc, RGB(255, 255, 255));
	    SetTextAlign (dc, TA_LEFT | TA_BASELINE);
	    ExtTextOutW (dc, 0, 0, ETO_OPAQUE, &r, L"", 0, NULL);
	    SetBkMode (dc, TRANSPARENT);
	    TextOutW (dc, -m.left, -m.top, t.c_str(), (int)t.size());
	    SetBkMode (dc, OPAQUE);
	    GdiFlush();
	    SelectObject (dc, old);
	    for (int y = 0; y < m.h; y++)
		for (int x = 0; x < m.w; x++)
		    m.a[(size_t)y*(size_t)m.w + (size_t)x] = (uint8_t)(bits[(size_t)y*(size_t)bw + (size_t)x] >> 8);
	    return (true);
	}

    private:
	HDC dc = NULL;
	HBITMAP bm = NULL;
	uint32_t *bits = NULL;
	int bw = 0, bh = 0;
	std::map<std::tuple<std::string, int, int>, Font> fonts;

	static std::wstring
	wide (const char *s, int n)	/* X's text is Latin-1 */
	{
	    std::wstring w;
	    for (int i = 0; i < n; i++)
		w += (wchar_t)(unsigned char)s[i];
	    return (w);
	}

	int
	width (const Font &f, const std::wstring &t)
	{
	    SIZE z = {0, 0};
	    HGDIOBJ old = SelectObject (dc, f.f);
	    GetTextExtentPoint32W (dc, t.c_str(), (int)t.size(), &z);
	    SelectObject (dc, old);
	    return (z.cx);
	}

	bool
	room (int w, int h)
	{
	    if (w <= bw && h <= bh)
		return (true);
	    w = w > bw ? w : bw;
	    h = h > bh ? h : bh;
	    BITMAPINFO bi;
	    ZeroMemory (&bi, sizeof(bi));
	    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	    bi.bmiHeader.biWidth = w;
	    bi.bmiHeader.biHeight = -h;		/* top down */
	    bi.bmiHeader.biPlanes = 1;
	    bi.bmiHeader.biBitCount = 32;
	    void *p = NULL;
	    HBITMAP nb = CreateDIBSection (dc, &bi, DIB_RGB_COLORS, &p, NULL, 0);
	    if (!nb)
		return (false);
	    SelectObject (dc, nb);
	    if (bm)
		DeleteObject (bm);
	    bm = nb;
	    bits = (uint32_t *)p;
	    bw = w;
	    bh = h;
	    return (true);
	}

	const Font &
	get (const std::string &name, double angle, double mag)
	{
	    int esc = (int)std::lround (angle*10), pm = (int)std::lround (mag*100);
	    auto key = std::make_tuple (name, esc, pm);
	    auto it = fonts.find (key);
	    if (it != fonts.end())
		return (it->second);

	    /* trails turn by any angle: do not keep fonts without end */
	    if (fonts.size() > 500) {
		for (auto &kv : fonts)
		    if (kv.second.f)
			DeleteObject (kv.second.f);
		fonts.clear();
	    }
	    if (!dc)
		dc = CreateCompatibleDC (NULL);
	    Font f;
	    Spec s = parse (name);
	    ZeroMemory (&f.tm, sizeof(f.tm));
	    if (s.ours) {
		NONCLIENTMETRICSW nm;
		LOGFONTW lf;
		nm.cbSize = sizeof(nm);
		ZeroMemory (&lf, sizeof(lf));
		if (SystemParametersInfoW (SPI_GETNONCLIENTMETRICS, sizeof(nm), &nm, 0))
		    lstrcpynW (lf.lfFaceName, nm.lfMessageFont.lfFaceName, LF_FACESIZE);
		/* X's 10 pixel bitmaps are drawn to be read at that size; an outline font wants one more */
		int px = (int)std::lround ((s.px + 1)*mag);
		lf.lfHeight = -(px > 1 ? px : 1);
		lf.lfEscapement = lf.lfOrientation = esc;
		lf.lfWeight = s.bold ? FW_SEMIBOLD : FW_NORMAL;
		lf.lfItalic = s.italic;
		lf.lfCharSet = DEFAULT_CHARSET;
		lf.lfOutPrecision = OUT_TT_PRECIS;	/* only outlines turn */
		lf.lfQuality = ANTIALIASED_QUALITY;	/* grey, not ClearType's colours */
		f.f = CreateFontIndirectW (&lf);
		if (f.f) {
		    HGDIOBJ old = SelectObject (dc, f.f);
		    f.ours = GetTextMetricsW (dc, &f.tm) != 0;
		    SelectObject (dc, old);
		}
	    }
	    return (fonts[key] = f);
	}
};

} // namespace

XTextEngine *
windowsText (void)
{
	static Engine e;

	return (&e);
}

HFONT
windowsFont (const std::string &xlfd)
{
	static std::map<std::string, HFONT> all;	/* the few a program's user picks */
	auto it = all.find (xlfd);

	if (it != all.end())
	    return (it->second);
	Spec s = parse (xlfd);
	HFONT f = NULL;
	if (s.ours) {
	    NONCLIENTMETRICSW nm;
	    LOGFONTW lf;
	    nm.cbSize = sizeof(nm);
	    ZeroMemory (&lf, sizeof(lf));
	    if (SystemParametersInfoW (SPI_GETNONCLIENTMETRICS, sizeof(nm), &nm, 0))
		lf = nm.lfMessageFont;
	    lf.lfHeight = -(s.px + 1);		/* as the engine's */
	    lf.lfWidth = 0;
	    lf.lfWeight = s.bold ? FW_SEMIBOLD : FW_NORMAL;
	    lf.lfItalic = s.italic;
	    f = CreateFontIndirectW (&lf);
	}
	return (all[xlfd] = f);
}

} // namespace cowkit::motif::win32
