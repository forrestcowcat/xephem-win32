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
/* XPresenter_win32rhi.cpp: an XCanvas shown by CowKit's Win32RHI.  CowKit 0.37.35.04, requested by
 * Forrest Cowcat.  The program's one device is made for the first window: COWKIT_X11_RHI=d3d11|d3d12|
 * opengl|d3d9|vulkan|gles asks for one API, "off" for GDI; else the first that starts, in the order
 * cowkit_x11 uses.  COWKIT_X11_RHI_SOFTWARE=1 takes a software adapter too.  A lost device is made
 * again, at most three times. */

#include <cstdlib>
#include <vector>

#include "win32rhi.h"
#include "../../cowkit_x11/graphics/gfxfeed.h"
#include "XCanvas.h"
#include "XPresenter.h"

namespace cowkit::motif {

namespace {

int nlive;		/* presenters there are: stop() only with none */
int nlost;
bool failed;		/* given up for good */

bool
startDevice (std::string &why)
{
	static const win32rhi::Api order[] = {win32rhi::Api::D3D11, win32rhi::Api::D3D12,
	    win32rhi::Api::OpenGL, win32rhi::Api::D3D9, win32rhi::Api::Vulkan};
	const char *want = std::getenv ("COWKIT_X11_RHI");
	const char *soft = std::getenv ("COWKIT_X11_RHI_SOFTWARE");
	std::string w = want ? want : "auto";
	bool sw = soft && *soft == '1';

	if (win32rhi::started() != win32rhi::Api::None)
	    return (true);
	if (failed)
	    return (false);
	if (w == "off")
	    why = "COWKIT_X11_RHI=off";
	else if (!w.empty() && w != "auto") {
	    win32rhi::Api a = win32rhi::apiOfKey (w);
	    if (a == win32rhi::Api::None)
		why = "COWKIT_X11_RHI=" + w + ": no such API";
	    else if (win32rhi::start (a, sw, why))
		return (true);
	} else if (XPresenter::preferred() == "off")
	    why = "off: chosen in the menu";
	else {
	    win32rhi::Api first = win32rhi::apiOfKey (XPresenter::preferred());
	    std::vector<win32rhi::Api> list;
	    if (first != win32rhi::Api::None)
		list.push_back (first);
	    for (win32rhi::Api a : order)
		if (a != first)
		    list.push_back (a);
	    for (win32rhi::Api a : list) {
		std::string y;
		if (win32rhi::start (a, sw, y))
		    return (true);
		why += (why.empty() ? "" : "; ") + y;
	    }
	}
	failed = true;
	return (false);
}

class RhiPresenter : public XPresenter
{
    public:
	RhiPresenter (void *w, win32rhi::Presenter *pr) : window(w), p(pr) { nlive++; }
	~RhiPresenter () override
	{
	    p.reset();
	    nlive--;
	}

	bool present (const XPicture &c) override { return (show (c, NULL)); }
	bool canDraw (void) const override { return (p && p->canDraw()); }
	bool
	presentDrawn (const XPicture &c, const cowkit::graphics::GpuFrame &f) override
	{
	    const win32rhi::Drawn *d = feeder.feed (f);
	    if (!d || !show (c, d))
		return (false);
	    feeder.shown();
	    return (true);
	}

	bool
	show (const XPicture &c, const win32rhi::Drawn *drawn)
	{
	    auto put = [&] (const win32rhi::Image &i, const win32rhi::Rect *r, int n) {
		return (drawn ? p->presentDrawn (i, i.width, i.height, r, n, 0, *drawn) :
				p->present (i, i.width, i.height, r, n, 0));
	    };
	    win32rhi::Image im;
	    const win32rhi::Rect *d = (const win32rhi::Rect *)(const void *)c.dirty;
	    static_assert (sizeof (win32rhi::Rect) == 4*sizeof (int), "x, y, w, h");

	    if (c.w <= 0 || c.h <= 0)
		return (true);
	    if (!p)
		return (false);
	    im.pixels = c.pixels;
	    im.width = im.stride = c.w;
	    im.height = c.h;
	    win32rhi::Result r = put (im, d, c.n);
	    if (r == win32rhi::Result::DeviceLost && nlive == 1 && nlost++ < 3) {
		std::string why;
		p.reset();
		win32rhi::stop();
		if (startDevice (why))
		    p.reset (win32rhi::createPresenter (window, why));
		if (p && hdr.on && !p->setHdr (hdr))
		    p.reset();		/* the pixels are HDR's: the caller asks anew */
		if (p)
		    r = put (im, nullptr, -1);
	    }
	    return (r == win32rhi::Result::Ok);
	}

	std::string info (void) const override { return (std::string ("Win32RHI: ") + win32rhi::info()); }
	std::string api (void) const override { return (win32rhi::displayName (win32rhi::started())); }
	bool
	canHdr (void) const override
	{
	    win32rhi::Api a = win32rhi::started();
	    return (!refused && (a == win32rhi::Api::D3D11 || a == win32rhi::Api::D3D12));
	}
	bool
	setHdr (bool on, float sdrWhite, float peak) override
	{
	    win32rhi::Hdr h;
	    h.on = on;
	    h.sdrWhite = sdrWhite;
	    h.peak = peak;
	    if (!p || !p->setHdr (h)) {
		refused = refused || on;
		return (!on);
	    }
	    hdr = h;
	    return (true);
	}
	bool flips (void) const override { return (true); }

    private:
	void *window;
	cowkit::graphics::Feeder feeder;
	win32rhi::Hdr hdr;
	bool refused = false;		/* HDR was tried and did not work here */
	std::unique_ptr<win32rhi::Presenter> p;
};

} // namespace

std::unique_ptr<XPresenter>
createPresenterWin32RHI (void *window, std::string &why)
{
	if (!startDevice (why))
	    return (nullptr);
	win32rhi::Presenter *p = win32rhi::createPresenter (window, why);
	if (!p)
	    return (nullptr);
	return (std::make_unique<RhiPresenter> (window, p));
}

} // namespace cowkit::motif
