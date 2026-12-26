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

// WidgetPaintingTest (CowKit 0.37.4): one widget painted without laying its window out.

#include "cowkit_originals/input/WidgetPainting_qt.h"

#include <QApplication>
#include <QImage>
#include <QObject>
#include <QPainter>
#include <QResizeEvent>
#include <QTest>
#include <QWidget>

#include <algorithm>
#include <memory>
#include <vector>

namespace {
  // Draws itself in one colour, counts its resizes, and can paint itself into an image from its resizeEvent.
  class Painted : public QWidget {
    public:
      Painted(QWidget* parent, QColor colour) : QWidget(parent), colour_(colour) { }

      int resizes = 0;
      bool paint_when_resized = false;
      bool plain_render = false;
      static inline int depth = 0;
      static inline int deepest = 0;

      QImage picture() {
        QImage image(size().expandedTo(QSize(1, 1)), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        deepest = std::max(deepest, ++depth);
        if (plain_render)
          render(&painter, QPoint(), QRegion(), QWidget::DrawChildren | QWidget::IgnoreMask);
        else
          cowkit::originals::paintWidget(this, painter);
        --depth;
        return image;
      }

    protected:
      void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        ++resizes;
        // (once at a time: Qt clears a widget's mark only after its event, so a render from inside sends it again)
        if (paint_when_resized && !painting_) {
          painting_ = true;
          picture();
          painting_ = false;
        }
      }
      void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect().adjusted(1, 1, -1, -1), colour_);
      }

    private:
      QColor colour_;
      bool painting_ = false;
  };
}

class WidgetPaintingTest : public QObject {
  Q_OBJECT

  private slots:
    // the picture is QWidget::render's, for a hidden and a shown tree, children and hidden children alike
    void samePictureAsRender() {
      for (bool shown : { false, true }) {
        QWidget window;
        window.resize(200, 100);
        Painted parent(&window, Qt::red);
        parent.setGeometry(10, 10, 80, 60);
        Painted child(&parent, Qt::green);
        child.setGeometry(20, 20, 30, 30);
        Painted hidden(&parent, Qt::blue);
        hidden.setGeometry(0, 0, 10, 10);
        hidden.hide();
        parent.setMask(QRegion(0, 0, 40, 60));   // (a mask for the mouse does not cut the picture)
        if (shown) {
          window.setAttribute(Qt::WA_DontShowOnScreen);
          window.show();
        }
        QImage ours = parent.picture();
        parent.plain_render = true;
        QImage qts = parent.picture();
        QCOMPARE(ours, qts);
        QCOMPARE(ours.pixelColor(30, 30), QColor(Qt::green));
        QCOMPARE(ours.pixelColor(70, 50), QColor(Qt::red));
        QCOMPARE(ours.pixelColor(5, 5), QColor(Qt::red));
      }
    }

    // a translucent painter: Qt's own way
    void translucentPainter() {
      Painted widget(nullptr, Qt::red);
      widget.resize(20, 20);
      QImage ours(20, 20, QImage::Format_ARGB32_Premultiplied);
      ours.fill(Qt::black);
      QImage qts(ours);
      {
        QPainter painter(&ours);
        painter.setOpacity(0.5);
        cowkit::originals::paintWidget(&widget, painter);
      }
      {
        QPainter painter(&qts);
        painter.setOpacity(0.5);
        widget.render(&painter, QPoint(), QRegion(), QWidget::DrawChildren | QWidget::IgnoreMask);
      }
      QCOMPARE(ours, qts);
      QVERIFY(ours.pixelColor(10, 10).red() < 200);
    }

    // the widget and its own children hear of their waiting size, the rest of the window does not
    void onlyItsOwnEvents() {
      QWidget window;
      Painted first(&window, Qt::red);
      Painted inside(&first, Qt::green);
      Painted other(&window, Qt::blue);
      first.setGeometry(0, 0, 50, 50);
      inside.setGeometry(0, 0, 20, 20);
      other.setGeometry(50, 0, 50, 50);
      first.picture();
      QCOMPARE(first.resizes, 1);
      QCOMPARE(inside.resizes, 1);
      QCOMPARE(other.resizes, 0);
      first.picture();
      QCOMPARE(first.resizes, 1);
      cowkit::originals::sendPendingGeometry(&window);
      QCOMPARE(other.resizes, 1);
      QCOMPARE(first.resizes, 1);
      QVERIFY(!other.testAttribute(Qt::WA_PendingResizeEvent));
    }

    // rows that paint themselves when resized: one after the other, not one inside the other (Vital's
    // modulation matrix). With QWidget::render (the second round) they do go one inside the other.
    void rowsDoNotNest() {
      for (bool plain : { false, true }) {
        QWidget window;
        std::vector<std::unique_ptr<Painted>> rows;
        for (int i = 0; i < 20; ++i) {
          rows.push_back(std::make_unique<Painted>(&window, Qt::red));
          rows.back()->paint_when_resized = true;
          rows.back()->plain_render = plain;
          rows.back()->setGeometry(0, 10 * i, 50, 10);
        }
        Painted::deepest = 0;
        cowkit::originals::sendPendingGeometry(&window);
        for (auto& row : rows)
          QVERIFY(row->resizes >= 1);
        if (plain)
          QVERIFY(Painted::deepest > 5);
        else
          QCOMPARE(Painted::deepest, 1);
      }
    }
};

int runWidgetPaintingTest(int argc, char** argv) {
  WidgetPaintingTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "widget_painting_test.moc"
