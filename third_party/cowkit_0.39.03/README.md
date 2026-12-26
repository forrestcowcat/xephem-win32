# CowKit 0.39.03

English · [中文](README.zh-CN.md)

![CowKit](docs/logo/svg/cowkit_logo.svg)

CowKit (猫包, "cat bag") collects **the things other GUI toolkits and systems have and yours does not**, written in C++17 under the MIT licence. Its full name is the Cowcat SDK, by Forrest Cowcat.

All of it comes from porting real programs. When a JUCE, Motif or Win32 program was moved to Qt 6, Windows, Linux or Android and something was missing, it was written and put here. Programs that have used it: Vital (JUCE to Qt 6), Consed (Motif to Qt, Win32 and Android), Nestopia (Win32 to Qt 6, and the original to Linux) and XEphem (Motif to native Win32, and that to Linux). Names follow the original toolkit, so ported code keeps most of its call sites.

## Which layer do I want?

| What you want to do | Look at |
|---|---|
| Move a JUCE program to Qt 6 | [cowkit_juce](#cowkit_juce) |
| Compile a Motif / X11 program for Windows as it is, with no X server | [cowkit_x11](#cowkit_x11) and [cowkit_posix](#cowkit_posix) |
| Rewrite a Motif program with a native Win32 or Qt interface | [cowkit_motif](#cowkit_motif) |
| Move a Win32 program to Linux without Wine, by recompiling it | [cowkit_winapi (YOURS)](#cowkit_winapi-yours) |
| Move a Qt Widgets program to Android | [cowkit_originals/android](#android) |
| Show a picture from memory in a window with the graphics card, without Qt | [win32rhi](#win32rhi) |
| Give a Qt program themes, a performance display, HDR, packaging scripts | [cowkit_originals](#cowkit_originals) |
| Start a program built with a new compiler and a new Qt on Windows XP | [cowkit_win32](#cowkit_win32) |

Each layer has its own CMake switch. Files with `_qt` in their name need Qt; the others do not.

## What is inside, and what it can do

### cowkit_juce
What JUCE has and Qt does not, in the namespace `cowkit::juce`. It follows JUCE 6.0.5 and has been tested against it.

**With the C++ standard library only** (library `cowkit_juce`, also usable on an audio thread):
- MIDI: `MidiMessage`, `MidiBuffer`, `MidiKeyboardState`, RPN / NRPN detection, MPE zones.
- Audio: `AudioBuffer`, multichannel samples in its own memory or in a host's channels.
- Others: `ListenerList`, natural sorting with `compareNatural` ("track 2" before "track 10"), VST3 state and parameter ids.

**With Qt 6** (library `cowkit_juce_qt`):
- Widgets: `Slider` (knobs, faders, velocity mode), `Button`, `ToggleButton`, `TextButton`, `ShapeButton`, `HyperlinkButton`, `ComboBox`, `Label`, `ScrollBar`, `Viewport`, `CallOutBox`, the resizable corner and window size limits.
- Look: `LookAndFeel`, `LookAndFeel_V4`, colour ids and colour arithmetic.
- Drawing: path functions, strokes with arrowheads, text layout with `GlyphArrangement`, `DropShadow`, outlines from SVG.
- Input: modifier keys, key state, the wheel, unbounded dragging, dropped files.
- Tools: reading and writing zip files, file functions, downloads, numbers to and from text.

**Sound cards and MIDI devices** (library `cowkit_juce_audio_devices`): `AudioDeviceManager`, `MidiInput` and the sound card settings panel, on the bundled RtAudio 6.0.1 and RtMidi 6.0.0.

This is not all of JUCE, only the classes and functions the ports used.

### cowkit_originals
Forrest Cowcat's own parts, in the namespace `cowkit::originals`. Most need Qt.

| Folder | What it can do |
|---|---|
| `theme/` | The Classic and Glass themes, switched at run time; the Cowcat Blue colours; a choice of interface font |
| `window/` | Windows 11's round corners, Mica and dark title bar; Windows 7's glass, taskbar progress and jump lists (needs Qt 5); whether a window can really be seen; dropping files anywhere on a window |
| `rhi/` | A performance display (graphics API, FPS, 1% low, GPU load); an HDR window and its switch; a shader cache; pictures laid over the frame; Qt's QRhi for a program that is not a Qt program (`QrhiPresenter_qt`) |
| `rhi_qt5/` | A `QRhiWidget` for Qt 5.15; needs not_cowkit's Qt 5.15.2 patch |
| `input/` | Mouse and keyboard for widgets that are never shown because the program draws the interface on the graphics card; keys read from Windows' key messages and raw input |
| `settings/` | Where a program keeps its settings; portable mode |
| `app/` | A log file, crash reports (Windows), program data in the user's folder |
| `dialog/` | Windows' own colour dialog; layout in dialog units (DLU) |
| `win32res/` | Reads resource-only Windows DLLs (dialogs, menus, strings) on any system, without running their code |
| `process/` | Running WSL commands from a Windows program; preferring a CPU's fast cores |
| `audio/`, `midi/`, `dj/` | Beat detection, WASAPI output, a DJ controller's MIDI, a tempo panel like a CDJ's |
| `slots/` | Widgets for an advertisement and for music (needs Qt Multimedia) |
| `deploy/` | Packaging scripts. Linux: a folder, `.tar.gz`, `.deb`. Windows: a folder, a zip, an installer. All settings are in one `deploy.conf` |

#### Android
`cowkit_originals/android/` adds what a Qt Widgets program lacks on Android:
- A desktop that gives every window a title bar and a frame, so windows can be moved, stacked and switched.
- Touch as a mouse, directly or as a touchpad: a long press is the right button, two fingers are the wheel, and there is a middle button.
- Zoom and interface size, a console on the screen, a wallpaper.
- Running command line programs from the APK, asking for storage permission, and turning a file picker's address into a real path.

How to use it, with an example: [cowkit_originals/android/README.md](cowkit_originals/android/README.md).

### cowkit_motif
What Motif, Xt and Xlib have, in the namespace `cowkit::motif`. It has two halves.

- **For Qt programs** (library `cowkit_motif`): `XmDrawingArea`, `XmForm`, `XmScrollBar`, `XmScrolledWindow`, X's colour names, `GXxor` drawing, the 9x15 and 7x13B bitmap fonts, and the type names that let Motif function signatures compile as they are.
- **For native Win32 programs** (no Qt, switch `COWKIT_MOTIF_CORE`):
  - `cowkit_motif_core` reads X resource files and looks values up by Xrm's precedence rules.
  - `cowkit_motif_xcanvas` draws in memory by the X server's pixel rules.
  - `cowkit_motif_xm` has a drawing area, scales, scrolled windows, pane sashes, picture buttons, FIFOs on named pipes, PostScript pages, and light, dark and Glass themes for a whole Win32 program.

XEphem's Win32 version uses the second half.

### cowkit_x11
**libX11 with no X server.** Recompile a Motif / Xt / Xlib program without changing its source, link it with this, and it is an ordinary desktop program. Windows, drawing, input and the clipboard go to the system it runs on, and drawing follows the X server's pixel rules.

- Two window backends: `QT` (Qt 6) and `WIN32` (Windows only, can do entirely without Qt).
- To the screen: the QT backend uses QRhi or QPainter, the WIN32 backend Win32RHI or GDI. When the graphics card cannot be used, the second of each pair takes over.
- `graphics/` serves Motif and Win32 programs alike: a performance display, HDR, anti-aliasing, and lines and shapes drawn by the graphics card itself (MSAA).
- Top-level windows can be `QWidget`s (`COWKIT_X11_QT_WINDOWS=WIDGET`), so that they fit into the Android desktop.

You supply a libX11 source tree and name it with `COWKIT_X11_LIBX11_DIR`. Motif and Xt also come with your program. X extensions the ports did not need are missing, and SHAPE is only a stub.

### cowkit_posix
The POSIX a Unix program misses on Windows.
- `prelude/` gives MSVC and MinGW-w64 `unistd.h`, `dirent.h`, `pthread.h`, `regex.h`, `pwd.h` and others, with implementations for files, processes, signals, file locks and threads.
- `msvc/` is a smaller set of a few headers and macros.
- `stdio/` and `process/` make line ends the same everywhere, and end a process with all its children.
- `bionic/` has the `<sys/timeb.h>` that Android's C library lacks.

### cowkit_win32
- `xpthunk/`: the Win32 functions Windows XP does not have, 161 of them with MSVC. With it linked in, a program with Qt 5.15 or 6.12 no longer fails to start on XP for want of a function. Newer systems still use their own functions.
- `versionhelpers_sp` checks for the lowest service pack at start, and ends the program with a message when it is not there.
- `shlobj_qt` is the classic folder chooser.

### cowkit_winapi (YOURS)
**YOURS = Your Old USER32, Recompiled from Source.** A program written with the Win32 API is recompiled and becomes an ordinary Linux program. It works at source level: it has its own `windows.h` and its own functions. It does not run .exe files, is not an emulator, and contains nothing of Wine.

Two programs run on Linux with it, without Qt: **the original Nestopia 1.40** (2008, GPL) and **XEphem's native Win32 version**. They keep their windows, menus and dialogs. What had to change in their sources is small and listed with each: mostly places that took `long` for 32 bits.

| Part | State |
|---|---|
| Windows, the message loop, timers, focus, mouse, keyboard, gamepads (DirectInput 8), hooks, subclassing | There, for one interface thread; other threads may post messages |
| GDI: lines, shapes, pens and brushes, paths, clipping regions, bitmaps, DIBs, `BitBlt`, text | There, drawn in 32-bit memory |
| Buttons, edit fields, lists, combo boxes, scroll bars | There |
| Common controls: list view, tree view, status bar, tool tips, progress bar, track bar | There |
| Menus, dialogs from resources, accelerators, message boxes | There |
| Resources: `.rc` files through `windres` (dialogs, menus, strings, icons, cursors, data) | There |
| File and folder choosers, links | There: the system's own dialog (zenity), or one of ours where there is none; the system's browser, in WSL the Windows one |
| Clipboard | Text |
| Files, threads, events, processes, registry (a file), sockets | There, as far as the two programs need them |
| Sound | CowKit's `SoundSink` (ALSA, PulseAudio) in place of DirectSound / WASAPI |
| Printing, drag and drop, named pipes, named events, AVI files | **Not yet** |
| Input methods, fonts to fall back on (Chinese, Japanese) | **Not yet** on xcb |
| Android | The Qt layer builds; the desktop without Qt is only an interface so far (`desk/`) |

There are about 450 Win32 functions. One that is not done says `NOT PORTED YET: name` in the terminal instead of failing silently.

Two platform layers: `xcb` (Linux, no Qt: windows through xcb, text through FreeType, to the screen through Vulkan, OpenGL or shared memory) and `qt` (Qt 6).

In your program's CMake:
```cmake
set(YOURS_PLATFORM xcb CACHE STRING "")
include(third_party/cowkit_0.39.03/cowkit_winapi/cowkit_winapi.cmake)
target_link_libraries(app PRIVATE CowKit::WinApiMain CowKit::WinApi)
cowkit_winapi_rc(app app.rc)
```
To try it on Ubuntu:
```sh
sudo apt install build-essential cmake libxcb1-dev libfreetype-dev libfontconfig-dev
cmake -S cowkit_winapi -B build_yours -DYOURS_PLATFORM=xcb
cmake --build build_yours -j4
./build_yours/hellowin
```
`cowkit_winapi/deploy/deploy_yours.sh` packs a finished program into a folder, a `.tar.gz` and a `.deb`. Details, in Chinese: [cowkit_winapi/README.md](cowkit_winapi/README.md).

### win32rhi
A graphics layer that puts a 32-bit picture from memory on a window, **with no Qt and no X**. You include one header, `win32rhi.h`.

| System | Graphics APIs |
|---|---|
| Windows | Direct3D 11, 12 and 9, OpenGL 4.6 to 2.1, Vulkan, OpenGL ES 3.x |
| Linux | Vulkan, OpenGL (X windows) |
| macOS | Metal (experimental) |

- Only the changed part of the picture is uploaded. When the graphics card cannot be used it says why, and the program falls back to GDI itself.
- Vertical sync can be on or off.
- HDR comes in two kinds: `setHdr()` for Direct3D 11 and 12, and `Look` for Direct3D 11. `Look` also has FXAA.
- With Direct3D 11 you can hand it triangles, which the graphics card draws with MSAA.
- `win32rhi/qt/` is an optional adapter for Qt 5 and Qt 6 programs.

It can be used alone: `add_subdirectory(cowkit_0.39.03/win32rhi)`, then link `CowKit::Win32RHI`.

## Using it

Put the whole folder in your project and switch on the layers you want in CMake (3.21 or later):
```cmake
set(COWKIT_QT ON CACHE BOOL "" FORCE)          # for cowkit_juce_qt
set(COWKIT_ORIGINALS ON CACHE BOOL "" FORCE)   # for cowkit_originals
add_subdirectory(third_party/cowkit_0.39.03)
target_link_libraries(my_audio PRIVATE cowkit_juce)
target_link_libraries(my_gui   PRIVATE cowkit_juce_qt cowkit_originals)
```
```cpp
#include <cowkit_juce/juce_core/text/NaturalStringCompare.h>
#include <cowkit_juce/juce_gui_basics/widgets/Slider_qt.h>

cowkit::juce::compareNatural( U"track 2", U"track 10" );   // less than 0
```

The usual switches. In a subdirectory all but `COWKIT_JUCE` are off by default:

| Switch | Library | Needs |
|---|---|---|
| `COWKIT_JUCE` | `cowkit_juce` | The standard library only |
| `COWKIT_QT` | `cowkit_juce_qt` | Qt 6 |
| `COWKIT_JUCE_AUDIO_DEVICES` | `cowkit_juce_audio_devices` | The one above; on Linux also ALSA's development package |
| `COWKIT_ORIGINALS` | `cowkit_originals` | Qt 6; part of it works with Qt 5 |
| `COWKIT_MOTIF` | `cowkit_motif` | Qt 6 or Qt 5 |
| `COWKIT_MOTIF_CORE` | `cowkit_motif_core`, `_xcanvas`, `_xm` | No Qt; the last two need `COWKIT_X11_LIBX11_DIR` |
| `COWKIT_POSIX`, `COWKIT_POSIX_PRELUDE` | `cowkit_posix`, `cowkit_posix_prelude` | No Qt; the prelude is for Windows only |
| `COWKIT_WIN32` | `cowkit_win32_qt` | Windows and Qt |
| `COWKIT_WIN32_XPTHUNK` | `cowkit_win32_xpthunk` | MinGW-w64 or MSVC, no Qt |
| `COWKIT_X11` | `cowkit_x11` | `COWKIT_X11_LIBX11_DIR`; the QT backend needs Qt 6 |
| `COWKIT_WINAPI` | `cowkit_winapi` | For systems other than Windows; Qt 6, or xcb |

Which Qt: on Windows it has been used with Qt 6.12. With Qt 6.8, `WidgetTreeInput_qt.cpp` in `cowkit_originals` does not compile, nor do two of `cowkit_juce`'s test files. The other libraries are not affected.

Every switch, every class and every difference from the original toolkits is in [docs/DETAILS.md](docs/DETAILS.md) (mostly Chinese).

## How far it is tested

- **Real Windows**: built with MSVC and Qt 6.12 and run as part of XEphem (libX11, the Win32 themes, Direct3D 11 output); the JUCE layer and the originals were tested with Vital.
- **Linux**: the default layers build with Qt 6.8 (with the places just named adapted) with 0 warnings, and their tests pass; TESTS.md lists the exceptions. All tests of both YOURS platform layers pass (22 on xcb, 24 on Qt), and Nestopia 1.40 and XEphem have been used under WSL on Windows 10.
- **Not tested**: YOURS on a Linux desktop that is not WSL (sound in particular: WSL's own hardly plays it), YOURS on a real phone, YOURS compared item by item with real Windows, xpthunk on a real XP machine (only checked against XP SP3's export list, where nothing is missing), a real HDR display, Metal on a real Mac.

What each version was and was not tested for is in [TESTS.md](TESTS.md). Changes: [CHANGES.md](CHANGES.md).

## Licence

MIT, see [LICENSE](LICENSE). Three things in it have their own terms: X.Org's table of colour names; the glyphs of X's misc-fixed fonts (public domain); and, in `cowkit_x11/fonts`, B&H's LucidaTypewriter and Adobe's Helvetica, Times and Symbol bitmap fonts, see the NOTICE.txt there. `cowkit_x11/core/mi` comes from the X.Org server, see its NOTICE.txt. RtAudio and RtMidi in `third_party/` keep their own licences.

Code derived from Qt's source can only be LGPL / GPL. It is not here but in a separate package, **not_cowkit**.

CowKit is not affiliated with the makers of JUCE, Qt, Motif, X.Org or Windows, nor with the original authors of the programs named above.
