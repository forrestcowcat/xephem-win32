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
// 1.540.93 (NstQtDialogUnits, 1.540.07), where it was the port's own code: what the original's Win32 had and Qt has not. The notes
// below are that file's; "the original" is Nestopia 1.40.

// Qt port: NEW FILE (1.540.07), no original counterpart. Windows' dialog manager laid out the
// original's DIALOGEX templates in dialog units (DLU); Qt has no such thing, so this does the
// same job for the .ui files tools/rc2ui.py made from language.rc.
//
// requested by Forrest Cowcat: the program font follows the system font. The base units come
// from the font the dialog really uses (the system UI font, or the system fixed font for the
// one Fixedsys dialog), measured the way Windows measures them (GdiGetCharDimensions):
//   cx = average width of "A".."Z" "a".."z", cy = font height,
//   x px = MulDiv(x dlu, cx, 4), y px = MulDiv(y dlu, cy, 8).
// So when the system font gets bigger, every dialog grows with it and text is not clipped.

#pragma once

#include <QFont>
#include <QRect>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QDialog;
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals
{
	namespace DialogUnits
	{
		struct Base
		{
			int cx;   // pixels per 4 horizontal dialog units
			int cy;   // pixels per 8 vertical dialog units
		};

		// Windows' MulDiv: a * b / c, rounded half away from zero
		int MulDiv(int a,int b,int c);

		// The font a dialog uses: the system font, at the size the original template asked
		// for relative to the usual 8 pt (the launcher was 10 pt), or the system fixed font.
		QFont DialogFont(const QDialog& dialog);

		Base Measure(const QFont& font);

		// DLU rectangle -> pixel rectangle, in the dialog's coordinates
		QRect Map(const QRect& dlu,Base base);

		// Width in pixels a caption control needs to show its text on one line with the
		// current style (labels that were one line in the original, buttons, check boxes,
		// radio buttons); 0 for anything else.
		int NeededWidth(const QWidget& widget);

		// Lays out a dialog created from one of the rc2ui .ui files: font, window flags,
		// size and every control's geometry, plus the edit styles Qt has no property for
		// (ES_NUMBER, ES_UPPERCASE). Call once, after setupUi() and before showing.
		//
		// The system font's letters don't have the same proportions as the old 8 pt
		// MS Shell Dlg, so a caption the original sized to the pixel can come out a few
		// pixels too wide. Such a control is widened just enough, into free space only
		// (never over another control, never out of its parent); anything that still
		// doesn't fit is left as it is (Nestopia's nst_uipreview reports it).
		//
		// The .ui files are rc2ui's: the controls carry their DIALOGEX rectangle as the dynamic property
		// "nstDlu" (and "nstFontKind", "nstFontPointSize", "nstNumber", "nstUpperCase", "nstSysMenu" ...);
		// the names are the ones Nestopia's rc2ui.py writes, kept so its 41 .ui files need no change.
		void Apply(QDialog& dialog);
	}
}

