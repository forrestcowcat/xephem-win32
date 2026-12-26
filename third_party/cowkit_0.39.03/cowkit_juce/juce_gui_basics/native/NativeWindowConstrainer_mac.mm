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

// See NativeWindowConstrainer_qt.h. Manual reference counting (no ARC): nothing here is retained beyond the
// window's own; the delegate stays Qt's.

#include "NativeWindowConstrainer_qt.h"

#include "../layout/ComponentBoundsConstrainer_qt.h"

#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <QWidget>

#import <AppKit/AppKit.h>
#include <objc/runtime.h>

#include <cmath>
#include <string>
#include <unordered_map>

namespace {

  struct PeerState {
    cowkit::juce::ComponentBoundsConstrainer* constrainer = nullptr;
    id delegate = nullptr;
    Class original_class = nullptr;
    bool is_first_live_resize = false;
    bool is_stretching_top = false;
    bool is_stretching_left = false;
    bool is_stretching_bottom = false;
    bool is_stretching_right = false;
  };

  // (one entry for each NSWindow with a constrainer; the application's thread only, as JUCE's peers)
  std::unordered_map<void*, PeerState>& peerStates() {
    static std::unordered_map<void*, PeerState> states;
    return states;
  }

  PeerState* findState(NSWindow* window) {
    auto found = peerStates().find(static_cast<void*>(window));
    return found == peerStates().end() ? nullptr : &found->second;
  }

  // (JUCE's getMainScreenHeight / flipScreenRect: macOS counts y up from the bottom of the first screen; JUCE
  // and Qt count down from its top)
  CGFloat mainScreenHeight() {
    if ([[NSScreen screens] count] == 0)
      return 0.0;
    return [[[NSScreen screens] objectAtIndex: 0] frame].size.height;
  }

  NSRect flippedScreenRect(NSRect r) {
    r.origin.y = mainScreenHeight() - (r.origin.y + r.size.height);
    return r;
  }

  // (JUCE's convertToRectInt: each value rounded)
  QRect toQRect(NSRect r) {
    return QRect(static_cast<int>(std::lround(r.origin.x)), static_cast<int>(std::lround(r.origin.y)),
                 static_cast<int>(std::lround(r.size.width)), static_cast<int>(std::lround(r.size.height)));
  }

  // (JUCE's Desktop::getDisplays().getTotalBounds (true): the work areas of all screens together)
  QRect totalUserAreas() {
    QRect total;
    for (QScreen* screen : QGuiApplication::screens())
      total = total.united(screen->availableGeometry());
    return total;
  }

  // (JUCE's NSViewComponentPeer::constrainRect; the desktop scale is 1 here, Qt's coordinates being macOS's
  // points)
  NSRect constrainRect(NSWindow* window, PeerState& state, NSRect r) {
    QRect pos = toQRect(flippedScreenRect(r));
    QRect original = toQRect(flippedScreenRect([window frame]));
    QRect screen_bounds = totalUserAreas();

    bool in_live_resize = [window inLiveResize];
    if (!in_live_resize || state.is_first_live_resize) {
      state.is_first_live_resize = false;
      int pos_bottom = pos.y() + pos.height();
      int pos_right = pos.x() + pos.width();
      int original_bottom = original.y() + original.height();
      int original_right = original.x() + original.width();
      state.is_stretching_top = pos.y() != original.y() && pos_bottom == original_bottom;
      state.is_stretching_left = pos.x() != original.x() && pos_right == original_right;
      state.is_stretching_bottom = pos.y() == original.y() && pos_bottom != original_bottom;
      state.is_stretching_right = pos.x() == original.x() && pos_right != original_right;
    }

    state.constrainer->checkBounds(pos, original, screen_bounds,
                                   state.is_stretching_top, state.is_stretching_left,
                                   state.is_stretching_bottom, state.is_stretching_right);

    return flippedScreenRect(NSMakeRect(pos.x(), pos.y(), pos.width(), pos.height()));
  }

  // windowWillResize:toSize: (JUCE's windowWillResize): the size macOS proposes, the window's top left kept
  NSSize cowkitWindowWillResize(id self, SEL selector, NSWindow* window, NSSize proposed_frame_size) {
    PeerState* state = findState(window);
    if (state == nullptr)
      return proposed_frame_size;

    if (class_respondsToSelector(state->original_class, selector)) {
      using Implementation = NSSize (*)(id, SEL, NSWindow*, NSSize);
      Implementation qt_own = reinterpret_cast<Implementation>(
          class_getMethodImplementation(state->original_class, selector));
      proposed_frame_size = qt_own(self, selector, window, proposed_frame_size);
    }

    NSRect frame_rect = [window frame];
    frame_rect.origin.y -= proposed_frame_size.height - frame_rect.size.height;
    frame_rect.size = proposed_frame_size;
    frame_rect = constrainRect(window, *state, frame_rect);
    return frame_rect.size;
  }

