/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
// Host.h -- CowKit 0.39.02 (the interface only; what is behind it: NOT PORTED YET), requested by Forrest Cowcat: what the desk needs from the system under it, and all of it.  Two are
// planned: desk/android (NativeActivity, Vulkan through Win32RHI, a little JNI) and desk/xcb (an X window that plays the phone: the
// desk, the touch and the programs are written and tested on Linux before a phone is needed).  Another system: another Host.
#pragma once
#include "Picture.h"
#include "Touch.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>
namespace yours::desk {
struct Key {
    unsigned vk = 0;              // Win32's VK_...; 0: only text
    unsigned scan = 0;
    bool down = true, right = false; // right: that one of the two Shift, Ctrl, Alt
    std::wstring text;            // what it types; from Android's keyboard: a whole word at once
};
struct FileWanted {               // the system's own dialog
    std::wstring title, folder, name;
    std::vector<std::wstring> endings; // L"fits", L"fit"; none: any file
    bool save = false, directory = false;
};
// ---- from the system.  All in the thread that calls Host::pump(), and only from inside it
class HostEvents {
  public:
    virtual ~HostEvents() = default;
    virtual void screen(int w, int h, Edges keepClear, double dotsPerInch) = 0; // Glass.  First of all, and after every change
    virtual void fingers(const std::vector<Finger> &, int64_t ms) = 0;
    virtual void fingersGone(int64_t ms) = 0;
    virtual void mouse(int buttonsHeld, GlassPoint, int wheelUp, int wheelSide) = 0; // a real one: DeX, Bluetooth, X
    virtual void key(const Key &) = 0;
    virtual void back() = 0;      // Android's Back: closes a menu, else the keyboard, else it is Escape
    virtual void shown(bool) = 0; // false: behind another app; nothing can be shown and Android may end the program: settings are to be kept now
    virtual void focus(bool) = 0;
    virtual void lost() = 0;      // the picture must come again whole (a new surface)
    virtual void quit() = 0;
};
class Host {
  public:
    virtual ~Host() = default;
    virtual void pump(int ms) = 0; // events; back after ms at the latest, -1: not before there is one
    virtual void wake() = 0;       // from any thread: pump() comes back
    virtual int64_t now() const = 0; // ms, never backwards: the clock of fingers()
    // false: not now (no surface, the last picture still on its way); lost() or the end of pump() says when to try again
    virtual bool show(const Picture &, const std::vector<Rect> &changed) = 0;
    virtual const char *way() const = 0; // "Vulkan", "X11 SHM": for the performance display
    virtual int refreshRate() const = 0;
    virtual void keyboard(bool up, Rect caret) = 0; // Glass
    virtual void click() = 0;
    virtual void copy(const std::wstring &) = 0;
    virtual std::wstring paste() = 0;
    virtual bool open(const std::wstring &page) = 0; // a link, a file: by the system's program for it
    enum class Answer { Chosen, Cancelled, None };   // None: the system has no such dialog, YOURS' own comes
    virtual Answer file(const FileWanted &, std::wstring &path) = 0;
    // ---- folders: the program's own, the one the user sees (Android: /storage/emulated/0/<name>, asked for when it is first needed)
    enum class Folder { Settings, Shared, Fonts, Packed }; // Packed: files that came with the program, unpacked
    virtual std::wstring folder(Folder) = 0;
};
} // namespace yours::desk
