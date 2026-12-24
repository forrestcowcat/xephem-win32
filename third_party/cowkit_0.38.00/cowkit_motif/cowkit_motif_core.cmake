# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# cowkit_motif_core (0.37.35.03, requested by Forrest Cowcat): cowkit_motif's half without Qt -- what
# Motif, Xt and Xlib give a program and Win32 does not.  First used by XEphem's native Windows
# interface.  A program can include() this file without the rest of CowKit; with add_subdirectory use
# -DCOWKIT_MOTIF_CORE=ON.  Built on every platform, so Linux can check it against a real X server.
#   Xlib/Xrm      the X resource database (Xrm's matching rules)
#   Xlib/XCanvas  X's drawing on plain 32-bit memory: cowkit_x11/core's rasterizers (xraster, the X
#                 server's mi code, text, the X bitmap fonts) compiled as they are, drawing through
#                 XCanvas_paint.cpp instead of Qt or GDI.  No X server, no libX11, no Qt linked: only
#                 X's headers are read, from COWKIT_X11_LIBX11_DIR (as cowkit_x11); without it
#                 XCanvas is left out.  COWKIT_MOTIF_XCANVAS=XLIB (0.37.35.04): the same class drawn by
#                 Xlib calls on a pixmap instead (Xlib/XCanvas_xlib.cpp), with the program's libX11: the
#                 system's, or cowkit_x11.
#   Xlib/XPresenter  (0.37.35.04) an XCanvas on a window; COWKIT_MOTIF_PRESENT = GDI, WIN32RHI,
#                 QPAINTER or QRHI, one file each (cowkit_motif_xm, Windows; the Qt ones anywhere)
#   Xm/*_win32    (0.37.35.04) cowkit_motif_xm: XmDrawingArea, XmScale for Win32 windows, their palette
#                 (0.37.35.05) XmScrolledWindow
#   Xlib/XCanvas_text, XText_win32  (0.37.35.06) an XCanvas's text in Windows' own font instead of X's
#   Xm/Theme_win32  (0.37.35.06) a program's windows, menus and controls in a colour theme
#   Xm/GraphicsMenu_win32  (0.37.35.08) Consed's graphics options for these windows (cowkit_x11/graphics)
#   Xm/PushB_win32  (0.37.35.07) push and toggle buttons with an X bitmap: a tool bar's
include_guard(GLOBAL)
set(_ckm ${CMAKE_CURRENT_LIST_DIR})
get_filename_component(_ckm_root ${_ckm}/.. ABSOLUTE)
set(_ckm_x ${_ckm_root}/cowkit_x11)
if(MSVC)
  set(_ckm_w /W3 /utf-8 /D_CRT_SECURE_NO_WARNINGS)   # 0.37.35.18: C4996 on fopen, getenv, strcpy, sscanf
else()
  set(_ckm_w -Wall -Wextra)
endif()

