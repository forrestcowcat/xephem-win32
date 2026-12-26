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
/* XPresenter_qt.cpp: an XCanvas shown by Qt 6 inside another toolkit's window: by QPainter (a
 * QBackingStore, always) or by QRhi (cowkit_x11's RhiPresenter, COWKIT_MOTIF_PRESENT_QRHI).  CowKit
 * 0.37.35.04, requested by Forrest Cowcat.  The program needs no Qt event loop: Qt's windows are
 * served by the program's own message loop on Windows.  The QGuiApplication is made for the first
 * window if the program has none. */

#include <QBackingStore>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QWindow>

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef COWKIT_MOTIF_QT_STATIC
#include <QtPlugin>
Q_IMPORT_PLUGIN (QWindowsIntegrationPlugin)
#endif

#ifdef COWKIT_MOTIF_PRESENT_QRHI
#include "../../cowkit_x11/graphics/gfxfeed.h"
#include "../../cowkit_x11/qt/rhipresent_qt.h"
#endif
#include "XCanvas.h"
#include "XPresenter.h"

namespace cowkit::motif {

namespace {

void
needApp (void)
{
	static int ac = 1;
	static char a0[] = "cowkit";
	static char *av[] = {a0, nullptr};

	if (QCoreApplication::instance())
	    return;
#ifdef _WIN32
	/* the program's own DPI awareness stays as it is: Qt would switch it to per-monitor */
	if (!qEnvironmentVariableIsSet ("QT_QPA_PLATFORM"))
	    qputenv ("QT_QPA_PLATFORM", "windows:dpiawareness=0");
#endif
	/* never deleted: the program may end in any order */
	QGuiApplication *app = new QGuiApplication (ac, av);
	app->setQuitOnLastWindowClosed (false);
}

/* the child window: shows its picture again whenever it is exposed */
class Child : public QWindow
{
    public:
	Child (QWindow *parent, bool rhi) : QWindow(parent)
	{
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	    if (rhi) {
		setSurfaceType (cowx11::be::rhiSurfaceType());
		cowx11::be::rhiPrepareWindow (this);
	    } else
#endif
		setSurfaceType (QSurface::RasterSurface);
	    (void) rhi;
	    /* mouse and keys belong to the window around it */
	    setFlags (Qt::Window | Qt::FramelessWindowHint | Qt::WindowTransparentForInput |
							Qt::WindowDoesNotAcceptFocus);
	    create();
#ifdef _WIN32
	    /* Windows sends a disabled child's mouse messages to its parent */
	    EnableWindow ((HWND)winId(), FALSE);
#endif
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	    if (rhi)
		gpu = std::make_unique<cowx11::be::RhiPresenter> (this);
#endif
	    if (!rhi)
		store = std::make_unique<QBackingStore> (this);
	}
	~Child () override
	{
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	    gpu.reset();
#endif
	    store.reset();
	}

	bool
	show (const XPicture &c)
	{
	    drawn = false;
	    img = QImage ((const uchar *)c.pixels, c.w, c.h, c.w*4, QImage::Format_RGB32).copy();
	    fit();
	    return (paint());
	}

#ifdef COWKIT_MOTIF_PRESENT_QRHI
	/* 0.37.35.17, requested by Forrest Cowcat: the graphics card draws the shapes, all over the window */
	bool
	showDrawn (int w, int h, const cowkit::graphics::GpuFrame &f)
	{
	    const win32rhi::Drawn *d = gpu ? feeder.feed (f) : nullptr;
	    if (!d)
		return (false);
	    if (img.size() != QSize (w, h))
		img = QImage (w, h, QImage::Format_RGB32);
	    img.fill (Qt::black);	/* what is below them: only its size counts */
	    drawn = true;
	    fit();
	    if (!isExposed())
		return (true);		/* exposeEvent asks for it again */
	    if (!gpu->present (img, QRegion(), d))
		return (false);
	    feeder.shown();
	    return (true);
	}
#endif

	void
	fit (void)
	{
	    double r = devicePixelRatio();

	    setGeometry (0, 0, (int)(img.width()/r + .999), (int)(img.height()/r + .999));
	    if (!isVisible())
		setVisible (true);
	}

