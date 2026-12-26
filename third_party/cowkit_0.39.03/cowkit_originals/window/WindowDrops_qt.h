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

// CowKit 0.37.30.01 (requested by Forrest Cowcat): from Nestopia Qt 1.540.89 (NstQtWindowDrops, 1.540.83), where it was
// the port's own code. There: files dragged onto the main
// window opened nothing (Windows 10, 1.540.82: the drag showed "+ Copy", the drop did nothing). The picture is a
// QWindowContainer (the renderer's own native window): Qt gives a drag over it to the container, which accepts
// drops and hands them to the embedded window, which does nothing with them; the main window, which the original's
// WS_EX_ACCEPTFILES (and Managers::Files' event filter) is on, never got the drop. This takes the drags where they
// first arrive, at the window's own QWindow, before Qt picks a widget: a drag with files is accepted anywhere over
// the window (as WM_DROPFILES came for all of it), a drop goes to the callback.

#pragma once

#include <functional>
#include <QObject>
#include <QPointer>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QDropEvent;
class QWidget;
QT_END_NAMESPACE

namespace cowkit::originals
{
	class WindowDrops : public QObject
	{
	public:

		// window: the top-level widget whose drops are wanted; dropped: called with each drop that has files
		WindowDrops(QWidget* window,std::function<void(const QDropEvent&)> dropped);
		~WindowDrops() override;

		// the drops that came (the tests)
		unsigned int Count() const { return count; }

	private:

		bool eventFilter(QObject*,QEvent*) override;

		QPointer<QWidget> window;
		std::function<void(const QDropEvent&)> dropped;
		unsigned int count = 0;
	};
}
