# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
# Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
# in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# Permission is hereby granted, free of charge, to any person obtaining a copy of this software
# and associated documentation files, to deal in the software without restriction, subject to
# the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
# cowkit_originals/rhi_qt5: add_subdirectory() from CowKit's CMakeLists.txt when the Qt is 5
# (cowkit_originals block).  A target of its own: cowkit_rhi_qt5.
# The program calls Q_INIT_RESOURCE( rhiWidget_qt5 ) once (static library).
find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets)
set(_ck_qrhi "")
foreach(_dir IN LISTS Qt5Gui_INCLUDE_DIRS)
  if(EXISTS "${_dir}/qrhi.h")
    set(_ck_qrhi "${_dir}/qrhi.h")
  endif()
endforeach()
if(NOT _ck_qrhi)
  message(STATUS "cowkit_rhi_qt5: this Qt has no public QRhi (not_cowkit_qtbase/5.15.2): left out")
  return()
endif()
get_filename_component(_ck_qrhi_dir "${_ck_qrhi}" DIRECTORY)
add_library(cowkit_rhi_qt5 STATIC rhiWidget_qt5.h rhiWidget_qt5.cpp shaders/rhiWidget_qt5.qrc)
set_target_properties(cowkit_rhi_qt5 PROPERTIES AUTOMOC ON AUTORCC ON)
target_compile_features(cowkit_rhi_qt5 PUBLIC cxx_std_17)
target_include_directories(cowkit_rhi_qt5 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../..")
target_link_libraries(cowkit_rhi_qt5 PUBLIC Qt5::Core Qt5::Gui Qt5::Widgets)
if(TARGET cowkit_originals)
  target_link_libraries(cowkit_rhi_qt5 PUBLIC cowkit_originals)
else()
  target_sources(cowkit_rhi_qt5 PRIVATE ../settings/UiSettings_qt.cpp)
endif()
if(MSVC)
  target_compile_options(cowkit_rhi_qt5 PRIVATE /W4 /utf-8)
endif()
if(WIN32 AND EXISTS "${_ck_qrhi_dir}/qrhid3d9.h")
  target_compile_definitions(cowkit_rhi_qt5 PUBLIC COWKIT_RHI_QT5_D3D9)
endif()
if(WIN32)
  file(STRINGS "${_ck_qrhi}" _ck_hdr REGEX "HDRExtendedSrgbLinear")
  if(_ck_hdr)
    target_sources(cowkit_rhi_qt5 PRIVATE rhiHdr_qt5.h rhiHdr_qt5.cpp)
    target_compile_definitions(cowkit_rhi_qt5 PUBLIC COWKIT_RHI_QT5_HDR)
  endif()
endif()