add_library(cowkit_motif_core STATIC ${_ckm}/Xlib/Xrm.cpp)
target_include_directories(cowkit_motif_core PUBLIC ${_ckm_root})
set_source_files_properties(${_ckm}/Xlib/Xrm.cpp PROPERTIES COMPILE_OPTIONS "${_ckm_w}")
set_target_properties(cowkit_motif_core PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

set(COWKIT_MOTIF_XCANVAS "CORE" CACHE STRING "cowkit_motif's XCanvas is drawn by: CORE (cowkit_x11/core in memory) or XLIB (X calls)")
set_property(CACHE COWKIT_MOTIF_XCANVAS PROPERTY STRINGS CORE XLIB)
set(COWKIT_MOTIF_PRESENT "GDI" CACHE STRING "cowkit_motif shows an XCanvas by: GDI, WIN32RHI, QPAINTER or QRHI (Qt 6.6)")
set_property(CACHE COWKIT_MOTIF_PRESENT PROPERTY STRINGS GDI WIN32RHI QPAINTER QRHI)

if(COWKIT_MOTIF_XCANVAS STREQUAL "XLIB")
  # COWKIT_MOTIF_X11_TARGET: what to link for libX11 (cowkit_x11, or the system's)
  if(NOT COWKIT_MOTIF_X11_TARGET)
    message(FATAL_ERROR "COWKIT_MOTIF_XCANVAS=XLIB: set COWKIT_MOTIF_X11_TARGET (cowkit_x11 or the system's X11)")
  endif()
  add_library(cowkit_motif_xcanvas STATIC ${_ckm}/Xlib/XCanvas_xlib.cpp ${_ckm}/Xlib/XCanvas_text.cpp)
  target_include_directories(cowkit_motif_xcanvas PUBLIC ${_ckm_root})
  if(COWKIT_X11_LIBX11_DIR)
    target_include_directories(cowkit_motif_xcanvas SYSTEM PRIVATE ${COWKIT_X11_LIBX11_DIR}/include)
  endif()
  target_link_libraries(cowkit_motif_xcanvas PRIVATE ${COWKIT_MOTIF_X11_TARGET})
  set_source_files_properties(${_ckm}/Xlib/XCanvas_xlib.cpp ${_ckm}/Xlib/XCanvas_text.cpp PROPERTIES COMPILE_OPTIONS "${_ckm_w}")
  set_target_properties(cowkit_motif_xcanvas PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  if(TARGET cowkit_posix_prelude_forced)
    target_link_libraries(cowkit_motif_xcanvas PRIVATE cowkit_posix_prelude_forced)
  endif()
elseif(COWKIT_X11_LIBX11_DIR)
  set(_ckm_mi miarc mibridge midash mifillarc mipolyrect miwideline mizerarc)
  list(TRANSFORM _ckm_mi PREPEND ${_ckm_x}/core/mi/)
  list(TRANSFORM _ckm_mi APPEND .c)
  add_library(cowkit_motif_xcanvas STATIC
    ${_ckm_x}/core/xraster.cpp ${_ckm_x}/core/midraw.cpp ${_ckm_x}/core/text.cpp ${_ckm_x}/core/fonts.cpp ${_ckm_x}/core/colors.cpp ${_ckm_mi}
    ${_ckm_x}/core/scenetap.cpp ${_ckm_x}/graphics/gfxscene.cpp   # 0.37.35.10
    ${_ckm}/Xlib/XCanvas.cpp ${_ckm}/Xlib/XCanvas_paint.cpp ${_ckm}/Xlib/XCanvas_text.cpp)
  set(_ckm_inc ${COWKIT_X11_LIBX11_DIR}/include ${COWKIT_X11_LIBX11_DIR}/libX11/src ${COWKIT_X11_LIBX11_DIR}/libX11/src/xkb)
  if(WIN32)
    list(APPEND _ckm_inc ${_ckm_root}/cowkit_posix/prelude/include)
    # [patched] CowKit 0.37.39.00: mode_t=int for MSVC only (MinGW-w64 has a mode_t; see cowkit_x11.cmake)
    if(MINGW)
      target_compile_definitions(cowkit_motif_xcanvas PRIVATE WIN32 XKB X11_STATIC_LIB)
    else()
      target_compile_definitions(cowkit_motif_xcanvas PRIVATE WIN32 XKB mode_t=int X11_STATIC_LIB)
    endif()
  else()
    target_compile_definitions(cowkit_motif_xcanvas PRIVATE XKB X11_STATIC_LIB _DEFAULT_SOURCE _GNU_SOURCE)
  endif()
  target_include_directories(cowkit_motif_xcanvas PUBLIC ${_ckm_root} PRIVATE ${_ckm_x}/core)
  # X's own headers as system headers: their warnings (Xlib.h's _Xdebug_p, Xwindows.h's NOMINMAX
  # under MinGW) are not ours
  target_include_directories(cowkit_motif_xcanvas SYSTEM PRIVATE ${_ckm_inc})
  set_source_files_properties(${_ckm_mi} PROPERTIES INCLUDE_DIRECTORIES "${_ckm_x}/core/mi/shim;${_ckm_x}/core/mi")
  set_source_files_properties(${_ckm}/Xlib/XCanvas.cpp ${_ckm}/Xlib/XCanvas_paint.cpp ${_ckm}/Xlib/XCanvas_text.cpp PROPERTIES COMPILE_OPTIONS "${_ckm_w}")
  if(MSVC)
    # 0.37.35.18: every file of it, cowkit_x11's too: they are UTF-8 (C4819 where the code page is 936)
    target_compile_options(cowkit_motif_xcanvas PRIVATE /utf-8 /D_CRT_SECURE_NO_WARNINGS)
  endif()
  set_target_properties(cowkit_motif_xcanvas PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  if(TARGET cowkit_posix_prelude_forced)
    target_link_libraries(cowkit_motif_xcanvas PRIVATE cowkit_posix_prelude_forced)
  endif()
endif()

# 0.37.35.04: showing an XCanvas, and Motif's widgets for Win32 windows
if(TARGET cowkit_motif_xcanvas)
  if(NOT COWKIT_MOTIF_PRESENT MATCHES "^(GDI|WIN32RHI|QPAINTER|QRHI)$")
    message(FATAL_ERROR "COWKIT_MOTIF_PRESENT is GDI, WIN32RHI, QPAINTER or QRHI (not ${COWKIT_MOTIF_PRESENT})")
  endif()
  set(_ckm_src ${_ckm}/Xlib/XPresenter.cpp)
  if(WIN32)
    list(APPEND _ckm_src ${_ckm}/Xlib/XPresenter_win32.cpp ${_ckm}/Xm/Palette_win32.cpp
      ${_ckm}/Xlib/XText_win32.cpp ${_ckm}/Xm/Theme_win32.cpp ${_ckm}/Xm/ThemeBars_win32.cpp ${_ckm}/Xm/PSPage_win32.cpp ${_ckm}/Xm/DrawingA_win32.cpp ${_ckm}/Xm/Scale_win32.cpp
      ${_ckm}/Xm/PushB_win32.cpp ${_ckm}/Xm/ScrolledW_win32.cpp ${_ckm}/Xm/PanedW_win32.cpp ${_ckm}/Xm/Fifo_win32.cpp ${_ckm}/Xm/GraphicsMenu_win32.cpp)
    if(COWKIT_MOTIF_PRESENT STREQUAL "WIN32RHI")
      list(APPEND _ckm_src ${_ckm}/Xlib/XPresenter_win32rhi.cpp)
    endif()
  endif()
  set(_ckm_present ${COWKIT_MOTIF_PRESENT})
  if(_ckm_present MATCHES "^Q")
    find_package(Qt6 REQUIRED COMPONENTS Gui)
    list(APPEND _ckm_src ${_ckm}/Xlib/XPresenter_qt.cpp)
    if(_ckm_present STREQUAL "QRHI")
      find_package(Qt6 QUIET COMPONENTS GuiPrivate)
      if(Qt6Gui_VERSION VERSION_LESS 6.6 OR NOT TARGET Qt6::GuiPrivate)
        message(WARNING "COWKIT_MOTIF_PRESENT=QRHI needs Qt 6.6 or later with Qt6::GuiPrivate; this Qt (${Qt6Gui_VERSION}) gives QPAINTER")
        set(_ckm_present QPAINTER)
      else()
        qt_add_resources(_ckm_qrc ${_ckm_x}/cowkit_x11_rhi.qrc)
        list(APPEND _ckm_src ${_ckm_x}/qt/rhipresent_qt.cpp ${_ckm_x}/qt/rhidraw_qt.cpp ${_ckm_qrc})
      endif()
    endif()
  endif()
  if(WIN32 OR _ckm_present MATCHES "^Q")
    # 0.37.35.08: with cowkit_x11 in the same program (XCANVAS=XLIB) its copy is used
    if(NOT COWKIT_MOTIF_X11_TARGET STREQUAL "cowkit_x11")
      list(APPEND _ckm_src ${_ckm_x}/graphics/gfxhud.cpp ${_ckm_x}/graphics/gfxload.cpp)
      if(WIN32)
        list(APPEND _ckm_src ${_ckm_x}/graphics/gfxwin_win32.cpp)
      endif()
    endif()
    add_library(cowkit_motif_xm STATIC ${_ckm_src})
    target_include_directories(cowkit_motif_xm PUBLIC ${_ckm_root})
    target_link_libraries(cowkit_motif_xm PUBLIC cowkit_motif_xcanvas)
    target_compile_definitions(cowkit_motif_xm PRIVATE COWKIT_MOTIF_PRESENT_${_ckm_present})
    if(WIN32)
      target_compile_definitions(cowkit_motif_xm PRIVATE UNICODE _UNICODE NOMINMAX)
      target_link_libraries(cowkit_motif_xm PUBLIC user32 gdi32 comctl32 comdlg32)
    endif()
    if(_ckm_present STREQUAL "WIN32RHI")
      target_link_libraries(cowkit_motif_xm PRIVATE cowkit_win32rhi)
    elseif(_ckm_present MATCHES "^Q")
      target_link_libraries(cowkit_motif_xm PRIVATE Qt6::Gui)
      get_target_property(_ckm_qt Qt6::Gui TYPE)
      if(WIN32 AND _ckm_qt STREQUAL "STATIC_LIBRARY")   # a static Qt has its platform plugin linked in
        target_compile_definitions(cowkit_motif_xm PRIVATE COWKIT_MOTIF_QT_STATIC)
        target_link_libraries(cowkit_motif_xm PRIVATE Qt6::QWindowsIntegrationPlugin)
      endif()
      if(_ckm_present STREQUAL "QRHI")
        target_compile_definitions(cowkit_motif_xm PRIVATE COWKIT_X11_RHI)
        target_link_libraries(cowkit_motif_xm PRIVATE Qt6::GuiPrivate)
      endif()
    endif()
    target_compile_options(cowkit_motif_xm PRIVATE ${_ckm_w})
    set_target_properties(cowkit_motif_xm PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
  endif()
endif()
option(COWKIT_MOTIF_CORE_TESTS "cowkit_motif_core: xpresenter_qt_test (COWKIT_MOTIF_PRESENT = QPAINTER or QRHI, not on Windows)" OFF)
if(COWKIT_MOTIF_CORE_TESTS AND TARGET cowkit_motif_xm AND NOT WIN32)
  find_package(X11 REQUIRED)
  add_executable(xpresenter_qt_test ${_ckm}/tests/xpresenter_qt_test.cpp ${_ckm}/tests/xpresenter_qt_pump.cpp)
  target_link_libraries(xpresenter_qt_test PRIVATE cowkit_motif_xm Qt6::Gui ${X11_X11_LIB})
  set_target_properties(xpresenter_qt_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
endif()
