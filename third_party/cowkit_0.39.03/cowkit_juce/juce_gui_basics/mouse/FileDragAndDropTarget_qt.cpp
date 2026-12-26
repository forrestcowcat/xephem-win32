/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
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

#include "FileDragAndDropTarget_qt.h"

#include <QDir>
#include <QDropEvent>
#include <QMetaObject>
#include <QMimeData>
#include <QPointer>
#include <QUrl>
#include <QWidget>

namespace cowkit {
namespace juce {

  void FileDragAndDropTarget::fileDragEnter(const QStringList& files, int x, int y) {
    (void)files;
    (void)x;
    (void)y;
  }

  void FileDragAndDropTarget::fileDragMove(const QStringList& files, int x, int y) {
    (void)files;
    (void)x;
    (void)y;
  }

  void FileDragAndDropTarget::fileDragExit(const QStringList& files) {
    (void)files;
  }

  QStringList FileDragAndDropTarget::filesFromMimeData(const QMimeData* mime_data) {
    QStringList files;
    if (mime_data == nullptr || !mime_data->hasUrls())
      return files;
    for (const QUrl& url : mime_data->urls()) {
      if (url.isLocalFile())
        files.append(QDir::toNativeSeparators(url.toLocalFile()));
    }
    return files;
  }

  bool FileDragAndDropTarget::handleFileDragEvent(QWidget* component, QEvent* event) {
    switch (event->type()) {
      case QEvent::DragEnter: {
        QDragEnterEvent* enter = static_cast<QDragEnterEvent*>(event);
        QStringList files = filesFromMimeData(enter->mimeData());
        if (files.isEmpty() || !isInterestedInFileDrag(files)) {
          enter->ignore();
          return false;
        }
        dragging_ = true;
        drag_files_ = files;
        enter->setDropAction(Qt::CopyAction);
        enter->accept();
        // (JUCE: entering and the first move come from the same window event)
        QPoint position = enter->position().toPoint();
        QPointer<QWidget> alive(component);
        fileDragEnter(drag_files_, position.x(), position.y());
        if (alive && dragging_)
          fileDragMove(drag_files_, position.x(), position.y());
        return true;
      }
      case QEvent::DragMove: {
        QDragMoveEvent* move = static_cast<QDragMoveEvent*>(event);
        if (!dragging_) {
          move->ignore();
          return false;
        }
        move->setDropAction(Qt::CopyAction);
        move->accept();
        QPoint position = move->position().toPoint();
        fileDragMove(drag_files_, position.x(), position.y());
        return true;
      }
      case QEvent::DragLeave: {
        if (!dragging_)
          return false;
        dragging_ = false;
        QStringList files = drag_files_;
        drag_files_.clear();
        fileDragExit(files);
        return true;
      }
      case QEvent::Drop: {
        QDropEvent* drop = static_cast<QDropEvent*>(event);
        if (!dragging_) {
          drop->ignore();
          return false;
        }
        dragging_ = false;
        QStringList files = drag_files_;
        drag_files_.clear();
        drop->setDropAction(Qt::CopyAction);
        drop->accept();
        QPoint position = drop->position().toPoint();
        QPointer<QWidget> alive(component);
        fileDragMove(files, position.x(), position.y());
        // (JUCE: the drop is delivered by an asynchronous message, if the component still exists)
        if (alive) {
          QMetaObject::invokeMethod(component, [alive, this, files, position] {
            if (alive)
              filesDropped(files, position.x(), position.y());
          }, Qt::QueuedConnection);
        }
        return true;
      }
      default:
        return false;
    }
  }

} // namespace juce
} // namespace cowkit