	bool
	paint (void)
	{
	    if (img.isNull() || !isExposed())
		return (true);		/* exposeEvent will */
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	    if (gpu)
		return (gpu->present (img, QRegion (img.rect())));
#endif
	    double r = devicePixelRatio();
	    QRect all (QPoint (0, 0), size());
	    store->resize (size());
	    store->beginPaint (all);
	    {
		QPainter p (store->paintDevice());
		p.setCompositionMode (QPainter::CompositionMode_Source);
		p.drawImage (QRectF (0, 0, img.width()/r, img.height()/r), img);
	    }
	    store->endPaint();
	    store->flush (all);
	    return (true);
	}

#ifdef COWKIT_MOTIF_PRESENT_QRHI
	bool hdr (bool on, float white, float peak) { return (gpu && gpu->setHdr (on, white, peak)); }
#endif

    protected:
	void
	exposeEvent (QExposeEvent *) override
	{
#ifdef _WIN32
	    if (drawn) {		/* the shapes are the program's: it shows them again */
		InvalidateRect (GetParent ((HWND)winId()), NULL, FALSE);
		return;
	    }
#endif
	    paint();
	}

    private:
	QImage img;
	bool drawn = false;
	std::unique_ptr<QBackingStore> store;
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	cowkit::graphics::Feeder feeder;
	std::unique_ptr<cowx11::be::RhiPresenter> gpu;
#endif
};

class QtPresenter : public XPresenter
{
    public:
	QtPresenter (QWindow *f, bool r) : foreign(f), rhi(r), child(new Child (f, r)) {}
	~QtPresenter () override
	{
	    child.reset();
	    foreign.reset();		/* forgets the program's window, does not close it */
	}

	bool
	present (const XPicture &c) override
	{
	    if (c.w <= 0 || c.h <= 0)
		return (true);
	    bool ok = child->show (c);
	    if (!ok && rhi) {		/* QRhi stopped working: QPainter from now on */
		rhi = false;
		child.reset (new Child (foreign.get(), false));
		ok = child->show (c);
	    }
	    QCoreApplication::sendPostedEvents();
	    return (ok);
	}

	std::string
	info (void) const override
	{
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	    if (rhi)
		return (cowx11::be::presentInfo());
#endif
	    return (std::string ("QPainter (Qt ") + qVersion() + ")");
	}

	std::string
	api (void) const override
	{
	    std::string s = info(), k = "QRhi: ";
	    if (s.compare (0, k.size(), k))
		return ("QPainter");
	    s.erase (0, k.size());
	    return (s.substr (0, s.find (" on ")));
	}
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	bool canDraw (void) const override { return (rhi && cowx11::be::RhiPresenter::canDraw()); }
	bool
	presentDrawn (const XPicture &c, const cowkit::graphics::GpuFrame &f) override
	{
	    if (c.w <= 0 || c.h <= 0)
		return (true);
	    bool ok = child->showDrawn (c.w, c.h, f);
	    QCoreApplication::sendPostedEvents();
	    return (ok);
	}
	bool canHdr (void) const override { return (rhi && !refused && cowx11::be::rhiCanHdr()); }
	bool
	setHdr (bool on, float sdrWhite, float peak) override
	{
	    if (rhi && child->hdr (on, sdrWhite, peak))
		return (true);
	    refused = refused || on;
	    return (!on);
	}
#endif

    private:
	bool refused = false;
	std::unique_ptr<QWindow> foreign;
	bool rhi;
	std::unique_ptr<Child> child;
};

} // namespace

std::unique_ptr<XPresenter>
createPresenterQt (void *window, bool rhi, std::string &why)
{
	needApp();
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	cowx11::be::preferPresenter (XPresenter::preferred().c_str());
#endif
#ifdef COWKIT_MOTIF_PRESENT_QRHI
	if (rhi && !cowx11::be::rhiPresenting()) {
	    why = cowx11::be::presentInfo();
	    rhi = false;
	}
#else
	rhi = false;
#endif
	QWindow *f = QWindow::fromWinId ((WId)window);
	if (!f) {
	    why = "Qt can not use this window";
	    return (nullptr);
	}
	return (std::make_unique<QtPresenter> (f, rhi));
}

} // namespace cowkit::motif
