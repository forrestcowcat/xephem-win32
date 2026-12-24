# XEPHEM_COWKIT=ON: the same Motif program with no X server -- libX11 is CowKit's cowkit_x11
# (Qt 6 underneath), Xt / Xmu / Motif are built here from source on top of it, as the user's
# Consed Motif line does.  Sources: third_party/ (cowkit_0.38.00; x11/ and motif/ from Consed
# qt3b_m7_01).  requested by Forrest Cowcat.
# [patched] 10: included once (on Windows the top CMakeLists does it first, for the POSIX prelude)
include_guard(GLOBAL)
set(XEPHEM_TP ${CMAKE_SOURCE_DIR}/third_party)
set(XEPHEM_COWKIT_DIR ${XEPHEM_TP}/cowkit_0.38.00)
include(${CMAKE_CURRENT_LIST_DIR}/xlibs_sources.cmake)

set(COWKIT_JUCE OFF CACHE BOOL "" FORCE)
set(COWKIT_X11 ON CACHE BOOL "" FORCE)
set(COWKIT_X11_LIBX11_DIR ${XEPHEM_TP}/x11 CACHE PATH "" FORCE)
if(MINGW)
  set(COWKIT_X11_TESTS OFF CACHE BOOL "" FORCE)   # 74: xgraphicstest.c wants C11's timespec_get, which msvcrt.dll has not
else()
  set(COWKIT_X11_TESTS ON CACHE BOOL "" FORCE)
endif()
set(COWKIT_POSIX_TEXT_TEST ON CACHE BOOL "" FORCE)   # 10: the prelude's fnmatch / strptime (Windows) against glibc
foreach(_o COWKIT_QT COWKIT_ORIGINALS COWKIT_MOTIF COWKIT_POSIX COWKIT_WIN32 COWKIT_BUILD_TESTS COWKIT_JUCE_AUDIO_DEVICES)
  set(${_o} OFF CACHE BOOL "" FORCE)
endforeach()
if(NOT WIN32)
  # The libX11 tree is configured for Windows (VcXsrv): on Linux its config.h goes (74: CowKit 0.37.42
  # leaves imTrans.c out by itself).
  set(COWKIT_X11_EXTRA_INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/linux CACHE STRING "" FORCE)
  # Qt 6 Gui on Linux brings the system's libX11.so in: keep our Xlib's names inside the program
  set(XEPHEM_COWKIT_LINK -Wl,--exclude-libs,ALL)
  set(COWKIT_X11_TEST_LINK_OPTIONS ${XEPHEM_COWKIT_LINK} CACHE STRING "" FORCE)
endif()
# [patched] 10, requested by Forrest Cowcat: Windows as the Consed Motif line builds it --
# XEPHEM_COWKIT_BACKEND QT (tier 3b, the default: Qt 6 windows, QRhi / QPainter) or WIN32 (tier 3a:
# Win32 windows, GDI, no Qt at all); and CowKit's POSIX prelude for MSVC.
if(WIN32)
  set(XEPHEM_COWKIT_BACKEND "QT" CACHE STRING "cowkit_x11's window half on Windows: QT (Qt 6) or WIN32 (GDI, no Qt)")
  set_property(CACHE XEPHEM_COWKIT_BACKEND PROPERTY STRINGS QT WIN32)
  set(COWKIT_X11_BACKEND ${XEPHEM_COWKIT_BACKEND} CACHE STRING "" FORCE)
  set(COWKIT_X11_WIN32_DRAW "GDI" CACHE STRING "" FORCE)
  set(COWKIT_X11_RHI ON CACHE BOOL "" FORCE)
  set(COWKIT_POSIX_PRELUDE ON CACHE BOOL "" FORCE)
  if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
  endif()
endif()
# [patched] 50, requested by Forrest Cowcat: XEPHEM_DRAW as cowkit_x11's own switches
if(XEPHEM_DRAW MATCHES "^(QRHI|QPAINTER)$")
  set(XEPHEM_COWKIT_BACKEND QT)
  set(COWKIT_X11_BACKEND QT CACHE STRING "" FORCE)
  if(XEPHEM_DRAW STREQUAL "QRHI")
    set(COWKIT_X11_RHI ON CACHE BOOL "" FORCE)
  else()
    set(COWKIT_X11_RHI OFF CACHE BOOL "" FORCE)
  endif()
elseif(XEPHEM_DRAW MATCHES "^(WIN32RHI|GDI)$")
  set(XEPHEM_COWKIT_BACKEND WIN32)
  set(COWKIT_X11_BACKEND WIN32 CACHE STRING "" FORCE)
  if(XEPHEM_DRAW STREQUAL "WIN32RHI")
    set(COWKIT_X11_WIN32RHI ON CACHE BOOL "" FORCE)
  else()
    set(COWKIT_X11_WIN32RHI OFF CACHE BOOL "" FORCE)
  endif()
endif()
if(NOT WIN32 OR XEPHEM_COWKIT_BACKEND STREQUAL "QT")
  find_package(Qt6 REQUIRED COMPONENTS Gui)
endif()
add_subdirectory(${XEPHEM_COWKIT_DIR} cowkit)
if(XEPHEM_DRAW STREQUAL "QRHI" AND NOT COWKIT_X11_RHI)
  message(WARNING "XEPHEM_DRAW=QRHI needs Qt 6.6 or later with Qt6::GuiPrivate; this Qt (${Qt6Gui_VERSION}) gives QPAINTER")
endif()

