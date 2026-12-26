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

// FileDragAndDropTargetTest (0.24.0): JUCE's file drag-and-drop calls from Qt's drag events.

#include <cowkit_juce/juce_gui_basics/mouse/FileDragAndDropTarget_qt.h>

#include <QApplication>
#include <QDir>
#include <QDropEvent>
#include <QMimeData>
#include <QPointer>
#include <QTest>
#include <QUrl>
#include <QWidget>

namespace {
  // a widget that is a target and logs JUCE's calls
  class Target : public QWidget, public cowkit::juce::FileDragAndDropTarget {
    public:
      QStringList log;
      Target() { setAcceptDrops(true); }

      bool isInterestedInFileDrag(const QStringList& files) override {
        return files.size() == 1 && files[0].endsWith(".wav");
      }
      void fileDragEnter(const QStringList& files, int x, int y) override {
        log << QStringLiteral("enter %1 %2,%3").arg(files.join('|')).arg(x).arg(y);
      }
      void fileDragMove(const QStringList& files, int x, int y) override {
        log << QStringLiteral("move %1 %2,%3").arg(files.join('|')).arg(x).arg(y);
      }
      void fileDragExit(const QStringList& files) override { log << "exit " + files.join('|'); }
      void filesDropped(const QStringList& files, int x, int y) override {
        log << QStringLiteral("dropped %1 %2,%3").arg(files.join('|')).arg(x).arg(y);
      }

    protected:
      bool event(QEvent* e) override {
        if (handleFileDragEvent(this, e))
          return true;
        return QWidget::event(e);
      }
  };

  QString localFile(const QString& name) { return QDir::temp().absoluteFilePath(name); }

  QMimeData* filesMime(const QStringList& names) {
    QMimeData* mime = new QMimeData;
    QList<QUrl> urls;
    for (const QString& name : names)
      urls << QUrl::fromLocalFile(localFile(name));
    mime->setUrls(urls);
    return mime;
  }

  bool send(QWidget* w, QEvent::Type type, QPointF position, QMimeData* mime) {
    if (type == QEvent::DragEnter) {
      QDragEnterEvent e(position, Qt::CopyAction | Qt::MoveAction, mime, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(w, &e);
      return e.isAccepted();
    }
    if (type == QEvent::DragMove) {
      QDragMoveEvent e(position, Qt::CopyAction | Qt::MoveAction, mime, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(w, &e);
      return e.isAccepted();
    }
    if (type == QEvent::Drop) {
      QDropEvent e(position, Qt::CopyAction | Qt::MoveAction, mime, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(w, &e);
      return e.isAccepted() && e.dropAction() == Qt::CopyAction;
    }
    QDragLeaveEvent e;
    QApplication::sendEvent(w, &e);
    return e.isAccepted();
  }
}

class FileDragAndDropTargetTest : public QObject {
  Q_OBJECT

  private slots:
    // the files: local ones only, full paths in the system's form; no local files is no file drag
    void filesFromMimeData() {
      std::unique_ptr<QMimeData> mime(filesMime({ "a.wav", "b.txt" }));
      QList<QUrl> urls = mime->urls();
      urls << QUrl("https://example.com/c.wav");
      mime->setUrls(urls);
      QStringList files = cowkit::juce::FileDragAndDropTarget::filesFromMimeData(mime.get());
      QCOMPARE(files, QStringList({ QDir::toNativeSeparators(localFile("a.wav")),
                                    QDir::toNativeSeparators(localFile("b.txt")) }));
      QMimeData text;
      text.setText("a.wav");
      QVERIFY(cowkit::juce::FileDragAndDropTarget::filesFromMimeData(&text).isEmpty());
      QVERIFY(cowkit::juce::FileDragAndDropTarget::filesFromMimeData(nullptr).isEmpty());
    }

    // interested: enter and the first move together, moves, leaving; at the widget's whole pixels
    void enterMoveExit() {
      Target target;
      std::unique_ptr<QMimeData> mime(filesMime({ "a.wav" }));
      QString file = QDir::toNativeSeparators(localFile("a.wav"));
      QVERIFY(send(&target, QEvent::DragEnter, QPointF(10.4, 20.6), mime.get()));
      QVERIFY(send(&target, QEvent::DragMove, QPointF(12, 22), mime.get()));
      send(&target, QEvent::DragLeave, QPointF(), nullptr);
      QCOMPARE(target.log, QStringList({ "enter " + file + " 10,21", "move " + file + " 10,21",
                                         "move " + file + " 12,22", "exit " + file }));
    }

    // not interested (two files, not a .wav, no local files): not taken, nothing called, no moves after
    void notInterested() {
      Target target;
      std::unique_ptr<QMimeData> two(filesMime({ "a.wav", "b.wav" }));
      std::unique_ptr<QMimeData> text_file(filesMime({ "b.txt" }));
      QMimeData text;
      text.setText("a.wav");
      QVERIFY(!send(&target, QEvent::DragEnter, QPointF(5, 5), two.get()));
      QVERIFY(!send(&target, QEvent::DragMove, QPointF(6, 6), two.get()));
      QVERIFY(!send(&target, QEvent::DragEnter, QPointF(5, 5), text_file.get()));
      QVERIFY(!send(&target, QEvent::DragEnter, QPointF(5, 5), &text));
      QVERIFY(!send(&target, QEvent::Drop, QPointF(5, 5), text_file.get()));
      send(&target, QEvent::DragLeave, QPointF(), nullptr);
      QVERIFY(target.log.isEmpty());
    }

    // the drop: one more move, then filesDropped later (no exit); a deleted widget gets none
    void dropLater() {
      Target target;
      std::unique_ptr<QMimeData> mime(filesMime({ "a.wav" }));
      QString file = QDir::toNativeSeparators(localFile("a.wav"));
      send(&target, QEvent::DragEnter, QPointF(1, 2), mime.get());
      target.log.clear();
      QVERIFY(send(&target, QEvent::Drop, QPointF(30, 40), mime.get()));
      QCOMPARE(target.log, QStringList({ "move " + file + " 30,40" }));
      QCoreApplication::processEvents();
      QCOMPARE(target.log, QStringList({ "move " + file + " 30,40", "dropped " + file + " 30,40" }));
      send(&target, QEvent::DragLeave, QPointF(), nullptr);
      QCOMPARE(target.log.size(), 2);

      Target* doomed = new Target;
      QPointer<Target> alive(doomed);
      send(doomed, QEvent::DragEnter, QPointF(1, 2), mime.get());
      send(doomed, QEvent::Drop, QPointF(3, 4), mime.get());
      delete doomed;
      QCoreApplication::processEvents();
      QVERIFY(alive.isNull());
    }
};

int runFileDragAndDropTargetTest(int argc, char** argv) {
  FileDragAndDropTargetTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "file_drag_and_drop_target_test.moc"
