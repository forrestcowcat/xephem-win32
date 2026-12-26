# [patched] 48, requested by Forrest Cowcat: Windows without Motif (XEPHEM_GUI=WIN32 or OFF).
# Only CowKit's POSIX prelude (our Unix code compiles unchanged, as in the Motif build) and,
# for the native interface, CowKit's Win32RHI (Direct3D 11 / 12 / 9, OpenGL, Vulkan; GDI fallback).
# No cowkit_x11 (52: but for XEPHEM_DRAW=X11), no Qt.
include_guard(GLOBAL)
set(XEPHEM_TP ${CMAKE_SOURCE_DIR}/third_party)
set(XEPHEM_COWKIT_DIR ${XEPHEM_TP}/cowkit_0.39.03)
foreach(_o COWKIT_JUCE COWKIT_X11 COWKIT_QT COWKIT_ORIGINALS COWKIT_MOTIF COWKIT_POSIX COWKIT_WIN32
           COWKIT_BUILD_TESTS COWKIT_JUCE_AUDIO_DEVICES COWKIT_X11_TESTS COWKIT_POSIX_TEXT_TEST)
  set(${_o} OFF CACHE BOOL "" FORCE)
endforeach()
if(XEPHEM_GUI STREQUAL "WIN32" AND XEPHEM_DRAW STREQUAL "X11")
  set(COWKIT_X11 ON CACHE BOOL "" FORCE)
  set(COWKIT_X11_LIBX11_DIR ${XEPHEM_TP}/x11 CACHE PATH "" FORCE)
  set(COWKIT_X11_BACKEND WIN32 CACHE STRING "" FORCE)
  set(COWKIT_X11_WIN32_DRAW GDI CACHE STRING "" FORCE)
  set(COWKIT_X11_RHI OFF CACHE BOOL "" FORCE)
  set(COWKIT_X11_WIN32RHI OFF CACHE BOOL "" FORCE)   # the views present by themselves
endif()
set(COWKIT_POSIX_PRELUDE ON CACHE BOOL "" FORCE)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()
add_subdirectory(${XEPHEM_COWKIT_DIR} cowkit)
if(XEPHEM_GUI STREQUAL "WIN32")
  add_subdirectory(${XEPHEM_COWKIT_DIR}/win32rhi cowkit_win32rhi)
endif()
