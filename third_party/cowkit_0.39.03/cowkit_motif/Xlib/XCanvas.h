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
/* XCanvas.h: a picture drawn by X's rules without X -- what a view's X window and GCs were.
 * XEphem 49, in CowKit from 0.37.35.03, requested by Forrest Cowcat.  XCanvas holds 32-bit pixels (0x00RRGGBB, rows top down,
 * the layout of a Windows 32-bit DIB); XPen is an X GC's drawing state.  The calls are Xlib's
 * drawing calls, with the same arguments and the same pixels (cowkit_x11's rasterizers, the X
 * server's own mi code; cowkit_motif/tests/xcanvas_test.cpp compares with a real X server).  No X headers here.
 */
#ifndef COWKIT_MOTIF_XLIB_XCANVAS_H
#define COWKIT_MOTIF_XLIB_XCANVAS_H

#include <stdint.h>
#include <string>
#include <vector>

namespace cowkit::graphics { class Scene; }		/* cowkit_x11/graphics/gfxscene.h */

namespace cowkit::motif {

struct XPen {
    uint32_t fg = 0, bg = 0xffffff;
    int function = 3;		/* GXcopy */
    uint32_t planeMask = 0xffffffff;
    int lineWidth = 0, lineStyle = 0, capStyle = 1, joinStyle = 0;	/* LineSolid, CapButt, JoinMiter */
    int fillStyle = 0, fillRule = 0, arcMode = 1;			/* FillSolid, EvenOddRule, ArcPieSlice */
    int dashLength = 4, dashOffset = 0;
    std::string font;		/* an X font name (XLFD or alias, as XLoadQueryFont); "" = fixed */
    bool clipped = false;	/* XSetClipRectangles with one rectangle: */
    int cx = 0, cy = 0, cw = 0, ch = 0;
};

/* a loaded X font: what XFontStruct says about it */
struct XFontInfo {
    bool ok = false;
    int ascent = 0, descent = 0;		/* font ascent, descent */
    int maxAscent = 0, maxDescent = 0, maxWidth = 0;	/* max_bounds */
    std::string name;
};

struct XTextExtent {
    int direction = 0, ascent = 0, descent = 0;	/* font ascent, descent */
    int lbearing = 0, rbearing = 0, width = 0, cascent = 0, cdescent = 0;	/* overall XCharStruct */
};

/* (0.37.35.06) text by something else than the X bitmap fonts, for a program that wants the
 * system's fonts instead of X's look.  mask: the text's coverage (255 full), its corner at left,
 * top from where the text starts on its base line; angle in degrees anticlockwise, mag times the
 * font's size.  Each returns false for a font it leaves to X (symbols), which is then drawn as before. */
struct XTextMask {
    int left = 0, top = 0, w = 0, h = 0;
    std::vector<uint8_t> a;		/* w per row */
};
class XTextEngine
{
    public:
	virtual ~XTextEngine () {}
	virtual bool font (const std::string &name, XFontInfo &f) = 0;
	virtual bool extents (const std::string &name, const char *s, int n, XTextExtent &e) = 0;
	virtual bool mask (const std::string &name, const char *s, int n, double angle, double mag, XTextMask &m) = 0;
};

class XCanvas
{
    public:
	XCanvas (int w = 0, int h = 0);
	~XCanvas ();
	XCanvas (const XCanvas &) = delete;
	XCanvas &operator= (const XCanvas &) = delete;

	void resize (int w, int h, uint32_t fill = 0);
	int width (void) const;
	int height (void) const;
	const uint32_t *pixels (void) const;	/* width() per row */
	uint32_t pixel (int x, int y) const;
	/* 0.37.35.10: what was drawn as shapes, while the graphics options say "drawn by the GPU"; else NULL */
	const cowkit::graphics::Scene *scene (void) const;

	/* Xlib's drawing calls */
	void fillRectangle (const XPen &p, int x, int y, int w, int h);
	void fillRectangles (const XPen &p, const std::vector<int> &xywh);
	void drawRectangle (const XPen &p, int x, int y, int w, int h);
	void drawRectangles (const XPen &p, const std::vector<int> &xywh);
	void drawLine (const XPen &p, int x1, int y1, int x2, int y2);
	void drawLines (const XPen &p, const std::vector<int> &xy, int mode);	/* mode 0 origin, 1 previous */
	void drawSegments (const XPen &p, const std::vector<int> &x1y1x2y2);
	void drawPoint (const XPen &p, int x, int y);
	void drawPoints (const XPen &p, const std::vector<int> &xy, int mode);
	void drawArc (const XPen &p, int x, int y, int w, int h, int a1, int a2);
	void drawArcs (const XPen &p, const std::vector<int> &xywhaa);
	void fillArc (const XPen &p, int x, int y, int w, int h, int a1, int a2);
	void fillArcs (const XPen &p, const std::vector<int> &xywhaa);
	void fillPolygon (const XPen &p, const std::vector<int> &xy, int shape, int mode);
	void drawString (const XPen &p, int x, int y, const char *s, int n);
	void drawImageString (const XPen &p, int x, int y, const char *s, int n);
	void putImage (const XPen &p, int x, int y, int w, int h, const uint32_t *px);	/* XPutImage, ZPixmap */
	/* XCopyArea from another canvas, or this one (0.37.35.10; its shapes too, putImage has pixels only) */
	void copyArea (const XPen &p, const XCanvas &from, int sx, int sy, int w, int h, int dx, int dy);
	/* XSetClipMask (an XBM bitmap: rows of (mw+7)/8 bytes, LSB first, as XCreateBitmapFromData),
	 * XSetClipOrigin (mx, my), XFillRectangle */
	void fillRectangleMasked (const XPen &p, int x, int y, int w, int h, const unsigned char *xbm,
								int mw, int mh, int mx, int my);

	/* fonts, as XLoadQueryFont / XTextExtents */
	static XFontInfo font (const std::string &name);
	/* XListFonts, sorted (0.37.35.14) */
	static std::vector<std::string> fontNames (const std::string &pattern);
	static XTextExtent textExtents (const std::string &font, const char *s, int n);
	/* XAllocNamedColor on a 24-bit TrueColor screen: "#rgb", "#rrggbb", "rgb:..." or a name;
	 * false: no such colour */
	static bool parseColor (const char *spec, uint32_t &rgb);

	/* who draws text: NULL (at first): X's fonts.  GXcopy text only; not owned */
	static void setTextEngine (XTextEngine *e);
	static XTextEngine *textEngine (void);
	/* the engine's text turned and magnified; false: no engine, or not this font */
	bool drawTextTurned (const XPen &p, int x, int y, const char *s, int n, double angle, double mag);

    private:
	void *surf;
	bool engineText (const XPen &p, int x, int y, const char *s, int n, bool image);
	/* text by the engine for the scene: from before its pixels until after */
	void *beginCoverage (const XPen &p, int x, int y, int w, int h, const uint8_t *a);
	void endCoverage (void *c);
	void readback (int x, int y, int w, int h, std::vector<uint32_t> &px) const;	/* inside the canvas */
};

} // namespace cowkit::motif

#endif /* COWKIT_MOTIF_XLIB_XCANVAS_H */
