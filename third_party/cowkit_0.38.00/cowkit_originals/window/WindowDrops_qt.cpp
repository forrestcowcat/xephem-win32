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

// CowKit 0.37.30.01: see WindowDrops_qt.h.

#include <QCoreApplication>
#include <QDropEvent>
#include <QMimeData>
#include <QWidget>
#include <QWindow>
#include "cowkit_originals/window/WindowDrops_qt.h"

namespace cowkit::originals
{
	WindowDrops::WindowDrops(QWidget* const w,std::function<void(const QDropEvent&)> d)
	: window(w), dropped(std::move(d))
	{
		if (QCoreApplication* const app = QCoreApplication::instance())
			app->installEventFilter( this );
	}

	WindowDrops::~WindowDrops()
	{
		if (QCoreApplication* const app = QCoreApplication::instance())
			app->removeEventFilter( this );
	}

	bool WindowDrops::eventFilter(QObject* const object,QEvent* const event)
	{
		switch (event->type())
		{
			case QEvent::DragEnter:
			case QEvent::DragMove:
			case QEvent::Drop:
				break;

			default:
				return false; // (every other event: nothing to do)
		}

		// only the window's own QWindow (where a drag first arrives), made again when the window is (full screen)
		if (!window || object != window->windowHandle())
			return false;

		QDropEvent& drop = *static_cast<QDropEvent*>(event);

		if (!drop.mimeData() || !drop.mimeData()->hasUrls())
			return false;

		drop.acceptProposedAction();

		if (event->type() == QEvent::Drop)
		{
			++count;

			if (dropped)
				dropped( drop );
		}

		return true;
	}
}
