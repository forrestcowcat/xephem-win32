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

// Only for running the harness on Linux with GNUstep (not on a Mac): two notification names and two NSWindow
// methods that macOS has had since 10.6 / 10.7 and GNUstep 0.30 has not. Not part of CowKit's build.
#import <AppKit/AppKit.h>
static NSString* const NSWindowWillStartLiveResizeNotification = @"NSWindowWillStartLiveResizeNotification";
static NSString* const NSWindowDidEndLiveResizeNotification = @"NSWindowDidEndLiveResizeNotification";
@interface NSWindow (CowkitHarnessCompat)
- (BOOL) inLiveResize;
- (void) setMinFullScreenContentSize: (NSSize) size;
@end
@implementation NSWindow (CowkitHarnessCompat)
- (BOOL) inLiveResize { return NO; }
- (void) setMinFullScreenContentSize: (NSSize) size { (void)size; }
@end