  // (JUCE's liveResizingStart, with setFullScreenSizeConstraints)
  void cowkitWillStartLiveResize(id self, SEL selector, NSNotification* notification) {
    (void)self;
    (void)selector;
    NSWindow* window = static_cast<NSWindow*>([notification object]);
    PeerState* state = findState(window);
    if (state == nullptr)
      return;
    state->constrainer->resizeStart();
    state->is_first_live_resize = true;
    [window setMinFullScreenContentSize: NSMakeSize(static_cast<CGFloat>(state->constrainer->getMinimumWidth()),
                                                    0.0)];
  }

  // (JUCE's liveResizingEnd)
  void cowkitDidEndLiveResize(id self, SEL selector, NSNotification* notification) {
    (void)self;
    (void)selector;
    PeerState* state = findState(static_cast<NSWindow*>([notification object]));
    if (state != nullptr)
      state->constrainer->resizeEnd();
  }

  void removeHook(NSWindow* window);

  void cowkitWillClose(id self, SEL selector, NSNotification* notification) {
    (void)self;
    (void)selector;
    removeHook(static_cast<NSWindow*>([notification object]));
  }

  // The subclass of the delegate's class: made once for each class, named after it.
  Class constrainedClassFor(Class original_class) {
    std::string name = std::string("CowkitConstrained_") + class_getName(original_class);
    Class existing = objc_getClass(name.c_str());
    if (existing != nullptr)
      return existing;

    Class subclass = objc_allocateClassPair(original_class, name.c_str(), 0);
    if (subclass == nullptr)
      return nullptr;
    std::string resize_types = std::string(@encode(NSSize)) + "@:@" + @encode(NSSize);
    class_addMethod(subclass, @selector(windowWillResize:toSize:),
                    reinterpret_cast<IMP>(cowkitWindowWillResize), resize_types.c_str());
    class_addMethod(subclass, @selector(cowkitWillStartLiveResize:),
                    reinterpret_cast<IMP>(cowkitWillStartLiveResize), "v@:@");
    class_addMethod(subclass, @selector(cowkitDidEndLiveResize:),
                    reinterpret_cast<IMP>(cowkitDidEndLiveResize), "v@:@");
    class_addMethod(subclass, @selector(cowkitWillClose:),
                    reinterpret_cast<IMP>(cowkitWillClose), "v@:@");
    objc_registerClassPair(subclass);
    return subclass;
  }

  void removeHook(NSWindow* window) {
    PeerState* state = findState(window);
    if (state == nullptr)
      return;
    id delegate = state->delegate;
    [[NSNotificationCenter defaultCenter] removeObserver: delegate name: nullptr object: window];
    object_setClass(delegate, state->original_class);
    peerStates().erase(static_cast<void*>(window));
    // (set again so that the window asks its delegate afresh what it answers)
    [window setDelegate: nullptr];
    [window setDelegate: delegate];
  }

  void addHook(NSWindow* window, cowkit::juce::ComponentBoundsConstrainer* constrainer) {
    if (PeerState* state = findState(window)) {
      state->constrainer = constrainer;
      return;
    }

    id delegate = [window delegate];
    if (delegate == nullptr)
      return;
    Class original_class = object_getClass(delegate);
    Class subclass = constrainedClassFor(original_class);
    if (subclass == nullptr)
      return;

    PeerState state;
    state.constrainer = constrainer;
    state.delegate = delegate;
    state.original_class = original_class;
    peerStates()[static_cast<void*>(window)] = state;

    object_setClass(delegate, subclass);
    [window setDelegate: nullptr];
    [window setDelegate: delegate];

    NSNotificationCenter* centre = [NSNotificationCenter defaultCenter];
    [centre addObserver: delegate selector: @selector(cowkitWillStartLiveResize:)
                   name: NSWindowWillStartLiveResizeNotification object: window];
    [centre addObserver: delegate selector: @selector(cowkitDidEndLiveResize:)
                   name: NSWindowDidEndLiveResizeNotification object: window];
    [centre addObserver: delegate selector: @selector(cowkitWillClose:)
                   name: NSWindowWillCloseNotification object: window];
  }

}  // namespace

namespace cowkit::juce {

  void setPeerConstrainerForNSWindow(void* ns_window, ComponentBoundsConstrainer* constrainer) {
    NSWindow* window = static_cast<NSWindow*>(ns_window);
    if (window == nullptr)
      return;
    if (constrainer == nullptr)
      removeHook(window);
    else
      addHook(window, constrainer);
  }

  void setPeerConstrainer(QWidget* window, ComponentBoundsConstrainer* constrainer) {
    if (window == nullptr || !window->isWindow())
      return;
    // (winId: Qt's NSView for the window; its NSWindow)
    NSView* view = reinterpret_cast<NSView*>(window->winId());
    if (view == nullptr)
      return;
    setPeerConstrainerForNSWindow(static_cast<void*>([view window]), constrainer);
  }

}  // namespace cowkit::juce
