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
/* XPresenter.cpp: see XPresenter.h.  CowKit 0.37.35.04, requested by Forrest Cowcat. */

#include "XCanvas.h"
#include "XPresenter.h"
#ifdef COWKIT_MOTIF_PRESENT_WIN32RHI
#include "win32rhi.h"
#endif
#ifdef COWKIT_MOTIF_PRESENT_QRHI
namespace cowx11::be {
const char *presenterKeys (void);
}
#endif

namespace cowkit::motif {

static std::string &
choice (void)
{
	static std::string s;
	return (s);
}

void XPresenter::prefer (const std::string &api) { choice() = api; }
const std::string &XPresenter::preferred (void) { return (choice()); }

std::string
XPresenter::apis (void)
{
#if defined(COWKIT_MOTIF_PRESENT_WIN32RHI)
	std::string s;
	for (win32rhi::Api a : {win32rhi::Api::D3D11, win32rhi::Api::D3D12, win32rhi::Api::D3D9,
						    win32rhi::Api::OpenGL, win32rhi::Api::Vulkan})
	    s += (s.empty() ? "" : " ") + std::string (win32rhi::key (a));
	return (s);
#elif defined(COWKIT_MOTIF_PRESENT_QRHI)
	return (cowx11::be::presenterKeys());
#else
	return ("");
#endif
}

/* 0.37.35.19: why a window is shown by GDI although a graphics API was wanted; the first reason stays */
static std::string &
reason (void)
{
	static std::string s;
	return (s);
}

const std::string &XPresenter::trouble (void) { return (reason()); }

void
XPresenter::setTrouble (const std::string &why)
{
	if (reason().empty())
	    reason() = why;
}

bool
XPresenter::present (const XCanvas &c)
{
	return (present (XPicture {c.pixels(), c.width(), c.height(), nullptr, -1}));
}

std::unique_ptr<XPresenter>
XPresenter::create (void *window, std::string &why, bool plain)
{
	std::unique_ptr<XPresenter> p;

	why.clear();
#if defined(COWKIT_MOTIF_PRESENT_WIN32RHI)
	if (!plain)
	    p = createPresenterWin32RHI (window, why);
#elif defined(COWKIT_MOTIF_PRESENT_QRHI)
	p = createPresenterQt (window, !plain, why);
#elif defined(COWKIT_MOTIF_PRESENT_QPAINTER)
	p = createPresenterQt (window, false, why);
#endif
	(void) plain;
#if defined(_WIN32) || defined(COWKIT_MOTIF_ON_WINAPI)	/* 0.38.08: YOURS */
	if (!p)
	    p = createPresenterWin32 (window);
#endif
	return (p);
}

} // namespace cowkit::motif
