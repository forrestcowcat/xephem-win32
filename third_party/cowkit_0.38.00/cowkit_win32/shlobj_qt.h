/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_win32: what a Windows program gets from the Win32 API and Qt does not give it, written
 * from scratch (first for Forrest Cowcat's Qt port of Consed, where it was the port's own code; no
 * Consed or Windows SDK code is used). Files are named after the Windows SDK header the API comes
 * from (shlobj.h -> shlobj_qt.h). Built on Windows only.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// CowKit 0.16.8: moved from the Consed Qt port (29.2.5.64, askUserForAceFile_qt.h), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// shlobj_qt.h -- the classic Windows folder browser (shlobj.h's SHBrowseForFolderW) for a Qt
// program (see shlobj_qt.cpp).  Windows only: on the other systems the header is empty.
#ifndef COWKIT_WIN32_SHLOBJ_QT_H
#define COWKIT_WIN32_SHLOBJ_QT_H

#include <QString>

// (CowKit: QT_FORWARD_DECLARE_CLASS, so that a Qt built with a namespace works)
QT_FORWARD_DECLARE_CLASS(QWidget)

#ifdef _WIN32

namespace cowkit::win32 {

// the classic Windows folder browser, starting at soStartDir; "" if the
// user cancelled (Consed: filePopupAndGetAceFilename.cpp).  pParent (may be null) owns the
// window; soTitle is the line above the folder tree.
QString soClassicBrowseForFolder( QWidget* pParent, const QString& soTitle,
                                  const QString& soStartDir );

}   // namespace cowkit::win32

#endif

#endif
