/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * xwidgettest_qt.cpp -- CowKit 0.37.42.00, requested by Forrest Cowcat: the Qt half of xwidgettest.c (X's and Qt's headers do not meet).
 */
#include <QApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMouseEvent>
#include <QPointer>
#include <QWheelEvent>
#include <QWidget>

static QMdiArea* area = nullptr;
static QMdiSubWindow* frame = nullptr;
static QPointer<QWidget> window;

static QList<QWidget*> tops()
{
    QList<QWidget*> a;
    for (QWidget* w : QApplication::allWidgets())
        if (w->objectName() == QLatin1String("cowkitX11Top"))
            a.append(w);
    return a;
}

static void mouse(QWidget* w, QEvent::Type t, QPoint at, Qt::MouseButtons held)
{
    QMouseEvent e(t, QPointF(at), QPointF(w->mapToGlobal(at)), Qt::LeftButton, held, Qt::NoModifier);
    QApplication::sendEvent(w, &e);
}

extern "C" {

int widgetsFind(void) { return int(tops().size()); }

void widgetsIntoFrame(void)
{
    window = tops().first();
    const QSize size = window->size();
    area = new QMdiArea;
    area->resize(900, 700);
    area->show();
    frame = area->addSubWindow(window);
    frame->show();
    window->show();
    frame->resize(size + (frame->size() - window->size()));
    frame->move(60, 70);
    QApplication::processEvents();
}

void widgetsFramePlace(int* x, int* y)
{
    const QPoint p = window->mapToGlobal(QPoint(0, 0));
    *x = p.x();
    *y = p.y();
}

void widgetsMoveFrame(int dx, int dy)
{
    frame->move(frame->pos() + QPoint(dx, dy));
    QApplication::processEvents();
}

void widgetsDoubleClick(int x, int y)
{
    const QPoint at(x, y);
    mouse(window, QEvent::MouseButtonPress, at, Qt::LeftButton);
    mouse(window, QEvent::MouseButtonRelease, at, Qt::NoButton);
    mouse(window, QEvent::MouseButtonDblClick, at, Qt::LeftButton);
    mouse(window, QEvent::MouseButtonRelease, at, Qt::NoButton);
}

int widgetsKeyboard(void) { return !window->inputMethodQuery(Qt::ImReadOnly).toBool(); }

void widgetsClickOutside(void)
{
    const QPoint at(850, 650);
    mouse(area->viewport(), QEvent::MouseButtonPress, at, Qt::LeftButton);
    mouse(area->viewport(), QEvent::MouseButtonRelease, at, Qt::NoButton);
}

void widgetsWheel(int steps)
{
    const QPointF at(20, 20);
    QWheelEvent e(at, QPointF(window->mapToGlobal(QPoint(20, 20))), QPoint(), QPoint(0, 120 * steps), Qt::NoButton,
                  Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(window, &e);
}

void widgetsType(const char* utf8, int backspaces)
{
    QInputMethodEvent e;
    e.setCommitString(QString::fromUtf8(utf8), -backspaces, backspaces);
    QApplication::sendEvent(window, &e);
}

void widgetsKeyTab(void)
{
    QKeyEvent press(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier, QStringLiteral("\t"));
    QApplication::sendEvent(window, &press);
    QKeyEvent release(QEvent::KeyRelease, Qt::Key_Tab, Qt::NoModifier, QStringLiteral("\t"));
    QApplication::sendEvent(window, &release);
}

}  // extern "C"
