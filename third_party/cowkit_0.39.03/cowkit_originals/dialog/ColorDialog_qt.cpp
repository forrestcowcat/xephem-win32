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

#include <QColorDialog>
#include <QWidget>
#include "ColorDialog_qt.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
// 1.540.39: <commdlg.h> makes ChooseColor a macro (ChooseColorW), which renamed the function below; the
// Win32 call is written ::ChooseColorW, so the macro goes (the Windows link error in 1.540.37)
#undef ChooseColor
#endif

namespace cowkit::originals
{
#ifdef _WIN32

	bool ChooseColor(QWidget* const owner,unsigned int& color,unsigned int (&customColors)[16])
	{
		static_assert( sizeof(COLORREF) == sizeof(unsigned int), "COLORREF is 32-bit" );

		CHOOSECOLORW cc = {};

		cc.lStructSize  = sizeof(cc);
		cc.hwndOwner    = owner ? reinterpret_cast<HWND>(owner->window()->winId()) : NULL;
		cc.lpCustColors = reinterpret_cast<COLORREF*>(customColors);
		cc.rgbResult    = color;
		cc.Flags        = CC_FULLOPEN|CC_RGBINIT;

		if (::ChooseColorW( &cc ))
		{
			color = cc.rgbResult;
			return true;
		}

		return false;
	}

#else

	namespace
	{
		QColor FromColorRef(const unsigned int c)
		{
			return QColor( int(c & 0xFF), int(c >> 8 & 0xFF), int(c >> 16 & 0xFF) );
		}

		unsigned int ToColorRef(const QColor& c)
		{
			return unsigned(c.red()) | unsigned(c.green()) << 8 | unsigned(c.blue()) << 16;
		}
	}

	bool ChooseColor(QWidget* const owner,unsigned int& color,unsigned int (&customColors)[16])
	{
		// the caller's custom colors in and out, as lpCustColors did
		const int count = (QColorDialog::customCount() < 16 ? QColorDialog::customCount() : 16);

		for (int i=0; i < count; ++i)
			QColorDialog::setCustomColor( i, FromColorRef(customColors[i]) );

		const QColor picked( QColorDialog::getColor( FromColorRef(color), owner ) );

		for (int i=0; i < count; ++i)
			customColors[i] = ToColorRef( QColorDialog::customColor(i) );

		if (!picked.isValid())
			return false;

		color = ToColorRef( picked );
		return true;
	}

#endif
}
