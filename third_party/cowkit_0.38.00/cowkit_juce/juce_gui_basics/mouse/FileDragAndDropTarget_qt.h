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
#pragma once

// JUCE's FileDragAndDropTarget (0.24.0): a component that takes files dragged onto it from outside the
// program. In JUCE the window finds the component: under the mouse, or the nearest one it is in, that is a
// FileDragAndDropTarget and is interested in the files (asked when the component under the mouse changes,
// not again for the one already chosen), and tells it, at its own (whole pixel) coordinates:
//   - fileDragEnter when it becomes the target, then fileDragMove at once (the same position);
//   - fileDragMove for each move after that;
//   - fileDragExit when the mouse leaves it or the drag leaves the window;
//   - for the drop, one more fileDragMove, then filesDropped later (an asynchronous message; no
//     fileDragExit), if the component still exists.
// The files are full paths in the system's form (backslashes on Windows).
//
// In Qt the window hands the drag events to the widget under the mouse that accepts drops (or one it is
// in), which is what JUCE's search does; this class turns them into JUCE's calls. The widget derives from it
// too, sets acceptDrops and hands its drag events to handleFileDragEvent (from event(), or the four
// drag...Event functions). A drag that carries no local files is no file drag: ignored, as JUCE gives it to
// a TextDragAndDropTarget (which CowKit does not have).

#include <QStringList>
#include <QtGlobal>

QT_FORWARD_DECLARE_CLASS(QEvent)
QT_FORWARD_DECLARE_CLASS(QMimeData)
QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit {
namespace juce {

  class FileDragAndDropTarget {
    public:
      virtual ~FileDragAndDropTarget() = default;

      virtual bool isInterestedInFileDrag(const QStringList& files) = 0;
      virtual void fileDragEnter(const QStringList& files, int x, int y);
      virtual void fileDragMove(const QStringList& files, int x, int y);
      virtual void fileDragExit(const QStringList& files);
      virtual void filesDropped(const QStringList& files, int x, int y) = 0;

      // The widget's drag events (DragEnter, DragMove, DragLeave, Drop): JUCE's calls, as above. Returns true
      // for a drag event it took (accepted, with the copy action, as JUCE's windows answer), false for any
      // other event and for a drag it did not take (ignored, so that Qt offers it to the widgets it is in).
      bool handleFileDragEvent(QWidget* component, QEvent* event);

      // the local files the drag carries, in the system's form (none: not a file drag)
      static QStringList filesFromMimeData(const QMimeData* mime_data);

    private:
      bool dragging_ = false;
      QStringList drag_files_;
  };

} // namespace juce
} // namespace cowkit
