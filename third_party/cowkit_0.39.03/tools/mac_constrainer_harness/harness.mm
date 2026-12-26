/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * The harness for the macOS window size hook (not part of the build): GNUstep or AppKit, Qt 6.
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

// CowKit 0.36.0: harness for NativeWindowConstrainer_mac.mm (JUCE's ComponentPeer::setConstrainer on macOS).
// Not part of CowKit's build: run.sh builds it with GNUstep on Linux (or clang on a Mac). It checks, against
// JUCE 6.0.5's NSViewComponentPeer arithmetic written out again here (windowWillResize -> constrainRect ->
// checkBounds), the size given back for random windows and proposed sizes, the edges reported to the
// constrainer, the limits (all screens' work areas), live resize start / end, Qt's own delegate method called
// first, and the hook coming off (nullptr, the window closing).
#include <cowkit_juce/juce_gui_basics/native/NativeWindowConstrainer_qt.h>
#include <cowkit_juce/juce_gui_basics/layout/ComponentBoundsConstrainer_qt.h>

#include <QGuiApplication>
#include <QScreen>

#import <AppKit/AppKit.h>
#include <objc/runtime.h>

#include <cmath>
#include <cstdio>
#include <random>

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; if (failures < 20) { std::printf("FAIL line %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } } while (0)

struct Recording : cowkit::juce::ComponentBoundsConstrainer {
  QRect in_bounds, previous, limits;
  bool top = false, left = false, bottom = false, right = false;
  int calls = 0, starts = 0, ends = 0;
  void checkBounds(QRect& bounds, const QRect& old, const QRect& lim, bool t, bool l, bool b, bool r) override {
    in_bounds = bounds; previous = old; limits = lim; top = t; left = l; bottom = b; right = r; ++calls;
    cowkit::juce::ComponentBoundsConstrainer::checkBounds(bounds, old, lim, t, l, b, r);
  }
  void resizeStart() override { ++starts; }
  void resizeEnd() override { ++ends; }
};

static int qt_own_calls = 0;
@interface FakeQtDelegate : NSObject
@end
@implementation FakeQtDelegate
- (NSSize) windowWillResize: (NSWindow*) window toSize: (NSSize) size { (void)window; ++qt_own_calls; size.width += 2; return size; }
@end
@interface FakeQtDelegatePlain : NSObject
@end
@implementation FakeQtDelegatePlain
@end

static CGFloat mainHeight() { return [[[NSScreen screens] objectAtIndex: 0] frame].size.height; }

int main(int argc, char** argv) {
  NSAutoreleasePool* pool = [[NSAutoreleasePool alloc] init];
  QGuiApplication app(argc, argv);
  [NSApplication sharedApplication];
  QRect limits;
  for (QScreen* s : QGuiApplication::screens()) limits = limits.united(s->availableGeometry());

  NSUInteger style = NSTitledWindowMask | NSResizableWindowMask | NSClosableWindowMask;
  std::mt19937 rng(71);
  int scenarios = 0;
  for (int with_qt_method = 0; with_qt_method < 2; ++with_qt_method) {
    NSWindow* window = [[NSWindow alloc] initWithContentRect: NSMakeRect(100, 100, 600, 400) styleMask: style
                                                     backing: NSBackingStoreBuffered defer: YES];
    [window setReleasedWhenClosed: NO];
    id qt_delegate = with_qt_method ? (id)[[FakeQtDelegate alloc] init] : (id)[[FakeQtDelegatePlain alloc] init];
    [window setDelegate: qt_delegate];
    Class qt_class = object_getClass(qt_delegate);

    Recording c;
    c.setMinimumSize(400, 300);
    c.setFixedAspectRatio(1.6);
    cowkit::juce::setPeerConstrainerForNSWindow((__bridge void*)window, &c);
    CHECK(object_getClass(qt_delegate) != qt_class, "delegate class not changed");
    CHECK([window delegate] == qt_delegate, "delegate not Qt's");
    CHECK(class_getSuperclass(object_getClass(qt_delegate)) == qt_class, "not a subclass of Qt's");

    for (int i = 0; i < 1000; ++i, ++scenarios) {
      NSRect frame = NSMakeRect(rng() % 400, rng() % 300, 300 + rng() % 900, 200 + rng() % 700);
      [window setFrame: frame display: NO];
      frame = [window frame];
      NSSize proposed = NSMakeSize(50 + rng() % 1500, 50 + rng() % 1000);
      if (rng() % 4 == 0) proposed.width = frame.size.width;
      if (rng() % 4 == 0) proposed.height = frame.size.height;
      qt_own_calls = 0;
      NSSize got = [[window delegate] windowWillResize: window toSize: proposed];

      // (JUCE: Qt's own result, then the frame with its top left kept, flipped, rounded, checked)
      NSSize p = proposed;
      if (with_qt_method) p.width += 2;
      NSRect r = frame;
      r.origin.y -= p.height - r.size.height;
      r.size = p;
      CGFloat h = mainHeight();
      QRect pos(std::lround(r.origin.x), std::lround(h - (r.origin.y + r.size.height)),
                std::lround(r.size.width), std::lround(r.size.height));
      QRect orig(std::lround(frame.origin.x), std::lround(h - (frame.origin.y + frame.size.height)),
                 std::lround(frame.size.width), std::lround(frame.size.height));
      bool t = pos.y() != orig.y() && pos.bottom() == orig.bottom();
      bool l = pos.x() != orig.x() && pos.right() == orig.right();
      bool b = pos.y() == orig.y() && pos.y() + pos.height() != orig.y() + orig.height();
      bool rr = pos.x() == orig.x() && pos.x() + pos.width() != orig.x() + orig.width();
      QRect expected = pos;
      cowkit::juce::ComponentBoundsConstrainer plain;
      plain.setMinimumSize(400, 300);
      plain.setFixedAspectRatio(1.6);
      plain.checkBounds(expected, orig, limits, t, l, b, rr);

      CHECK(qt_own_calls == with_qt_method, "Qt's own method calls %d", qt_own_calls);
      CHECK(c.in_bounds == pos, "bounds in %d,%d %dx%d vs %d,%d %dx%d", c.in_bounds.x(), c.in_bounds.y(),
            c.in_bounds.width(), c.in_bounds.height(), pos.x(), pos.y(), pos.width(), pos.height());
      CHECK(c.previous == orig, "previous");
      CHECK(c.limits == limits, "limits");
      CHECK(c.top == t && c.left == l && c.bottom == b && c.right == rr, "edges %d%d%d%d vs %d%d%d%d",
            c.top, c.left, c.bottom, c.right, t, l, b, rr);
      CHECK(std::lround(got.width) == expected.width() && std::lround(got.height) == expected.height(),
            "size %.0fx%.0f vs %dx%d", got.width, got.height, expected.width(), expected.height());
    }

    NSNotificationCenter* centre = [NSNotificationCenter defaultCenter];
    [centre postNotificationName: NSWindowWillStartLiveResizeNotification object: window];
    [centre postNotificationName: NSWindowDidEndLiveResizeNotification object: window];
    [centre postNotificationName: NSWindowDidEndLiveResizeNotification object: window];
    CHECK(c.starts == 1 && c.ends == 2, "start / end %d %d", c.starts, c.ends);

    // (another window's notifications are not this one's)
    NSWindow* other = [[NSWindow alloc] initWithContentRect: NSMakeRect(0, 0, 100, 100) styleMask: style
                                                    backing: NSBackingStoreBuffered defer: YES];
    [centre postNotificationName: NSWindowWillStartLiveResizeNotification object: other];
    CHECK(c.starts == 1, "other window's start counted");

    // (nullptr: the hook off; Qt's class back; on again; then closing takes it off)
    int calls = c.calls;
    cowkit::juce::setPeerConstrainerForNSWindow((__bridge void*)window, nullptr);
    CHECK(object_getClass(qt_delegate) == qt_class, "class not restored");
    if (with_qt_method) [[window delegate] windowWillResize: window toSize: NSMakeSize(10, 10)];
    [centre postNotificationName: NSWindowWillStartLiveResizeNotification object: window];
    CHECK(c.calls == calls && c.starts == 1, "still hooked after nullptr");

    cowkit::juce::setPeerConstrainerForNSWindow((__bridge void*)window, &c);
    CHECK(object_getClass(qt_delegate) != qt_class, "not hooked again");
    [window close];
    CHECK(object_getClass(qt_delegate) == qt_class, "class not restored on close");
    [centre postNotificationName: NSWindowWillStartLiveResizeNotification object: window];
    CHECK(c.starts == 1, "still hooked after close");
  }

  std::printf("%d scenarios, %s: %d failed\n", scenarios, failures ? "FAILED" : "ALL PASSED", failures);
  [pool release];
  return failures ? 1 : 0;
}
