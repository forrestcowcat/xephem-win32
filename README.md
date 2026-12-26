# XEphem 4.3.0 in C++17 — Motif on Direct3D, no X server

> It sounded ridiculous. So I implemented it. 😹

![XEphem built with MSVC, running natively on Windows: Sky View and the main window, presented through Direct3D 11](docs/windows_msvc_d3d11.png)

*XEphem, built with MSVC and running natively on Windows 10. No X server, no WSL, no Cygwin. The windows are the original Motif widgets; the pixels reach the screen through Qt's RHI on Direct3D 11.*

## What this is

[XEphem](https://github.com/XEphem/XEphem) is Elwood Downey's interactive astronomy program: about 140,000 lines of C on Motif and X11, first released in 1990.

This tree is XEphem 4.3.0 translated to **C++17**, with three goals:

1. **Same output.** The numbers, and the screens, match the original. The original C build stays the numeric baseline (`astro_regression`). Screenshots were compared pixel by pixel.
2. **Motif peeled off the logic.** This is done one window at a time, so other GUIs can plug in later. The lower layers (`libastro`, `libip`, `liblilxml`, `data/`) may not include a single GUI header, and a test enforces it.
3. **A public test program for CowKit.** CowKit's `cowkit_x11` is libX11 rewritten on top of Qt 6, with no X server anywhere. Motif 2.3.8 and Xt are built **from source, unchanged**, and linked against it.

The same CowKit layer also runs the author's Motif port of **Consed** (a DNA sequence finishing tool). So there are now two unrelated 1990s Motif programs, a sequence viewer and a planetarium, drawing through Direct3D 11 on the same self-written libX11.

**The loop is closed.** XEphem started as a Motif / X11 program. This tree made it a native Win32 program as well. That Win32 program, recompiled against CowKit's `cowkit_winapi`, now runs on Linux again. Motif goes to Windows, Win32 leaves Windows: a two-way moving company for old GUI programs.

![XEphem's native Win32 interface running on Linux: Sky View](docs/linux_yours_skyview.png)

*The native Win32 interface as an ordinary Linux program (Ubuntu 24.04 in WSLg). No Wine and no `kernel32.dll`: the Win32 functions are compiled into the program.*

## How it works

```
 XEphem (C++17)          Motif 2.3.8 + Xt + Xmu      built from source, unchanged
        │                         │
        └────────────┬────────────┘
                     │  Xlib calls
              cowkit_x11 (CowKit)                    libX11 on Qt 6; X's own rules for
                     │                               lines, arcs, fonts (bitmap BDF, as the X server)
        ┌────────────┼──────────────┐
   QRhi: Direct3D 11/12,      QPainter         Win32 + GDI (no Qt at all)
   Vulkan, OpenGL, Metal
```

On Windows, CowKit's POSIX prelude (`cowkit_posix/prelude`) is force-included into every file. It supplies what MSVC lacks (`unistd.h`, `dirent.h`, `fnmatch`, `strptime`, `pipe`, ...), so XEphem's Unix code mostly stays as it was. Networking goes through Winsock.

## CowKit and not_cowkit

Porting old programs leaves behind code that other ports can use. It is collected in two packages by the same author.

**How CowKit came about.** The author was porting Consed, a bioinformatics program for finishing DNA sequences that also uses Motif, and meant to stop once it ran on Qt 6. Then came another idea: build Motif itself with Microsoft's compiler (MSVC), with no X server at all. The pieces that were missing for that were written one after another, and they grew into CowKit. Consed has an academic license, so that work cannot be shown in public. XEphem is open source and uses Motif too, so it was chosen to show what CowKit can do.

The author also moved the Vital synthesizer to Qt 6. Vital is built on JUCE, and what JUCE has and Qt lacks was written in C++17 with Claude; that is `cowkit_juce`. After that there was no stopping. The next step was the other way round: take native Win32 programs straight to Linux, without Wine. That is `cowkit_winapi`, and it works: XEphem's native Win32 version now runs on Linux from the same source, without Qt, Wine or Motif. Android comes later.

**CowKit** (猫包, "cat bag", MIT) holds what other toolkits and systems have and yours does not. Version 0.39.03 is in this repository, in [`third_party/cowkit_0.39.03`](third_party/cowkit_0.39.03/README.md), and its own repository is [forrestcowcat/cowkit](https://github.com/forrestcowcat/cowkit).

| Part | What it can do | In XEphem |
|---|---|---|
| `cowkit_x11` | libX11 with no X server: a Motif / X11 program is recompiled and becomes an ordinary desktop program | The Motif version; the native Win32 version uses its drawing rules |
| `cowkit_motif` | Motif's drawing area, scales, scrolled windows and FIFOs, X resource files and themes, for native Win32 programs; another half is for Qt programs | The native Win32 version |
| `win32rhi` | Puts a picture on a window with Direct3D 11 / 12 / 9, OpenGL, Vulkan or OpenGL ES, without Qt | Both on Windows |
| `cowkit_posix` | The Unix headers and functions Windows lacks: files, processes, signals, threads | Both on Windows |
| `cowkit_winapi` (YOURS: Your Old USER32, Recompiled from Source) | The Win32 API as a library for Linux: a Win32 program is recompiled and becomes an ordinary Linux program. It has windows, messages, GDI, controls, menus, dialogs and resources; file dialogs and links are the system's own. Two programs run on it: XEphem and the original Nestopia 1.40. Not there yet: printing, input methods for Chinese and Japanese, Android | The native Win32 version on Linux |
| `cowkit_juce` | JUCE's widgets, layout, MIDI and audio classes for Qt 6 | No |
| `cowkit_originals` | Themes, performance display, HDR, packaging scripts, and a desktop with touch input for Qt programs on Android | No |
| `cowkit_win32` | The functions Windows XP lacks, so that newly built programs can start there | No |

**not_cowkit** (菲猫包) holds the code that cannot be MIT because it is derived from Qt or other LGPL / GPL programs. **It is not in this repository, and XEphem does not use it.** It has:
- patches for Qt 6.12 on Windows XP: a Direct3D 9 backend, and sound through waveOut;
- Qt 6.12's xcb plugin built for Windows, to show a program's windows on an X server;
- a patch for Qt 5.15.2 that makes QRhi public and adds Direct3D 9 and HDR;
- lines for the graphics card that match QPainter's to the pixel;
- parts from the Nestopia emulator (this folder is GPL).

## Status

| Platform | Build | State |
|---|---|---|
| Linux, system Motif + real X server | GCC 13 | ctest 29/29, 0 warnings in our own code; GUI test script 45 pass |
| Linux, CowKit (Qt 6, X via xcb or offscreen) | GCC 13 | ctest 43/43; main window pixel-identical to system Motif on a real X server |
| Windows 10, Motif on CowKit, QRhi Direct3D 11 | MSVC (VS 2026), Qt 6.12 | runs; ctest 33/33 |
| Windows 10, Motif on CowKit, Win32RHI Direct3D 11, no Qt | MSVC (VS 2026) | runs; ctest 53/53 |
| Windows 10, native Win32, Win32RHI Direct3D 11 | MSVC (VS 2026) | runs; ctest 19/19, 0 warnings |
| Linux, native Win32 through `cowkit_winapi`, no Qt, no Wine, no Motif | GCC 13 | runs (tried on Ubuntu 24.04 in WSLg): main window, Sky View, Moon View, menus, help, file dialog. Drawn by the CPU (GDI): Sky View drags at about 29 FPS in WSLg, with stutters. The sources of `GUI/win32` are the same as on Windows; [YOURS_ON_LINUX.md](YOURS_ON_LINUX.md) (Chinese) lists the few other files that changed |

Not working in the Motif program on Windows, because it needs FIFOs: the FIFO remote control (the native Win32 program has it, through named pipes). (DSS image download no longer forks since 16, and since 62 https on Windows goes through WinHTTP; the INDI panel no longer wraps its socket in a `FILE` since 17.) The opening splash window is also off on Windows. These get replaced as the windows are split.

Motif separation so far:
- the network layer (`netmenu`) is in `data/net.cpp`, tested without any GUI (09);
- the four planet-with-moons views (Jupiter, Saturn, Uranus, the Mars moons) are described in `data/moonview.h` as a draw list, and the GUI only plays it back with X and PostScript (14). `tests/view_shots.py` freezes the clock and checks every view and its printout against the previous release pixel by pixel and byte by byte.
- the Mars view: projection, shaded disk, surface features, grid and labels in `data/marsview.h` (15).
- DSS image download runs in-process in `data/dss.cpp` (https, zlib, FITS sizes) instead of forking an SSL child and `gunzip`; tested against a local fake DSS server (`tests/fake_dss.py`) (16).
- the INDI panel's server connection is `data/indilink.cpp` (connect, send, receive and parse the XML) instead of an `fdopen`ed socket; `tests/fake_indi.py` is a small INDI server for trying the panel (17).
- the Solar System view: projection, where each favorite is, and the drawing of the main and stereo views (ecliptic, minor planets in batches, legs, trails, names) in `data/solsysview.h`, as a draw list like the planet views (18).
- the Data Table: every cell (41 columns: coordinates, magnitudes, distances, atlas pages, rise/set, separation) is computed and formatted in `data/datatable.cpp`, which returns the text and the value the plot, search and list tools log; the window only shows it (19).
- the Plot tool's graph: reading the `.plt` file, tick marks (numbers or dates), layout, axes, labels, title and one coloured line per function in `data/plotview.cpp`, as a draw list (20).
- the main window's numbers: time stepping (fixed steps, to the next dawn, dusk, sun or moon rise and set, full and new moon), the Night box, the time, date and site fields, magnetic declination and the step size in `data/mainview.cpp`; the window keeps its widgets, prompts and the run loop (21).

The Moon, Earth, Sky View, settings, search and image tools followed (23 to 42), so all of XEphem's logic is now in `data/`. The logic layer will be frozen; only logged bug fixes will be allowed then (see [BUGFIXES.md](BUGFIXES.md)).

## Build

**Linux, system Motif**
```sh
sudo apt install build-essential cmake libmotif-dev libxmu-dev libxext-dev libxt-dev libssl-dev
cmake -S . -B build && cmake --build build -j
(cd build && ctest --output-on-failure)
./run.sh
```

**Linux, on CowKit** (Qt 6; Qt 6.6+ turns the QRhi presenter on)
```sh
sudo apt install build-essential cmake ninja-build qt6-base-dev libssl-dev
cmake -S . -B build_ck -G Ninja -DXEPHEM_COWKIT=ON
cmake --build build_ck && (cd build_ck && ctest --output-on-failure)
```

**Linux, the native Win32 interface** (`cowkit_winapi`; no Qt, no Wine, no Motif)
```sh
sudo apt install build-essential cmake pkg-config libssl-dev libxcb1-dev libfreetype-dev libfontconfig-dev zenity xdg-utils binutils-mingw-w64-x86-64
cmake -S . -B build-yours -DXEPHEM_GUI=WIN32 -DYOURS_PLATFORM=xcb -DCMAKE_BUILD_TYPE=Release
cmake --build build-yours --target xephem -j4
./build-yours/xephem
# a .tar.gz and a .deb for other computers, in dist/ (needs dpkg-dev)
bash third_party/cowkit_0.39.03/cowkit_winapi/deploy/deploy_yours.sh
```
The MinGW package is only for `windres`, which reads the `.rc` file; the program is an ordinary Linux one.

**Windows, MSVC** (x64 Native Tools Command Prompt, Qt 6 for MSVC)
```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\msvc2022_64
cmake --build build
set PATH=C:\Qt\6.12.0\msvc2022_64\bin;%PATH%
run.cmd
```
Options:
- `-DXEPHEM_DRAW=GDI` or `-DXEPHEM_DRAW=WIN32RHI` (Direct3D) needs no Qt at all; see the table below.
- https goes through Windows itself (WinHTTP); no OpenSSL needed. `-DOPENSSL_ROOT_DIR=...` (an MSVC build) uses OpenSSL instead.

`run.sh` / `run.cmd` point XEphem at this tree's data through `TELHOME` and leave your own settings alone.

**Windows, the native interface** (48 to 69, every window of the original: USER32 / GDI, views through CowKit's Win32RHI; no X, no Motif, no Qt)
```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DXEPHEM_GUI=WIN32
cmake --build build
```
`XEPHEM_GUI` picks the interface: `MOTIF` (the default), `WIN32` or `OFF`. Both interfaces share one settings file (`%USERPROFILE%\.xephem\XEphem` on Windows, `~/.xephem/XEphem` on Linux). On Linux, `-DCMAKE_TOOLCHAIN_FILE=tests/mingw64-toolchain.cmake` cross-builds the Windows one with MinGW-w64. Views are drawn (since 49) by replaying data/'s drawing lists onto an `XCanvas` (in CowKit since 50: `cowkit_motif/Xlib/XCanvas.h`): plain 32-bit memory with Xlib's drawing calls and the X server's own rasterizers from CowKit, checked pixel for pixel against Xvfb by ctest (`win32_xcanvas_vs_x`, `win32_drawlist_vs_x`). `xcanvas_selftest` needs no X and says PASS on Windows when it draws the same.

Since 50 the native main window works: the time, date, site and night boxes, the calendar, stepping, looping and Update. A ctest (`win32_mainwin_vs_motif`) clicks the same things in the real Motif program and compares every label.

**Windows, folders to give away**: with the builds in `build_win32`, `build_motif` and `build_motif_rhi` (or `-Build <folder>`), `deploy\deploy_win.cmd` makes `dist\xephem-<version>-win32-x64`, `-motif-x64` and `-motif-noqt-x64` (Motif with `XEPHEM_DRAW=WIN32RHI`) and a zip of each: the program, its data, the Visual C++ runtime, the licences and, for `-motif-x64`, Qt. No `.pdb`.

**Interface and drawing are separate choices** (since 50): `XEPHEM_GUI` picks the first, `XEPHEM_DRAW` the second.

| `XEPHEM_DRAW` | Motif interface | Win32 interface |
|---|---|---|
| `AUTO` (default) | system Motif on a real X server on Linux; CowKit with Qt otherwise | as `WIN32RHI` |
| `X11` | system Motif, real X server (Linux) | views drawn with Xlib calls (CowKit, no X server), shown by GDI |
| `QRHI` | CowKit, QRhi (Qt 6.6 or later) | views shown by QRhi (Qt 6.6 or later) |
| `QPAINTER` | CowKit, QPainter | views shown by QPainter |
| `WIN32RHI` | CowKit, Direct3D without Qt (Windows) | views shown by Direct3D, by GDI where that fails |
| `GDI` | CowKit, plain GDI without Qt (Windows) | views shown by GDI |

The Win32 interface's controls are always Windows' own; `XEPHEM_DRAW` only chooses how the views reach the screen, and all five give the same pixels. Every window of the original is there (all but AAVSO, which 4.3.0 itself has switched off): Jupiter, Saturn, Uranus and the Mars moons (52), Mars and the Moon (53), the Earth and the Solar System (54), the Sky View (56; its tool bars, right button menu, filter, horizon, eyepiece, history and binary star windows in 57), images (62), the data table, night, sun, plot and other tools (63), the data files, index, favorites and downloads (64), saving, fonts, colours, network and help (66), printing, the object list, the log and the weather map (67), annotation, the movie loop and the telescope with its INDI panel (68). The dark Glass theme (Cowcat Blue) and modern anti-aliased fonts are on by default; both can be switched off at the bottom of the Preferences menu, and the views then use the original X fonts, pixel for pixel; `tests/view_w_compare.py` compares them with screenshots of the Motif program.

## Dragging (since 59)

Hold the left button anywhere in a view: the pointer becomes a hand and the view follows it, the scales and scroll bars with it. The point of the sky or of the globe you took hold of stays under the pointer; Mars and the Moon scroll when they are larger than their window; the Solar System turns. What the left button did in the original (measuring in the Sky View, great circles on the Earth, the magnifying glass on Mars and the Moon) is now Shift and the left button. Plain clicks and the middle button are as before.

## Graphics settings (since 58)

Preferences > Graphics Settings, taken from the author's Qt port of Consed: the graphics API (used at the next start), a performance display on every view (API, HDR, frames per second, 1% low, GPU load; it hides, folds to one column, floats and docks), HDR on displays that have it switched on (Direct3D 11 / 12, or QRhi), shadows, vertical sync, and "Drawn by the GPU" with MSAA (since 60, off by default, Direct3D 11, and since 70 everything QRhi runs on: smooth lines, arcs and discs, no longer pixel for pixel the original's). They are laid over the picture on its way to the screen; the drawing itself, saved images and PostScript stay as they were. In the Win32 interface the display and the HDR switch are on by default, in the Motif interface everything is off. A build on the system's Motif with a real X server has no such menu, because there the X server shows the windows. HDR has not been tried on a real HDR display yet.

## Layout

| Folder | What | GUI allowed |
|---|---|---|
| `libastro` | astronomy | no |
| `libip`, `liblilxml` | FITS / images, XML | no |
| `data` | catalogs, object database, network, time, files; `host.h` is everything it asks of a GUI | no |
| `GUI/xephem` | the Motif program | yes |
| `GUI/win32` | the native Windows program (since 48) | yes |
| `third_party` | CowKit, libX11/Xt/Xmu sources, Motif 2.3.8 (built only for CowKit builds) | – |
| `cowkit` | the CowKit build recipe | – |

## What the translation did

- 144 `.c` files became `.cpp`. The biggest files were split by module, and each split was checked to be reversible.
- `const` correctness was fixed. Pointer↔integer casts became `intptr_t`, because 64-bit Windows has a 32-bit `long`.
- Float arguments to `sin`/`cos`/`sqrt` are forced to double precision. Left alone, C++ would quietly pick the float overloads and change the results.
- No rewrite into classes or STL containers. The structure maps one-to-one to the original, so the two can be read side by side.
- Real upstream bugs found on the way are fixed and logged in [BUGFIXES.md](BUGFIXES.md), 66 so far.

There is also one easter egg that the original doesn't have: right-click the Sun in Sky View.

Preferences > Use Cowcat Blue switches the Motif chrome to a dark blue scheme (the Glass theme of Consed's Android build) and remembers it for the next start. It is off by default, so XEphem looks as it always did.

## Credits and licenses

- **XEphem**: © 1990–2025 Elwood Charles Downey, MIT License ([LICENSE](LICENSE)). The original README is in [README.original.md](README.original.md).
- **C++17 port and CowKit**: © 2026 Forrest Cowcat, MIT License.
- **Motif 2.3.8**: LGPL 2.1 (`third_party/motif/COPYING`). **libX11 / Xt / Xmu**: X.Org licenses.
- **Fonts** in CowKit: X.Org's misc-fixed (public domain); B&H LucidaTypewriter and Adobe Helvetica / Times / Symbol bitmaps under their own notices (`third_party/cowkit_*/cowkit_x11/fonts/NOTICE.txt`).
- libjpeg, libpng and zlib keep their own licenses.

Detailed build notes, per-version changes and test records are in Chinese: [README.zh-CN.md](README.zh-CN.md), [TESTS.md](TESTS.md).
