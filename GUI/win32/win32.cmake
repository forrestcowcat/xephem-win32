# [patched] 48, requested by Forrest Cowcat: XEPHEM_GUI=WIN32, the native Windows interface.
# USER32 / GDI / common controls on data/ (no X, no Motif, no Qt); views later through CowKit's
# Win32RHI.  GUI/xephem/fallbacks.cpp (the resource defaults) is shared with the Motif program.
file(GLOB src CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/GUI/win32/*.cpp)
# 49: the DrawList player is a library of its own (xe_dlw), the views too (xe_views_w)
list(FILTER src EXCLUDE REGEX "/GUI/win32/(drawlist_w|viewres_w|moonsview_w|marsscene_w|moonscene_w|rottext_w|trails_w|favs_w|solsysscene_w|earthscene_w|eyeps_w|hznprof_w|fldstars_w|skyscene_w|skyimage_w|skyhist_w|skybin_w|tools_w|toolscene_w)\\.cpp$")
if(WIN32)
  set(_rc ${CMAKE_SOURCE_DIR}/GUI/win32/xephem.rc)
endif()
add_executable(xephem WIN32 ${src} ${CMAKE_SOURCE_DIR}/GUI/xephem/fallbacks.cpp
  ${CMAKE_SOURCE_DIR}/GUI/xephem/winopen.cpp   # 57: Endless Sun
  ${CMAKE_SOURCE_DIR}/GUI/xephem/finddata.cpp   # 74: the data folder from where the program is
  ${_rc})   # 72: the icon
target_include_directories(xephem PRIVATE ${CMAKE_SOURCE_DIR}/GUI/win32 ${CMAKE_SOURCE_DIR}/GUI/win32/xshim)
target_compile_definitions(xephem PRIVATE UNICODE _UNICODE)
if(XEPHEM_YOURS)
  target_compile_definitions(xephem PRIVATE NOMINMAX XEPHEM_YOURS)
  target_link_libraries(xephem PRIVATE xe_warnings xe_views_w xe_dlw cowkit_motif_xm cowkit_motif_core xe_data xe_astro xe_ip xe_lilxml
    xe_jpegd xe_png xe_z CowKit::WinApiMain CowKit::WinApi)
  cowkit_winapi_rc(xephem ${CMAKE_SOURCE_DIR}/GUI/win32/xephem.rc)   # the windows' icon (72), compiled by windres (CowKit 0.38.10)
  return()
endif()
target_link_libraries(xephem PRIVATE xe_warnings xe_views_w xe_dlw cowkit_motif_xm cowkit_motif_core xe_data xe_astro xe_ip xe_lilxml xe_jpegd xe_png xe_z
  cowkit_win32rhi comctl32 user32 gdi32 shell32 advapi32 ws2_32)
if(MSVC)
  target_link_options(xephem PRIVATE binmode.obj /STACK:8388608)   # as the Motif build
else()
  target_link_libraries(xephem PRIVATE ${XEPHEM_BINMODE})   # 52
  target_link_options(xephem PRIVATE -municode -Wl,--stack,8388608)   # wWinMain under MinGW
endif()
