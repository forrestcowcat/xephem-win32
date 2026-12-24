/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Win32RHI: CowKit's own graphics layer for Windows, with no Qt -- one small interface over the GPU APIs
 * (Direct3D 11 first; Direct3D 12, Vulkan, Direct3D 9 later), in the spirit of Qt's QRhi.  Its first
 * user: cowkit_x11's Win32 windows (tier 3a, MINE), which it presents: GDI draws the X picture, Win32RHI
 * shows it, and when it cannot, GDI shows it itself.  Written from scratch (Forrest Cowcat, 2026-12-18:
 * "那就自己写 开始").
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
// rhi_d3d12.h -- [patched] CowKit 0.37.19 (tier 3a-R3), requested by Forrest Cowcat.  Win32RHI's Direct3D 12
// backend, as win32rhi.cpp calls it (internal).
#ifndef COWKIT_WIN32RHI_D3D12_H
#define COWKIT_WIN32RHI_D3D12_H

#include "../win32rhi.h"

namespace win32rhi {
namespace d3d12 {

bool start(bool allowSoftware, std::string& why);
void stop();
const char* info();
Presenter* createPresenter(void* hwnd, std::string& why);

}  // namespace d3d12
}  // namespace win32rhi

#endif
