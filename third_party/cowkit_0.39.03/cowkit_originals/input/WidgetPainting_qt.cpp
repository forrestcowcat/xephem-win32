/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts. Written for his Qt port of Vital
 * (1.0.6.88); no Vital or JUCE code is used.
 * Needs Qt 6 Widgets (and Qt's private QWidgetPrivate, Qt6::WidgetsPrivate).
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

#include "WidgetPainting_qt.h"

#include <QCoreApplication>
#include <QMoveEvent>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>

#include <private/qwidget_p.h>

namespace cowkit::originals {

  void sendPendingGeometry(QWidget* widget) {
    if (widget == nullptr)
      return;
    QPointer<QWidget> safe_widget(widget);

    // (unmarked first: a handler that moves the widget again marks it again)
    if (widget->testAttribute(Qt::WA_PendingMoveEvent)) {
      widget->setAttribute(Qt::WA_PendingMoveEvent, false);
      QMoveEvent move(widget->pos(), widget->pos());
      QCoreApplication::sendEvent(widget, &move);
      if (safe_widget.isNull())
        return;
    }
    if (widget->testAttribute(Qt::WA_PendingResizeEvent)) {
      widget->setAttribute(Qt::WA_PendingResizeEvent, false);
      QResizeEvent resize(widget->size(), QSize());
      QCoreApplication::sendEvent(widget, &resize);
      if (safe_widget.isNull())
        return;
    }

    // (the size is asked each time: a handler may add or remove children)
    for (qsizetype i = 0; i < widget->children().size(); ++i) {
      QObject* child = widget->children().at(i);
      if (!child->isWidgetType())
        continue;
      QWidget* child_widget = static_cast<QWidget*>(child);
      if (!child_widget->isWindow())
        sendPendingGeometry(child_widget);
      if (safe_widget.isNull())
        return;
    }
  }

  void paintWidget(QWidget* widget, QPainter& painter, QWidget::RenderFlags flags) {
    if (widget == nullptr)
      return;
    flags |= QWidget::IgnoreMask;
    if (painter.opacity() < 1.0) {
      widget->render(&painter, QPoint(), QRegion(), flags);
      return;
    }

    sendPendingGeometry(widget);
    if (widget->rect().isEmpty())
      return;

    // Qt skips the layout for a render from inside a render (the outer one did it); this says so.
    QWidgetPrivate* widget_private = QWidgetPrivate::get(widget);
    widget_private->createExtra();
    const auto was_in_render = widget_private->extra->inRenderWithPainter;
    widget_private->extra->inRenderWithPainter = true;
    widget->render(&painter, QPoint(), QRegion(widget->rect()), flags);
    widget_private->extra->inRenderWithPainter = was_in_render;
  }

} // namespace cowkit::originals
