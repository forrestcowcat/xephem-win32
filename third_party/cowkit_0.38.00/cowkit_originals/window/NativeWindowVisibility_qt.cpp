/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts. isNativeWindowVisibleQt was first written
 * for his Qt port of Vital (1.0.6.19, RhiWindow) as the port's own code (the original has nothing
 * of it); no Vital or JUCE code is used.
 * Needs Qt 6 Gui; on Linux libxcb (Qt's X11 connection), on Windows user32.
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

#include "cowkit_originals/window/NativeWindowVisibility_qt.h"

#if defined(_WIN32)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <dwmapi.h>
#elif defined(COWKIT_ORIGINALS_XCB)
  #include <QGuiApplication>
  #include <xcb/xcb.h>
  #include <cstdlib>
#endif

namespace cowkit::originals {

#if defined(_WIN32)
namespace {

bool isCloaked(HWND window) {
  DWORD cloaked = 0;
  return SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0;
}

// whether a window above ours hides what is behind it
bool hidesWhatIsBehind(HWND window) {
  if (!IsWindowVisible(window) || IsIconic(window) || isCloaked(window))
    return false;
  LONG_PTR extended = GetWindowLongPtrW(window, GWL_EXSTYLE);
  return (extended & (WS_EX_LAYERED | WS_EX_TRANSPARENT)) == 0;
}

void subtractRect(HRGN region, const RECT& rect) {
  HRGN cut = CreateRectRgnIndirect(&rect);
  CombineRgn(region, region, cut, RGN_DIFF);
  DeleteObject(cut);
}

void intersectRect(HRGN region, const RECT& rect) {
  HRGN keep = CreateRectRgnIndirect(&rect);
  CombineRgn(region, region, keep, RGN_AND);
  DeleteObject(keep);
}

} // namespace
#endif

bool isNativeWindowVisibleQt(WId window) {
  if (window == 0)
    return false;
#if defined(_WIN32)
  HWND handle = reinterpret_cast<HWND>(window);
  if (!IsWindow(handle) || !IsWindowVisible(handle))
    return false;
  HWND outermost = GetAncestor(handle, GA_ROOT);
  if (outermost && (IsIconic(outermost) || isCloaked(outermost)))
    return false;

  RECT own;
  if (!GetWindowRect(handle, &own) || IsRectEmpty(&own))
    return false;
  HRGN visible = CreateRectRgnIndirect(&own);
  // from our window out to the top level: at each level the siblings above it (or, at the top, the
  // other top-level windows above it) take away what they cover, and the parent's client area cuts
  for (HWND level = handle; level != nullptr;) {
    for (HWND above = GetWindow(level, GW_HWNDPREV); above != nullptr; above = GetWindow(above, GW_HWNDPREV)) {
      RECT rect;
      if (hidesWhatIsBehind(above) && GetWindowRect(above, &rect))
        subtractRect(visible, rect);
    }
    bool child = (GetWindowLongPtrW(level, GWL_STYLE) & WS_CHILD) != 0;
    HWND parent = child ? GetParent(level) : nullptr;
    if (parent == nullptr)
      break;
    RECT client;
    if (GetClientRect(parent, &client)) {
      MapWindowPoints(parent, nullptr, reinterpret_cast<POINT*>(&client), 2);
      intersectRect(visible, client);
    }
    level = parent;
  }
  RECT screen = { GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), 0, 0 };
  screen.right = screen.left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
  screen.bottom = screen.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
  intersectRect(visible, screen);

  RECT box;
  int kind = GetRgnBox(visible, &box);
  DeleteObject(visible);
  return kind != NULLREGION && kind != ERROR;
#elif defined(COWKIT_ORIGINALS_XCB)
  auto* x11 = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QX11Application>() : nullptr;
  xcb_connection_t* connection = x11 ? x11->connection() : nullptr;
  if (!connection)
    return true;   // (not X11: cannot tell)
  xcb_get_window_attributes_cookie_t cookie =
      xcb_get_window_attributes(connection, static_cast<xcb_window_t>(window));
  xcb_get_window_attributes_reply_t* reply = xcb_get_window_attributes_reply(connection, cookie, nullptr);
  if (!reply)
    return false;   // (the window is gone)
  bool viewable = reply->map_state == XCB_MAP_STATE_VIEWABLE;
  std::free(reply);
  return viewable;
#else
  return true;
#endif
}

} // namespace cowkit::originals
