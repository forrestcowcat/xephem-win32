/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// QrhiPresenter_qt.h -- CowKit 0.37.35.55.02 (requested by Forrest Cowcat: "Win32 + QRHI"): from Nestopia Qt 1.540.98,
// where the original Nestopia 1.40 Win32 GUI (no Qt) shows its picture through Qt's QRhi (NST_GUI=WIN32,
// NST_VIDEO=QRHI). The same job as CowKit's Win32RHI presenter (win32rhi.h), the other way round: a program that
// is not a Qt program puts a CPU image on its own window (an HWND) with Qt's QRhi -- Direct3D 11, Direct3D 12,
// OpenGL, and Direct3D 9 when Qt has not_cowkit's QRhi D3D9 backend (Windows XP).
//
// This header is plain C++11 with no Qt and no Windows header (the window is a void* HWND), so a C++14 program
// such as the original Nestopia includes it as it is; the Qt part is all in the .cpp (C++17). The shapes follow
// win32rhi.h, so a program written for one can switch to the other by its names.
//
// How: start() makes a QGuiApplication if there is none (with "-platform windows:dpiawareness=0", so the program's
// DPI awareness stays as it was), then the program's one QRhi. A Presenter wraps the window as a foreign QWindow
// (QWindow::fromWinId: Qt neither subclasses nor destroys it) and makes a swap chain on it; present() uploads the
// image to a texture and draws it over the whole client area, nearest neighbour, without waiting for the display.
// The program's own message loop goes on as it is (the messages Qt posts to itself are dispatched by it).

#ifndef COWKIT_ORIGINALS_QRHIPRESENTER_QT_H
#define COWKIT_ORIGINALS_QRHIPRESENTER_QT_H

#include <cstdint>
#include <string>

namespace cowkit
{
  namespace originals
  {
    namespace qrhi
    {
      enum class Api { None, D3D11, D3D12, D3D9, OpenGL };

      // keys: d3d11 d3d12 d3d9 opengl; anything else: None
      const char* key(Api api);
      const char* displayName(Api api);
      Api apiOfKey(const char* key);

      // whether this build can make the API at all: D3D9 needs a Qt with not_cowkit's D3D9 backend and shaders
      // built with fxc (SM3)
      bool built(Api api);

      // 32 bits a pixel, 0x00RRGGBB (the top byte not looked at), rows top to bottom, stride in pixels: a
      // top-down 32-bit BI_RGB DIB
      struct Image
      {
        const std::uint32_t* pixels;
        int width, height, stride;
      };

      enum class Result
      {
        Ok,
        DeviceLost,   // stop(), start() again, new presenters
        Failed        // something else: show the picture another way
      };

      // the program's one QRhi. false: not possible, nothing left behind, the reason in why
      bool start(Api api, std::string& why);
      void stop();                  // every Presenter gone first
      Api started();
      const char* info();           // "Direct3D 11 on <adapter>"

      class Presenter
      {
      public:
        virtual ~Presenter() {}
        // the image over the whole client area (stretched by nearest neighbour if the sizes differ)
        virtual Result present(const Image& image) = 0;
      };

      Presenter* createPresenter(void* hwnd, std::string& why);   // nullptr: not possible (why says)
    }
  }
}

#endif
