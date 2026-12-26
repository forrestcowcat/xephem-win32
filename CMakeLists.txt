# XEphem in C++17, still on Motif. Build recipe requested by Forrest Cowcat.
cmake_minimum_required(VERSION 3.16)
project(XEphemCpp17 VERSION 4.3.0.3 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

add_library(xe_warnings INTERFACE)
if(MSVC)
  target_compile_options(xe_warnings INTERFACE /W3 /utf-8 /bigobj)   # 10: as the Consed Motif line (no /permissive-)
else()
  target_compile_options(xe_warnings INTERFACE -Wall -Wwrite-strings)
endif()

# [patched] 48, requested by Forrest Cowcat: which user interface to build on data/.  MOTIF = the
# original Motif program (system X11 / Motif, or CowKit's with XEPHEM_COWKIT); WIN32 = the native
# Windows one in GUI/win32 (USER32 / GDI + CowKit's Win32RHI, no X, no Motif, no Qt); OFF = only the
# libraries and their tests.  Later QT6.  The old ON / OFF still work (ON = MOTIF).
set(XEPHEM_GUI "MOTIF" CACHE STRING "user interface: MOTIF, WIN32 or OFF")
set_property(CACHE XEPHEM_GUI PROPERTY STRINGS MOTIF WIN32 OFF)
string(TOUPPER "${XEPHEM_GUI}" XEPHEM_GUI)
if(XEPHEM_GUI MATCHES "^(ON|TRUE|YES|1)$")
  set(XEPHEM_GUI MOTIF)
elseif(XEPHEM_GUI MATCHES "^(OFF|FALSE|NO|0|)$")
  set(XEPHEM_GUI OFF)
elseif(NOT XEPHEM_GUI MATCHES "^(MOTIF|WIN32)$")
  message(FATAL_ERROR "XEPHEM_GUI is MOTIF, WIN32 or OFF (not ${XEPHEM_GUI})")
endif()
# [patched] YOURS, requested by Forrest Cowcat: the Win32 interface on Linux (later Android), its USER32 and GDI32 from
# CowKit's cowkit_winapi.  YOURS_PLATFORM: qt or xcb
if(XEPHEM_GUI STREQUAL "WIN32" AND NOT WIN32)
  set(XEPHEM_YOURS ON)
endif()
option(XEPHEM_COWKIT "Motif on CowKit's cowkit_x11 (Qt 6, no X server) instead of the system's X11 / Motif" OFF)
# [patched] 50, requested by Forrest Cowcat: what the picture reaches the screen through, chosen
# apart from the interface.  AUTO = as before (Linux: system X11 or XEPHEM_COWKIT; Windows: Motif as
# XEPHEM_COWKIT_BACKEND says, the Win32 interface WIN32RHI).  QRHI and WIN32RHI fall back to QPAINTER
# and GDI at run time when no GPU way works.
set(XEPHEM_DRAW "AUTO" CACHE STRING "drawing: AUTO, X11, QRHI, QPAINTER, WIN32RHI or GDI")
set_property(CACHE XEPHEM_DRAW PROPERTY STRINGS AUTO X11 QRHI QPAINTER WIN32RHI GDI)
string(TOUPPER "${XEPHEM_DRAW}" XEPHEM_DRAW)
if(NOT XEPHEM_DRAW MATCHES "^(AUTO|X11|QRHI|QPAINTER|WIN32RHI|GDI)$")
  message(FATAL_ERROR "XEPHEM_DRAW is AUTO, X11, QRHI, QPAINTER, WIN32RHI or GDI (not ${XEPHEM_DRAW})")
elseif(XEPHEM_DRAW STREQUAL "WIN32RHI" AND NOT WIN32)
  message(FATAL_ERROR "XEPHEM_DRAW=${XEPHEM_DRAW} is Windows only")
elseif(XEPHEM_GUI STREQUAL "MOTIF" AND XEPHEM_DRAW STREQUAL "X11")
  if(WIN32)
    message(FATAL_ERROR "XEPHEM_GUI=MOTIF with XEPHEM_DRAW=X11 is the system's X11 / Motif: not on Windows")
  endif()
  set(XEPHEM_COWKIT OFF CACHE BOOL "" FORCE)
elseif(XEPHEM_GUI STREQUAL "MOTIF" AND NOT XEPHEM_DRAW STREQUAL "AUTO")
  set(XEPHEM_COWKIT ON CACHE BOOL "" FORCE)
endif()
# 52: files open in binary mode as on Linux: MSVC's binmode.obj, for MinGW one of our own.  In text mode
# ftell counts wrong in the moons' ephemeris files and the moons land in the wrong place.
if(MINGW)
  add_library(xe_binmode OBJECT cowkit/mingw_binmode.c)
  set(XEPHEM_BINMODE xe_binmode)
endif()   # MSVC: binmode.obj, a link option of each program
# 52: the Win32 interface's views are drawn on CowKit's XCanvas -- by X's rules in memory, or (X11) by
# Xlib calls through cowkit_x11 -- and shown by the way chosen here (cowkit_motif/Xlib/XPresenter.h)
if(XEPHEM_GUI STREQUAL "WIN32")
  set(COWKIT_MOTIF_XCANVAS CORE CACHE STRING "" FORCE)
  if(XEPHEM_DRAW STREQUAL "AUTO")
    set(COWKIT_MOTIF_PRESENT WIN32RHI CACHE STRING "" FORCE)
    if(XEPHEM_YOURS)
      set(COWKIT_MOTIF_PRESENT GDI CACHE STRING "" FORCE)
    endif()
  elseif(XEPHEM_DRAW STREQUAL "X11")
    set(COWKIT_MOTIF_XCANVAS XLIB CACHE STRING "" FORCE)
    set(COWKIT_MOTIF_X11_TARGET cowkit_x11)
    set(COWKIT_MOTIF_PRESENT GDI CACHE STRING "" FORCE)
  else()
    set(COWKIT_MOTIF_PRESENT ${XEPHEM_DRAW} CACHE STRING "" FORCE)
  endif()
endif()
# [patched] 10, requested by Forrest Cowcat: Windows (MSVC).  Only the CowKit build there (no X server,
# no system Motif); CowKit's POSIX prelude (cowkit_posix/prelude) is forced into every file of ours,
# as in the Consed Motif line, so the Unix calls stay as they are.  Winsock for the network.
if(WIN32)
  if(XEPHEM_GUI STREQUAL "WIN32" OR XEPHEM_GUI STREQUAL "OFF")
    # 48: no Motif, so no cowkit_x11 (and no Qt): only the POSIX prelude for our Unix code
    set(XEPHEM_COWKIT OFF CACHE BOOL "" FORCE)
  else()
    set(XEPHEM_COWKIT ON CACHE BOOL "" FORCE)
  endif()
  # Strawberry Perl, MSYS2 and the like put their own (MinGW) OpenSSL, zlib, png ... where CMake looks
  # when their bin is on PATH (Forrest's first MSVC build found Strawberry's): never use those.
  list(APPEND CMAKE_IGNORE_PREFIX_PATH C:/Strawberry/c C:/Strawberry/perl C:/msys64 C:/msys64/mingw64
       C:/msys64/ucrt64 C:/msys64/clang64 C:/msys64/usr C:/cygwin64 C:/MinGW)
  if(XEPHEM_COWKIT)
    include(cowkit/cowkit.cmake)
  else()
    include(cowkit/prelude.cmake)   # 48
  endif()
  target_link_libraries(xe_warnings INTERFACE cowkit_posix_prelude_forced ws2_32)
  # COWKIT_POSIX_PLAIN_SCANF: the C runtime's own sscanf / fscanf (XEphem's %s %c %[ carry no sizes
  # for sscanf_s)
  target_compile_definitions(xe_warnings INTERFACE COWKIT_POSIX_PLAIN_SCANF)
  if(MSVC)
    # warnings MSVC gives for the POSIX / C names the original uses on purpose (strcpy, sprintf, read ...)
    target_compile_definitions(xe_warnings INTERFACE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS
        _WINSOCK_DEPRECATED_NO_WARNINGS NOMINMAX)
  endif()
  # [patched] 11, requested by Forrest Cowcat: winsock2.h brings windows.h into every file that has
  # net.h (xephem.h does); its GDI and OLE parts name things XEphem uses too (FIXED in astro.h is a
  # type in wingdi.h, CY in wtypes.h).  XEphem needs neither.
  target_compile_definitions(xe_warnings INTERFACE WIN32_LEAN_AND_MEAN NOGDI)
endif()

# third-party C, kept as shipped
foreach(l jpegd png z)
  file(GLOB src CONFIGURE_DEPENDS lib${l}/*.c)
  list(FILTER src EXCLUDE REGEX "testzlib\\.c$")
  add_library(xe_${l} STATIC ${src})
  target_include_directories(xe_${l} PUBLIC lib${l} libz)
endforeach()

foreach(l astro ip lilxml)
  file(GLOB src CONFIGURE_DEPENDS lib${l}/*.cpp)
  add_library(xe_${l} STATIC ${src})
  target_include_directories(xe_${l} PUBLIC lib${l} libastro)
  target_link_libraries(xe_${l} PRIVATE xe_warnings)
endforeach()

# catalogs, object database, expressions, time, files: no GUI allowed in here
file(GLOB src CONFIGURE_DEPENDS data/*.cpp)
add_library(xe_data STATIC ${src})
target_include_directories(xe_data PUBLIC data)
target_link_libraries(xe_data PUBLIC xe_astro xe_ip xe_lilxml xe_png xe_z PRIVATE xe_warnings)   # 16: xe_z for DSS gunzip
# data/net.cpp: HTTPS through OpenSSL.  [patched] 10: on Windows it is optional (not part of the
# system: -DOPENSSL_ROOT_DIR=... or vcpkg); 62: without it https goes through Windows itself.
if(WIN32)
  find_package(OpenSSL QUIET)
else()
  find_package(OpenSSL REQUIRED)
endif()
if(WIN32 AND OpenSSL_FOUND AND OPENSSL_INCLUDE_DIR MATCHES "[Ss]trawberry|msys|[Mm]in[Gg][Ww]|cygwin")
  # 11: a MinGW OpenSSL does not link with MSVC
  message(STATUS "XEphem: ignoring the MinGW OpenSSL at ${OPENSSL_INCLUDE_DIR}")
  set(OpenSSL_FOUND FALSE)
endif()
if(OpenSSL_FOUND)
  target_link_libraries(xe_data PUBLIC OpenSSL::SSL)
else()
  target_compile_definitions(xe_data PUBLIC XEPHEM_NO_SSL)
  if(WIN32)
    target_link_libraries(xe_data PUBLIC winhttp ws2_32)
    message(STATUS "XEphem: https through Windows (WinHTTP)")   # 62: data/winhttps.cpp
  endif()
endif()

enable_testing()
# hard rule: the lower layers never include a GUI header, directly or not
add_test(NAME layers_have_no_gui COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}
  -P ${CMAKE_SOURCE_DIR}/tests/check_layers.cmake)
add_executable(data_test tests/data_test.cpp)
target_link_libraries(data_test PRIVATE xe_data xe_warnings)
add_test(NAME data_without_gui COMMAND data_test ${CMAKE_SOURCE_DIR}/GUI/xephem)
# 14: the planet views described without a GUI (data/jupview.cpp ...)
add_executable(view_test tests/view_test.cpp)
target_link_libraries(view_test PRIVATE xe_data xe_warnings)
add_test(NAME views_without_gui COMMAND view_test ${CMAKE_SOURCE_DIR}/GUI/xephem)
# 19: every Data Table cell without a GUI (data/datatable.cpp), text and logged value
add_executable(datatable_test tests/datatable_test.cpp)
target_link_libraries(datatable_test PRIVATE xe_data xe_warnings)
add_test(NAME datatable_without_gui COMMAND datatable_test ${CMAKE_SOURCE_DIR}/tests/datatable_test.fav
  ${CMAKE_SOURCE_DIR}/tests/datatable_test.expected)
set_tests_properties(datatable_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "DATATABLE_TEST: PASS" TIMEOUT 60)
# 20: the Plot tool's graph without a GUI (data/plotview.cpp)
add_executable(plot_test tests/plot_test.cpp)
target_link_libraries(plot_test PRIVATE xe_data xe_warnings)
add_test(NAME plot_without_gui COMMAND plot_test ${CMAKE_SOURCE_DIR}/GUI/xephem ${CMAKE_SOURCE_DIR}/tests
  ${CMAKE_SOURCE_DIR}/tests/plot_test.expected)
set_tests_properties(plot_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "PLOT_TEST: PASS"
  WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
# 21: the main window's numbers without a GUI (data/mainview.cpp)
add_executable(mainview_test tests/mainview_test.cpp)
target_link_libraries(mainview_test PRIVATE xe_data xe_warnings)
add_test(NAME mainview_without_gui COMMAND mainview_test ${CMAKE_SOURCE_DIR}/GUI/xephem
  ${CMAKE_SOURCE_DIR}/tests/mainview_test.expected)
set_tests_properties(mainview_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "MAINVIEW_TEST: PASS" TIMEOUT 120)
# 23: the Moon view's image and lunar features without a GUI (data/lunarview.cpp)
add_executable(lunar_test tests/lunar_test.cpp)
target_link_libraries(lunar_test PRIVATE xe_data xe_warnings)
add_test(NAME lunar_without_gui COMMAND lunar_test ${CMAKE_SOURCE_DIR}/GUI/xephem
  ${CMAKE_SOURCE_DIR}/tests/lunar_test.expected)
set_tests_properties(lunar_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "LUNAR_TEST: PASS" TIMEOUT 120)
# 25: the Earth view's geometry without a GUI (data/earthview.cpp)
add_executable(earth_test tests/earth_test.cpp)
target_link_libraries(earth_test PRIVATE xe_data xe_warnings)
add_test(NAME earth_without_gui COMMAND earth_test ${CMAKE_SOURCE_DIR}/tests/earth_test.expected)
set_tests_properties(earth_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "EARTH_TEST: PASS" TIMEOUT 120)
# 29: the main window's input fields and the resource file without a GUI (data/mainview.cpp, data/resfile.cpp)
add_executable(settings_test tests/settings_test.cpp)
target_link_libraries(settings_test PRIVATE xe_data xe_warnings)
add_test(NAME settings_without_gui COMMAND settings_test ${CMAKE_SOURCE_DIR}/tests/settings_test.expected)
set_tests_properties(settings_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "SETTINGS_TEST: PASS" TIMEOUT 120)
# 31: the Sky View's geometry without a GUI (data/skyview.cpp); 32: its background strokes (data/skydraw.cpp)
add_executable(sky_test tests/sky_test.cpp)
target_link_libraries(sky_test PRIVATE xe_data xe_warnings)
add_test(NAME sky_without_gui COMMAND sky_test ${CMAKE_SOURCE_DIR}/GUI/xephem
  ${CMAKE_SOURCE_DIR}/tests/sky_test.expected)
set_tests_properties(sky_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "SKY_TEST: PASS" TIMEOUT 120)
# 40: the tool windows' logic without a GUI (solver, close pairs, trail times, sites, gallery)
add_executable(tools_test tests/tools_test.cpp)
target_link_libraries(tools_test PRIVATE xe_data xe_warnings)
add_test(NAME tools_without_gui COMMAND tools_test ${CMAKE_SOURCE_DIR}/GUI/xephem ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_SOURCE_DIR}/tests/tools_test.expected)
# 41: the image tools' numbers without a GUI (contrast, zoom, registration, obs time, site, ext file)
add_executable(imtools_test tests/imtools_test.cpp)
target_link_libraries(imtools_test PRIVATE xe_data xe_warnings)
add_test(NAME imtools_without_gui COMMAND imtools_test ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_SOURCE_DIR}/tests/imtools_test.expected)
set_tests_properties(tools_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "TOOLS_TEST: PASS" TIMEOUT 120)
# DSS download without fork or gunzip: GET commands, zlib, FITS sizes; on POSIX also a whole
# reply through a socket pair (16)
add_executable(dss_test tests/dss_test.cpp)
target_link_libraries(dss_test PRIVATE xe_data xe_warnings)
add_test(NAME dss_without_gui COMMAND dss_test)
set_tests_properties(dss_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "DSS_TEST RESULT: PASS")
# ... and one https download through tests/fake_dss.py (CONNECT proxy + TLS on 127.0.0.1)
find_program(XE_PYTHON3 python3)
find_program(XE_OPENSSL_EXE openssl)
if(NOT WIN32 AND XE_PYTHON3 AND XE_OPENSSL_EXE)
  add_test(NAME dss_https COMMAND ${XE_PYTHON3} ${CMAKE_SOURCE_DIR}/tests/fake_dss.py
           --run $<TARGET_FILE:dss_test>)
  set_tests_properties(dss_https PROPERTIES PASS_REGULAR_EXPRESSION "DSS_HTTPS RESULT: PASS")
endif()

# 64: MPC's and Lowell's asteroids as .edb files, against the original's perl scripts
add_executable(asteroids_test tests/asteroids_test.cpp)
target_link_libraries(asteroids_test PRIVATE xe_data xe_warnings)
find_program(XE_PERL perl)
if(NOT WIN32 AND XE_PYTHON3 AND XE_PERL)
  add_test(NAME asteroids_vs_perl COMMAND ${XE_PYTHON3} ${CMAKE_SOURCE_DIR}/tests/asteroids_test.py
           $<TARGET_FILE:asteroids_test> ${CMAKE_SOURCE_DIR}/GUI/xephem/auxil)
  set_tests_properties(asteroids_vs_perl PROPERTIES PASS_REGULAR_EXPRESSION "ASTEROIDS_TEST: PASS" TIMEOUT 120)
endif()

# the network without a GUI: proxy + Auth, SOCKS 4, direct, refused connection (09; its small servers
# are POSIX sockets: not on Windows yet)
if(NOT WIN32)
  add_executable(net_test tests/net_test.cpp)
  target_link_libraries(net_test PRIVATE xe_data xe_warnings)
  add_test(NAME net_without_gui COMMAND net_test)
  set_tests_properties(net_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "NET_TEST RESULT: PASS")
  # the INDI panel's connection without a GUI (17), against a small INDI server
  add_executable(indi_test tests/indi_test.cpp)
  target_link_libraries(indi_test PRIVATE xe_data xe_warnings)
  add_test(NAME indi_without_gui COMMAND indi_test)
  # 68: the INDI panel's properties and the telescope without a GUI (data/indiprops.cpp, telescope.cpp)
  add_executable(indiprops_test tests/indiprops_test.cpp)
  target_link_libraries(indiprops_test PRIVATE xe_data xe_warnings)
  add_test(NAME indiprops_without_gui COMMAND indiprops_test)
  set_tests_properties(indi_without_gui PROPERTIES PASS_REGULAR_EXPRESSION "INDI_TEST RESULT: PASS")
endif()
# 48: the Windows interface's resource database against libX11's Xrm (Linux, where libX11 is)
if(NOT WIN32)
  find_package(X11 QUIET)
  if(X11_FOUND)
    add_executable(resdb_test tests/resdb_test.cpp GUI/xephem/fallbacks.cpp)
    target_include_directories(resdb_test PRIVATE GUI/win32 GUI/win32/xshim ${X11_INCLUDE_DIR})
    target_link_libraries(resdb_test PRIVATE cowkit_motif_core ${X11_X11_LIB} xe_warnings)
    add_test(NAME win32_resdb_vs_xrm COMMAND resdb_test ${CMAKE_SOURCE_DIR}/tests/resdb_test.res)
    set_tests_properties(win32_resdb_vs_xrm PROPERTIES PASS_REGULAR_EXPRESSION "RESDB_TEST RESULT: PASS")
  endif()
endif()
# 50: the sites' time zone rules (used on Windows) against the C library's
add_executable(tzposix_test tests/tzposix_test.cpp)
target_link_libraries(tzposix_test PRIVATE xe_data xe_warnings)
add_test(NAME tz_rules COMMAND tzposix_test ${CMAKE_SOURCE_DIR}/GUI/xephem)
set_tests_properties(tz_rules PROPERTIES PASS_REGULAR_EXPRESSION "TZPOSIX_TEST RESULT: PASS")
# 50: the Windows interface's main window logic, against the Motif program clicked by xdotool
add_executable(mainmodel_test tests/mainmodel_test.cpp GUI/win32/mainmodel.cpp GUI/win32/prefs_w.cpp
  GUI/xephem/fallbacks.cpp)
target_include_directories(mainmodel_test PRIVATE GUI/win32 BEFORE GUI/win32/xshim)
target_link_libraries(mainmodel_test PRIVATE cowkit_motif_core xe_data xe_warnings)
if(XEPHEM_GUI STREQUAL "MOTIF" AND NOT XEPHEM_COWKIT)
  find_package(Python3 QUIET COMPONENTS Interpreter)
  if(Python3_FOUND)
    # about 6 minutes: real clicks on the real program
    add_test(NAME win32_mainwin_vs_motif COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/mainwin_oracle.py
             --bin $<TARGET_FILE:xephem> --model $<TARGET_FILE:mainmodel_test>)
    set_tests_properties(win32_mainwin_vs_motif PROPERTIES TIMEOUT 1200 RUN_SERIAL ON
                         PASS_REGULAR_EXPRESSION "MAINWIN_ORACLE RESULT: (PASS|SKIP)"
                         FAIL_REGULAR_EXPRESSION "MAINWIN_ORACLE RESULT: FAIL")
  endif()
endif()
# 59: dragging the sky and the globe by hand, requested by Forrest Cowcat
add_executable(grab_test tests/grab_test.cpp)
target_link_libraries(grab_test PRIVATE xe_data xe_warnings)
add_test(NAME view_grab COMMAND grab_test)
set_tests_properties(view_grab PROPERTIES PASS_REGULAR_EXPRESSION "GRAB RESULT: PASS")
# 58: CowKit's graphics options (performance display, HDR switch) without a window, requested by Forrest Cowcat
set(_gfx ${CMAKE_SOURCE_DIR}/third_party/cowkit_0.39.03/cowkit_x11)
add_executable(gfxhudtest ${_gfx}/tests/gfxhudtest.cpp ${_gfx}/graphics/gfxhud.cpp ${_gfx}/graphics/gfxload.cpp ${_gfx}/graphics/gfxscene.cpp)
target_link_libraries(gfxhudtest PRIVATE ${CMAKE_DL_LIBS})
if(MSVC)
  target_compile_definitions(gfxhudtest PRIVATE _CRT_SECURE_NO_WARNINGS)   # 71: C4996 on getenv
  target_compile_options(gfxhudtest PRIVATE /W3 /utf-8)   # 71: C4819 where the code page is not UTF-8 (936)
endif()
add_test(NAME cowkit_gfxhudtest COMMAND gfxhudtest)
set_tests_properties(cowkit_gfxhudtest PROPERTIES PASS_REGULAR_EXPRESSION "GFXHUDTEST RESULT: PASS")
add_executable(astro_test tests/test.cpp)
target_link_libraries(astro_test PRIVATE xe_astro xe_warnings)
if(NOT WIN32)
  target_link_libraries(astro_test PRIVATE m)
endif()
add_test(NAME astro_regression COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:astro_test>
  -DREF=${CMAKE_SOURCE_DIR}/tests/output.expected -P ${CMAKE_SOURCE_DIR}/tests/compare.cmake)

if(XEPHEM_GUI STREQUAL "MOTIF" AND XEPHEM_COWKIT)
  include(cowkit/cowkit.cmake)
  file(GLOB src CONFIGURE_DEPENDS GUI/xephem/*.cpp)
  add_executable(xephem ${src})
  target_compile_definitions(xephem PRIVATE _CONST_X_STRING XEPHEM_ON_COWKIT_X11)   # 58: Graphics Settings
  target_link_libraries(xephem PRIVATE xe_warnings xe_data xe_astro xe_ip xe_lilxml xe_jpegd xe_png xe_z
    ck_Xm ck_Xmu ck_Xt cowkit_x11_xext cowkit_x11)
  if(NOT WIN32)
    target_link_libraries(xephem PRIVATE m)
  endif()
  if(MSVC)
    # as Consed: files open in binary mode as on Linux (binmode.obj), and Linux's 8 MB stack
    target_link_options(xephem PRIVATE binmode.obj /STACK:8388608)
  elseif(MINGW)
    target_link_libraries(xephem PRIVATE ${XEPHEM_BINMODE})   # 52
  endif()
  if(WIN32)
    target_sources(xephem PRIVATE GUI/win32/xephem.rc)       # 72: the icon
    target_link_libraries(xephem PRIVATE shell32 advapi32)   # 10: winopen.cpp (ShellExecute, the registry)
  endif()
  target_link_options(xephem PRIVATE ${XEPHEM_COWKIT_LINK})
  add_dependencies(xephem xephem_cowkit_data)
elseif(XEPHEM_GUI STREQUAL "MOTIF")
  find_package(Motif REQUIRED)
  find_package(X11 REQUIRED)
  find_package(OpenSSL REQUIRED)
  file(GLOB src CONFIGURE_DEPENDS GUI/xephem/*.cpp)
  add_executable(xephem ${src})
  target_compile_definitions(xephem PRIVATE _CONST_X_STRING)
  target_include_directories(xephem PRIVATE ${MOTIF_INCLUDE_DIR} ${X11_INCLUDE_DIR})
  target_link_libraries(xephem PRIVATE xe_warnings xe_data xe_astro xe_ip xe_lilxml xe_jpegd xe_png xe_z
    ${MOTIF_LIBRARIES} ${X11_Xt_LIB} ${X11_Xmu_LIB} ${X11_Xext_LIB} ${X11_X11_LIB} OpenSSL::SSL m)
endif()
# [patched] 49: X's drawing rules on memory for the Windows interface's views (built everywhere, so
# Linux can check it against a real X server), requested by Forrest Cowcat
# 50: XCanvas and the resource database live in CowKit (cowkit_motif, the half without Qt)
set(XEPHEM_CKM ${CMAKE_SOURCE_DIR}/third_party/cowkit_0.39.03/cowkit_motif)
if(NOT COWKIT_X11_LIBX11_DIR)
  set(COWKIT_X11_LIBX11_DIR ${CMAKE_SOURCE_DIR}/third_party/x11)
endif()
if(XEPHEM_YOURS)
  set(YOURS_TESTS OFF CACHE BOOL "" FORCE)
  add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/cowkit_0.39.03/cowkit_winapi yours)
endif()
include(${XEPHEM_CKM}/cowkit_motif_core.cmake)
# 60: the shapes the graphics card draws, against X's pixels, requested by Forrest Cowcat
add_executable(scene_test ${XEPHEM_CKM}/tests/scene_test.cpp)
target_link_libraries(scene_test PRIVATE cowkit_motif_xcanvas)
if(MSVC)
  target_compile_options(scene_test PRIVATE /W3 /utf-8)   # 71: as gfxhudtest
endif()
set_target_properties(scene_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
add_test(NAME cowkit_scene_test COMMAND scene_test)
set_tests_properties(cowkit_scene_test PROPERTIES PASS_REGULAR_EXPRESSION "SCENE_TEST RESULT: PASS")
# the DrawList player on an XCanvas (GUI/win32/drawlist_w.cpp): views' drawings from data/
add_library(xe_dlw STATIC GUI/win32/drawlist_w.cpp)
target_include_directories(xe_dlw PUBLIC GUI/win32)
target_link_libraries(xe_dlw PUBLIC cowkit_motif_xcanvas xe_data PRIVATE xe_warnings)
set_target_properties(xe_dlw PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
# 52: the Windows interface's views, without their windows
set(XEPHEM_VIEWS_W GUI/win32/viewres_w.cpp GUI/win32/moonsview_w.cpp
  GUI/win32/marsscene_w.cpp GUI/win32/moonscene_w.cpp GUI/xephem/jpegread.cpp   # 53
  GUI/win32/rottext_w.cpp GUI/win32/trails_w.cpp GUI/win32/favs_w.cpp GUI/win32/solsysscene_w.cpp GUI/win32/earthscene_w.cpp   # 54
  GUI/win32/eyeps_w.cpp GUI/win32/hznprof_w.cpp GUI/win32/fldstars_w.cpp GUI/win32/skyscene_w.cpp   # 56
  GUI/win32/skyhist_w.cpp GUI/win32/skybin_w.cpp   # 57
  GUI/win32/skyimage_w.cpp   # 62
  GUI/win32/tools_w.cpp GUI/win32/toolscene_w.cpp   # 63
  GUI/win32/annot_w.cpp)   # 68
add_library(xe_views_w STATIC ${XEPHEM_VIEWS_W})
target_include_directories(xe_views_w PRIVATE GUI/xephem)   # jpegread.h alone
target_link_libraries(xe_views_w PUBLIC xe_dlw cowkit_motif_core xe_data xe_ip xe_jpegd xe_lilxml PRIVATE xe_warnings)
set_target_properties(xe_views_w PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
add_executable(view_w_shot tests/view_w_shot.cpp GUI/win32/mainmodel.cpp GUI/win32/prefs_w.cpp GUI/xephem/fallbacks.cpp)
target_include_directories(view_w_shot PRIVATE GUI/win32 BEFORE GUI/win32/xshim)
target_link_libraries(view_w_shot PRIVATE xe_views_w xe_warnings)
# 71: the tests open files in binary mode too, as the program: moon.fts, the FITS images and the resource
# files read short in text mode.  MSVC: a link option; in target_link_libraries CMake looks for
# binmode.obj.lib (LNK1181)
foreach(t view_w_shot data_test view_test datatable_test plot_test mainview_test lunar_test earth_test settings_test
    sky_test tools_test imtools_test dss_test asteroids_test tzposix_test mainmodel_test)
  if(MSVC)
    target_link_options(${t} PRIVATE binmode.obj)
  elseif(MINGW)
    target_link_libraries(${t} PRIVATE ${XEPHEM_BINMODE})
  endif()
endforeach()
# the same drawing with no X anywhere: the checksum Linux gets, so a Windows build can show it draws alike
add_executable(xcanvas_selftest tests/xcanvas_selftest.cpp)
target_link_libraries(xcanvas_selftest PRIVATE xe_dlw xe_warnings)
add_test(NAME win32_xcanvas_selftest COMMAND xcanvas_selftest)
set_tests_properties(win32_xcanvas_selftest PROPERTIES PASS_REGULAR_EXPRESSION "XCANVAS_SELFTEST RESULT: PASS")
if(NOT WIN32 AND X11_FOUND)
  add_executable(xcanvas_test ${XEPHEM_CKM}/tests/xcanvas_test.cpp)
  target_include_directories(xcanvas_test PRIVATE ${X11_INCLUDE_DIR})
  target_link_libraries(xcanvas_test PRIVATE cowkit_motif_xcanvas ${X11_X11_LIB} xe_warnings)
  find_program(XEPHEM_XVFB_RUN xvfb-run)
  if(XEPHEM_XVFB_RUN)
    add_test(NAME win32_xcanvas_vs_x COMMAND ${XEPHEM_XVFB_RUN} -a -s "-screen 0 1024x768x24" $<TARGET_FILE:xcanvas_test>)
  else()
    add_test(NAME win32_xcanvas_vs_x COMMAND xcanvas_test)
  endif()
  set_tests_properties(win32_xcanvas_vs_x PROPERTIES PASS_REGULAR_EXPRESSION "XCANVAS_TEST RESULT: (PASS|SKIP)"
                       FAIL_REGULAR_EXPRESSION "XCANVAS_TEST RESULT: FAIL")
  add_executable(drawlist_w_test tests/drawlist_w_test.cpp)
  target_include_directories(drawlist_w_test PRIVATE ${X11_INCLUDE_DIR})
  target_link_libraries(drawlist_w_test PRIVATE xe_dlw ${X11_X11_LIB} xe_warnings)
  if(XEPHEM_XVFB_RUN)
    add_test(NAME win32_drawlist_vs_x COMMAND ${XEPHEM_XVFB_RUN} -a -s "-screen 0 1024x768x24"
             $<TARGET_FILE:drawlist_w_test> ${CMAKE_SOURCE_DIR}/GUI/xephem)
  else()
    add_test(NAME win32_drawlist_vs_x COMMAND drawlist_w_test ${CMAKE_SOURCE_DIR}/GUI/xephem)
  endif()
  set_tests_properties(win32_drawlist_vs_x PROPERTIES PASS_REGULAR_EXPRESSION "DRAWLIST_W_TEST RESULT: (PASS|SKIP)"
                       FAIL_REGULAR_EXPRESSION "DRAWLIST_W_TEST RESULT: FAIL" TIMEOUT 300)
  add_executable(rottext_w_test tests/rottext_w_test.cpp GUI/xephem/rotated.cpp)   # 54
  target_include_directories(rottext_w_test PRIVATE ${X11_INCLUDE_DIR} GUI/xephem)
  target_link_libraries(rottext_w_test PRIVATE xe_views_w ${X11_X11_LIB} xe_warnings)
  if(XEPHEM_XVFB_RUN)
    add_test(NAME win32_rottext_vs_x COMMAND ${XEPHEM_XVFB_RUN} -a -s "-screen 0 1024x768x24" $<TARGET_FILE:rottext_w_test>)
  else()
    add_test(NAME win32_rottext_vs_x COMMAND rottext_w_test)
  endif()
  set_tests_properties(win32_rottext_vs_x PROPERTIES PASS_REGULAR_EXPRESSION "ROTTEXT_W_TEST RESULT: (PASS|SKIP)"
                       FAIL_REGULAR_EXPRESSION "ROTTEXT_W_TEST RESULT: FAIL")
endif()
# [patched] 48: the native Windows interface (GUI/win32), requested by Forrest Cowcat
if(XEPHEM_GUI STREQUAL "WIN32")
  include(GUI/win32/win32.cmake)
endif()
