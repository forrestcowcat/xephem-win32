/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// CowKit 0.37.35.02 (requested by Forrest Cowcat: "原版 win32 有 qt 没有的东西 你也要收进猫包"): from Nestopia Qt
// 1.540.93 (NstQtColorDialog, 1.540.37), where it was the port's own code: what the original's Win32 had and Qt has not. The notes
// below are that file's; "the original" is Nestopia 1.40.

#pragma once

#include <QtGlobal>   // QT_BEGIN_NAMESPACE

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals
{
	// The original's ::ChooseColor( CHOOSECOLOR{ CC_FULLOPEN|CC_RGBINIT } ), shared by
	// Preferences (menu colors) and Launcher::Colors (list colors), 1.540.31.
	// The system's own color dialog, requested by Forrest Cowcat (native dialogs): on Windows
	// it is ChooseColor itself; elsewhere QColorDialog (native where the platform has one).
	// color is a COLORREF (0x00BBGGRR), customColors the dialog's 16 custom colors (also
	// COLORREFs; kept between calls by the caller, as the original's static arrays).
	// True when the user picked a color (color is changed then), false on cancel.
	bool ChooseColor(QWidget* owner,unsigned int& color,unsigned int (&customColors)[16]);
}