set(X_TOP ${XEPHEM_TP}/x11)
if(MINGW)
  # [patched] 50: MinGW-w64 (tests/mingw64-toolchain.cmake) defines its own compiler names, and its
  # winsock has timeval; the rest as MSVC
  set(X_DEFINES WIN32 WINDOWS _POSIX_ X_NOT_POSIX FAKEIT HAVE_CONFIG_H _BSD_SOURCE XKB)   # 74: no mode_t=int, as CowKit 0.37.39: MinGW has a mode_t
elseif(WIN32)
  set(X_DEFINES WIN32 _WIN32 _WINDOWS WINDOWS _MBCS __MINGW32__ _POSIX_ X_NOT_POSIX _TIMEVAL_DEFINED
      mode_t=int __STDC__ FAKEIT HAVE_CONFIG_H _BSD_SOURCE _WIN32_WINNT=0x0501 XKB __i386__)
else()
  set(X_DEFINES HAVE_CONFIG_H XKB _DEFAULT_SOURCE _GNU_SOURCE HAVE_REALLOCARRAY)
endif()
set(X_INCLUDES ${X_TOP}/include ${X_TOP}/include/X11 ${X_TOP}/generated)
if(WIN32)
  list(PREPEND X_INCLUDES ${XEPHEM_COWKIT_DIR}/cowkit_posix/prelude/include)   # as Consed's X11_COMMON_INCLUDES
endif()
if(MSVC)
  set(X_OPTIONS /W3 /utf-8)
else()
  set(X_OPTIONS -w -fno-strict-aliasing)   # third-party C, as it is (libjpegd / libpng / libz are built the same way)
endif()

add_library(ck_Xt STATIC ${XT_SOURCES})
target_compile_definitions(ck_Xt PRIVATE ${X_DEFINES} "ERRORDB=\"XtErrorDB\"" COWKIT_X11)
target_compile_definitions(ck_Xt PUBLIC XT_NO_SM)
if(NOT MSVC)
  # Xresource.h uses intptr_t without including <stdint.h>; on Windows CowKit's POSIX prelude brings it
  target_compile_options(ck_Xt PUBLIC "SHELL:-include stdint.h")
endif()
target_compile_options(ck_Xt PRIVATE ${X_OPTIONS})
if(MINGW)
  target_include_directories(ck_Xt PRIVATE ${CMAKE_CURRENT_LIST_DIR}/mingw)   # 50: an empty X11/ICE/ICElib.h
endif()
target_include_directories(ck_Xt PRIVATE ${X_TOP}/libXt ${X_INCLUDES})
target_link_libraries(ck_Xt PUBLIC cowkit_x11)

add_library(ck_Xmu STATIC ${XMU_SOURCES})
target_compile_definitions(ck_Xmu PRIVATE ${X_DEFINES} "BITMAPDIR=\"bitmaps\"")
target_compile_options(ck_Xmu PRIVATE ${X_OPTIONS})
target_include_directories(ck_Xmu PRIVATE ${X_TOP}/libXmu ${X_INCLUDES} ${X_TOP}/include/X11/Xmu)
target_link_libraries(ck_Xmu PUBLIC ck_Xt cowkit_x11_xext cowkit_x11)

set(MOTIF_TOP ${XEPHEM_TP}/motif)
add_library(ck_Xm STATIC ${XM_SOURCES})
target_compile_definitions(ck_Xm PRIVATE ${X_DEFINES}
    NO_ZPIPE "XMBINDDIR_FALLBACK=\"bindings\"" "INCDIR=\"include/X11\"" "LIBDIR=\"lib/X11\"")
target_compile_options(ck_Xm PRIVATE ${X_OPTIONS})
if(MINGW)
  # 74: with CowKit 0.37.37's prelude Xos.h's one-argument macro gettimeofday came before MinGW's own
  # declaration of it: that header first
  set_source_files_properties(${XEPHEM_TP}/motif/lib/Xm/Xmos.c PROPERTIES COMPILE_OPTIONS "-include;sys/time.h")
endif()
target_include_directories(ck_Xm PRIVATE ${MOTIF_TOP}/include ${MOTIF_TOP}/lib/Xm ${X_INCLUDES})
target_include_directories(ck_Xm PUBLIC ${MOTIF_TOP}/lib)
target_link_libraries(ck_Xm PUBLIC ck_Xmu ck_Xt cowkit_x11_xext cowkit_x11)

# Xlib's locale data and Motif's osf keysym names, next to the program (cowkit_x11 looks there)
add_custom_target(xephem_cowkit_data ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_LIST_DIR}/locale ${CMAKE_BINARY_DIR}/locale
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_LIST_DIR}/XKeysymDB ${CMAKE_BINARY_DIR}/XKeysymDB)

# Xt's input sources on cowkit_x11 (XtAppAddInput: XEphem's splash window and network code)
if(NOT WIN32)
  add_executable(xt_input_test ${CMAKE_SOURCE_DIR}/tests/xt_input_test.c)
  target_compile_options(xt_input_test PRIVATE -Wall -Wextra)
  target_link_libraries(xt_input_test PRIVATE ck_Xt cowkit_x11)
  target_link_options(xt_input_test PRIVATE ${XEPHEM_COWKIT_LINK})
  add_test(NAME xt_input_on_cowkit COMMAND xt_input_test)
  set_tests_properties(xt_input_on_cowkit PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                       PASS_REGULAR_EXPRESSION "XT_INPUT_TEST RESULT: PASS")
endif()
