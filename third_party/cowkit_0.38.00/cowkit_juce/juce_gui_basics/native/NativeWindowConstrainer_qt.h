/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt 6 (Gui, Widgets); on macOS its .mm needs AppKit.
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

// JUCE's ComponentPeer::setConstrainer for a Qt top-level window on macOS (CowKit 0.36.0). JUCE's own macOS
// window (juce_mac_NSViewComponentPeer.mm, JUCE 6.0.5) checks every size while the window is dragged larger or
// smaller: its window's windowWillResize:toSize: hands the size to the constrainer's checkBounds (the screens' work
// areas as limits, the edges being dragged worked out as JUCE does) and gives back what it says; the window's
// live resize start / end call the constrainer's resizeStart / resizeEnd, and the start sets the smallest full
// screen size (the constrainer's smallest width, any height). Qt has no hook for a size while it is dragged on
// macOS, so this adds one to Qt's own NSWindow: its delegate (Qt's QNSWindowDelegate, which Qt keeps owning)
// gets a subclass of its class made at run time with windowWillResize:toSize: (Qt's own, if its delegate has
// one, first), and the delegate watches the window's live resize start / end and its closing.
// Written from JUCE's behaviour, no JUCE code used.
//
// Differences from JUCE: JUCE skips the check while its window zooms (its own zoom:); Qt's window is not JUCE's,
// so if macOS asks the delegate while zooming, the size is checked then too. JUCE's sendModalInputAttemptIfBlocked
// (a modal component elsewhere told the window was touched) is not here. Windows: Vital's standalone does the
// same with WM_SIZING in its window (Qt's nativeEvent); Linux: the window manager decides, as JUCE.
//
// setPeerConstrainer (window, constrainer): the window must be a shown top-level widget (Qt has made its
// NSWindow); nullptr takes the hook off again (the delegate's class back as it was). When the NSWindow closes
// (Qt closes it when it deletes the window) the hook comes off by itself. The constrainer is not owned.

#include <QtGlobal>

QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit::juce {

  class ComponentBoundsConstrainer;

#if defined(__APPLE__) || defined(COWKIT_MAC_CONSTRAINER_HARNESS)  // (the harness: tools/mac_constrainer_harness)
  void setPeerConstrainer(QWidget* window, ComponentBoundsConstrainer* constrainer);
  // The same for an NSWindow (an NSWindow*, as void* so that C++ files can call it).
  void setPeerConstrainerForNSWindow(void* ns_window, ComponentBoundsConstrainer* constrainer);
#endif

}  // namespace cowkit::juce
