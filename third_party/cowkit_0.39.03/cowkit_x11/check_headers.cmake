#[[
  CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
  兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
  cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
  input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
  scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
  these files take the place of the ones that do, one file each, under the same names.
  Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
  line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
  Washington (Department of Genome Sciences). With thanks to the University of Washington, and
  to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
  possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
  College, City University of New York -- a course its author then dropped.
 
  如果我是dj 你会爱我吗
  If I were a DJ, would you love me?
 
  @forrestcowcat | Spotify: ... | ASOT 1251: ...
  https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
  https://www.youtube.com/watch?v=rkD7QUqlqDw
  "To John Ioannidis, your code fire burns forever in this repository."
 
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software
  and associated documentation files, to deal in the software without restriction, subject to
  the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
]]
# check_headers.cmake -- cowkit_x11's header rule (3b-M3, requested by Forrest Cowcat), run at every
# build (CMakeLists.txt, target cowkit_x11_header_check):
#   core/, Xlib/, Xext/ (the X side) include no Qt header;
#   qt/ (the Qt side) includes no X header and none of the X side's (cowx11.h);
#   core/backend.h and include/cowkit_x11.h (shared by both) include neither.
# The two sides meet only in core/backend.h. The rule keeps X's macros (None, Bool, Status, and
# windows.h's DrawState through libX11's headers -- see README_3B_M1.txt) away from Qt's headers,
# and a future Win32 GDI backend (cowkit_x11/gdi) from needing Qt.
#   cmake -DCOWKIT_X11_DIR=<folder of cowkit_x11> -P check_headers.cmake
if(NOT COWKIT_X11_DIR)
    get_filename_component(COWKIT_X11_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
endif()
set(qt_include  "^[ \t]*#[ \t]*include[ \t]*[<\"](Q[A-Za-z]|qt[a-z_]*\\.h|private/q)")
set(x_include   "^[ \t]*#[ \t]*include[ \t]*[<\"]([^>\"]*/)?(X11/|Xm/|cowx11\\.h|Xlib|Xutil|Xatom)")
file(GLOB xside  "${COWKIT_X11_DIR}/core/*.cpp" "${COWKIT_X11_DIR}/core/*.h"
                 "${COWKIT_X11_DIR}/Xlib/*.cpp" "${COWKIT_X11_DIR}/Xlib/*.h"
                 "${COWKIT_X11_DIR}/Xext/*.cpp"
                 "${COWKIT_X11_DIR}/core/mi/*.c" "${COWKIT_X11_DIR}/core/mi/*.h")   # 0.37.15
file(GLOB qtside "${COWKIT_X11_DIR}/qt/*.cpp" "${COWKIT_X11_DIR}/qt/*.h")
# [patched] 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: win32/ (the Win32 window half) includes neither
# Qt nor X headers; core/backend_draw.h is shared like backend.h
file(GLOB w32side "${COWKIT_X11_DIR}/win32/*.cpp" "${COWKIT_X11_DIR}/win32/*.h")
# [patched] 0.37.18 (tier 3a-R1), requested by Forrest Cowcat: Win32RHI (CowKit's win32rhi/, next to cowkit_x11/) under the
# same rule: no Qt, no X
file(GLOB w32rhi "${COWKIT_X11_DIR}/../win32rhi/*.cpp" "${COWKIT_X11_DIR}/../win32rhi/*.h"
                 "${COWKIT_X11_DIR}/../win32rhi/*/*.cpp" "${COWKIT_X11_DIR}/../win32rhi/*/*.h")
# [patched] 0.37.35.01 (found while porting XEphem): win32rhi/qt/ is the optional Qt adapter (COWKIT_WIN32RHI_QT,
# 0.37.35.00) and its tests (tests/qt_*.cpp) use Qt by design; they are not built into cowkit_x11, so they are outside the Win32-side rule.
list(FILTER w32rhi EXCLUDE REGEX "/win32rhi/(qt/|tests/qt_)")
list(APPEND w32side ${w32rhi})
set(shared "${COWKIT_X11_DIR}/core/backend.h" "${COWKIT_X11_DIR}/core/backend_draw.h" "${COWKIT_X11_DIR}/include/cowkit_x11.h")
set(bad "")
# [patched] 0.37.35.08: graphics/ (the graphics options) is portable C++ (Windows' own calls in *_win32): neither Qt nor X
file(GLOB gfxside "${COWKIT_X11_DIR}/graphics/*.cpp" "${COWKIT_X11_DIR}/graphics/*.h")
list(APPEND w32side ${gfxside})
foreach(f ${xside} ${shared})
    file(STRINGS "${f}" hits REGEX "${qt_include}")
    foreach(h ${hits})
        string(APPEND bad "  ${f}: a Qt header on the X side: ${h}\n")
    endforeach()
endforeach()
foreach(f ${qtside} ${shared})
    file(STRINGS "${f}" hits REGEX "${x_include}")
    foreach(h ${hits})
        string(APPEND bad "  ${f}: an X header on the Qt side: ${h}\n")
    endforeach()
endforeach()
foreach(f ${w32side})
    file(STRINGS "${f}" hits REGEX "${qt_include}")
    foreach(h ${hits})
        string(APPEND bad "  ${f}: a Qt header on the Win32 side: ${h}\n")
    endforeach()
    file(STRINGS "${f}" hits REGEX "${x_include}")
    foreach(h ${hits})
        string(APPEND bad "  ${f}: an X header on the Win32 side: ${h}\n")
    endforeach()
endforeach()
list(LENGTH xside nx)
list(LENGTH qtside nq)
list(LENGTH w32side nw)
if(bad)
    message(FATAL_ERROR "cowkit_x11 header rule broken:\n${bad}")
endif()
message(STATUS "cowkit_x11 header rule: ok (${nx} X-side files, ${nq} Qt-side files, ${nw} Win32-side files, 3 shared headers)")
