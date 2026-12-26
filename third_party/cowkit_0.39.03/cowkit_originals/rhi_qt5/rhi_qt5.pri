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
# rhi_qt5.pri -- for a qmake program: include( .../cowkit_originals/rhi_qt5/rhi_qt5.pri ).
# Without a patched Qt 5.15 it says so and adds nothing.
exists($$[QT_INSTALL_HEADERS]/QtGui/qrhi.h) {
    COWKIT_ROOT_QT5 = $$clean_path($$PWD/../..)
    QT *= widgets
    INCLUDEPATH *= $$COWKIT_ROOT_QT5
    DEFINES += COWKIT_RHI_QT5
    HEADERS += $$PWD/rhiWidget_qt5.h
    SOURCES += $$PWD/rhiWidget_qt5.cpp
    !contains(SOURCES, .*UiSettings_qt.cpp): SOURCES += $$COWKIT_ROOT_QT5/cowkit_originals/settings/UiSettings_qt.cpp
    RESOURCES += $$PWD/shaders/rhiWidget_qt5.qrc
    exists($$[QT_INSTALL_HEADERS]/QtGui/qrhid3d9.h): win32: DEFINES += COWKIT_RHI_QT5_D3D9
    win32 {
        COWKIT_QRHI_H = $$cat($$[QT_INSTALL_HEADERS]/QtGui/qrhi.h, lines)
        contains(COWKIT_QRHI_H, ".*HDRExtendedSrgbLinear.*") {
            DEFINES += COWKIT_RHI_QT5_HDR
            HEADERS += $$PWD/rhiHdr_qt5.h
            SOURCES += $$PWD/rhiHdr_qt5.cpp
        }
    }
} else: message("cowkit rhi_qt5: this Qt has no public QRhi (not_cowkit_qtbase/5.15.2): left out")
