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
/* XPresenter.h: how an XCanvas gets onto a window -- what the X server's screen was.  CowKit
 * 0.37.35.04, requested by Forrest Cowcat ("win32 的还要能混接 x11 或qrhi ... 要能直连qpainter").  One
 * interface, one file for each way; the program is built with one of them (COWKIT_MOTIF_PRESENT)
 * and falls back to the plain one:
 *   GDI       XPresenter_win32.cpp     SetDIBitsToDevice; always there on Windows
 *   WIN32RHI  XPresenter_win32rhi.cpp  CowKit's Win32RHI: Direct3D 11 / 12 / 9, OpenGL
 *   QPAINTER  XPresenter_qt.cpp        a Qt child window with a QBackingStore
 *   QRHI      XPresenter_qt.cpp        a Qt child window through cowkit_x11's QRhi presenter (Qt 6.6)
 * The pixels are the same in every case; the picture is drawn at 1:1.  No Windows, X or Qt headers
 * here: a window is a void* (HWND; an X window's number in the Linux test of the Qt ones).
 */
#ifndef COWKIT_MOTIF_XLIB_XPRESENTER_H
#define COWKIT_MOTIF_XLIB_XPRESENTER_H

#include <cstdint>
#include <memory>
#include <string>

namespace cowkit::graphics { struct GpuFrame; }		/* cowkit_x11/graphics/gfxscene.h */

namespace cowkit::motif {

class XCanvas;

/* what to show: w x h pixels 0x00RRGGBB, no padding.  dirty: n rectangles x, y, w, h that changed since the last
 * present; n < 0: all of it (0.37.35.08) */
struct XPicture {
    const uint32_t *pixels;
    int w, h;
    const int *dirty;
    int n;
};

class XPresenter
{
    public:
	virtual ~XPresenter () {}
	/* show it at the window's top left; false: could not, show it another way */
	virtual bool present (const XPicture &p) = 0;
	bool present (const XCanvas &c);		/* the whole canvas */
	virtual std::string api (void) const = 0;	/* "Direct3D 11", "GDI", "QPainter" ... */
	/* HDR (0.37.35.08): sdrWhite, peak in units of 80 nits; while on, the pixels' top bytes are as
	 * win32rhi.h's setHdr says.  false: can not */
	virtual bool canHdr (void) const { return (false); }
	virtual bool setHdr (bool on, float sdrWhite, float peak) { (void) sdrWhite; (void) peak; return (!on); }
	/* 0.37.35.10: the graphics card draws the pictures' shapes itself (Direct3D 11; 0.37.35.17: QRhi).  p.pixels may be
	 * NULL when they cover all of it */
	virtual bool canDraw (void) const { return (false); }
	virtual bool presentDrawn (const XPicture &p, const cowkit::graphics::GpuFrame &f) { (void) p; (void) f; return (false); }
	virtual std::string info (void) const = 0;	/* "Win32RHI: Direct3D 11 on ..." */
	/* a present of a flip-model swap chain can make the window system ask for another paint */
	virtual bool flips (void) const { return (false); }

	/* the way this program was built with; when it can not start, GDI (Windows), and why says so.
	 * plain: GDI (or QPainter) at once.  The window must outlive it. */
	static std::unique_ptr<XPresenter> create (void *window, std::string &why, bool plain = false);

	/* 0.37.35.08: the user's choice of the graphics API ("" automatic, "off", "d3d11" ...), before the
	 * first window; one that does not start is followed by the others.  COWKIT_X11_RHI, when set, wins.
	 * apis(): those this program was built with, separated by spaces ("": none to choose from) */
	static void prefer (const std::string &api);
	static const std::string &preferred (void);
	/* 0.37.35.19: why windows are shown without it ("": they are not) */
	static const std::string &trouble (void);
	static void setTrouble (const std::string &why);
	static std::string apis (void);
};

/* each way's own maker: nullptr if it can not be used here */
std::unique_ptr<XPresenter> createPresenterWin32 (void *window);
std::unique_ptr<XPresenter> createPresenterWin32RHI (void *window, std::string &why);
std::unique_ptr<XPresenter> createPresenterQt (void *window, bool rhi, std::string &why);

} // namespace cowkit::motif

#endif /* COWKIT_MOTIF_XLIB_XPRESENTER_H */
