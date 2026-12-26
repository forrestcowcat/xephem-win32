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

#pragma once

// isNativeWindowVisibleQt (CowKit 0.11.0, requested by Forrest Cowcat: the interface draws only when
// the user can see it -- not when the host has hidden or minimized its window, nor when the window
// is behind other windows (under the host's playlist, or another program's window); only the sound
// goes on, to save the computer's work): whether any part of a native window can be seen on the
// screen.
//
// Qt does not know: for a Qt window inside a window that is not Qt's (a plug-in editor in its host's
// window, after QWindow::fromWinId / setParent) it follows only its own windows, so when the host
// hides its window the Qt window inside still counts as exposed and goes on drawing (Vital 1.0.6.18
// on Linux: 43-45 frames in half a second with the host's window hidden); and no system tells a
// window it is covered. Ask this before each frame, and look again now and then while it says no.
//  - Windows: false when the window or any window it is in is hidden (IsWindowVisible), the outermost
//    one is minimized (IsIconic) or cloaked (another virtual desktop), or nothing of it is left once
//    the windows above it are taken away: at each level, up to the screen, the siblings above it in
//    the stacking order (the host's own windows), and the parent's client area cuts it; at the top,
//    the other programs' windows above it. Windows that do not hide what is behind them do not
//    count: hidden, minimized, cloaked, and layered or click-through ones (overlays such as
//    Discord's or the Game Bar, which may be see-through) -- a window that can be seen must never
//    stop. Window rectangles include Windows 10's invisible resize borders, so a strip of about
//    7 pixels left between windows counts as covered.
//  - Linux, X11: false when the window is not "viewable" (it or a window it is in is not mapped).
//    Covered by other windows: NOT PORTED YET (no system notice; with a compositing window manager
//    X does not report obscured windows) -- counts as visible.
//  - elsewhere (macOS, Wayland, no X11 connection): true -- it cannot tell, and leaves it to Qt's
//    isExposed(). (macOS: NOT PORTED YET -- NSWindow occlusionState and the view's hidden state,
//    when there is a Mac build.)

#include <QWindow>

namespace cowkit::originals {

bool isNativeWindowVisibleQt(WId window);

} // namespace cowkit::originals
