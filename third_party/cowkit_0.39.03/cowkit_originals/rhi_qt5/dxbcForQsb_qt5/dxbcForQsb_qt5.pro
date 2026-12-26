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
# dxbcForQsb_qt5.pro -- see dxbcForQsb_qt5.cpp.  Build it with the patched Qt 5.15.2.
!win32: error("dxbcForQsb_qt5 is for Windows (D3DCompile)")
QT = core gui
CONFIG += console c++17 warn_on
CONFIG -= app_bundle
msvc: QMAKE_CXXFLAGS += -utf-8
TARGET = dxbcForQsb_qt5
SOURCES += dxbcForQsb_qt5.cpp
