/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// backend_common_qt.cpp -- [patched] CowKit 0.37.42.00, requested by Forrest Cowcat (Consed's Motif GUI on Android): what cowkit_x11's
// two Qt window halves share -- backend_qt.cpp (an X top-level window is a QWindow) and
// backend_widget_qt.cpp (it is a QWidget): time, waiting, the clipboard, the screen, keys as X keysyms, cursors.
// Moved here from backend_qt.cpp, unchanged.  Only Qt headers here.
#include "backend_common_qt.h"
#include "../core/backend_draw.h"
#include "../graphics/gfxfeed.h"
#include "graphics_qt.h"

#include <QAbstractEventDispatcher>
#include <QClipboard>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QGuiApplication>
#include <QImage>
#include <QKeyEvent>
#include <QMimeData>
#include <QPixmap>
#include <QScreen>
#include <QString>
#include <QTimer>

#include <cstdio>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>   // MessageBeep
// [patched] qt3b_m1_03 (requested by Forrest Cowcat): winuser.h makes PaintState a macro (for its
// DrawStateA / DrawStateW); backend.h's be::PaintState would turn into DrawStateW below this line
#undef PaintState
#endif

namespace cowx11 {
namespace be {

static QElapsedTimer clock_;

unsigned long timeNow()
{
    return (unsigned long)clock_.elapsed() + 1;   // never CurrentTime (0)
}
// ---- the system clipboard (3b-M4, requested by Forrest Cowcat): QClipboard, text only.
// Our own setClipboardText must not come back as "another program changed it": Qt says so with
// ownsClipboard() / ownsSelection() where the platform knows (Windows, X11), and where it does not
// (the offscreen platform's in-process clipboard), the text we put there last tells.
static bool settingClipboard = false;
static std::string lastSet[2];
static bool haveLastSet[2] = { false, false };

static QClipboard::Mode modeOf(int which)
{
    return which == 1 ? QClipboard::Selection : QClipboard::Clipboard;
}

static void watchClipboard()
{
    QClipboard* cb = QGuiApplication::clipboard();
    if (!cb)
        return;
    QObject::connect(cb, &QClipboard::changed, [](QClipboard::Mode mode) {
        int which = mode == QClipboard::Clipboard ? 0 : mode == QClipboard::Selection ? 1 : -1;
        if (which < 0 || settingClipboard)
            return;
        QClipboard* c = QGuiApplication::clipboard();
        if (which == 0 ? c->ownsClipboard() : c->ownsSelection())
            return;
        std::string now = c->text(mode).toUtf8().toStdString();
        if (haveLastSet[which] && now == lastSet[which])
            return;
        haveLastSet[which] = false;
        Event ev;
        ev.type = Ev::ClipboardChanged;
        ev.top = 0;
        ev.x = which;
        ev.time = timeNow();
        deliver(ev);
    });
}

bool clipboardHasSelection()
{
    QClipboard* cb = QGuiApplication::clipboard();
    return cb && cb->supportsSelection();
}

bool clipboardText(int which, std::string& utf8)
{
    QClipboard* cb = QGuiApplication::clipboard();
    if (!cb)
        return false;
    const QMimeData* md = cb->mimeData(modeOf(which));
    if (!md || !md->hasText())
        return false;
    utf8 = cb->text(modeOf(which)).toUtf8().toStdString();
    return true;
}

void setClipboardText(int which, const std::string& utf8)
{
    QClipboard* cb = QGuiApplication::clipboard();
    if (!cb)
        return;
    settingClipboard = true;
    lastSet[which] = utf8;
    haveLastSet[which] = true;
    cb->setText(QString::fromUtf8(utf8.data(), (qsizetype)utf8.size()), modeOf(which));
    settingClipboard = false;
}

void setClipboardTextAsOther(int which, const std::string& utf8)
{
    setClipboardText(which, utf8);
    haveLastSet[which] = false;
    Event ev;            // what the windowing system would say (Windows: later, and only to the others)
    ev.type = Ev::ClipboardChanged;
    ev.top = 0;
    ev.x = which;
    ev.time = timeNow();
    deliver(ev);
}

void init()
{
    drawInit();   // [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: the application object (and its exit clean-up) and the fonts
    clock_.start();
    watchClipboard();
    cowkit::graphics::setGpuCapable(false);   // [patched] 0.37.35.10; 0.37.35.17: until a window presents with QRhi
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): for XOpenDisplay's XKeysymDB search
std::string programDir()
{
    return QCoreApplication::applicationDirPath().toLocal8Bit().toStdString();
}

void shutdown()
{
    drawShutdown();
}

void screenSize(int& w, int& h, int& mmw, int& mmh)
{
    QScreen* s = QGuiApplication::primaryScreen();
    if (!s)
        return;
    QRect g = s->virtualGeometry();
    w = g.width();
    h = g.height();
    QSizeF mm = s->physicalSize();
    if (mm.width() > 0 && s->geometry().width() > 0) {
        mmw = (int)(mm.width() * w / s->geometry().width());
        mmh = (int)(mm.height() * h / s->geometry().height());
    }
}

void pump(bool wait)
{
    QCoreApplication::sendPostedEvents();
    QCoreApplication::processEvents(wait ? QEventLoop::WaitForMoreEvents : QEventLoop::AllEvents);
}

void wait(int timeoutMs)
{
    if (timeoutMs == 0) {
        pump(false);
        return;
    }
    QCoreApplication::sendPostedEvents();
    // a timer of our own ends the wait if nothing else does first (its event wakes the dispatcher)
    QTimer limit;
    if (timeoutMs > 0) {
        limit.setSingleShot(true);
        limit.start(timeoutMs);
    }
    QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents);
}

void wake()
{
    if (QAbstractEventDispatcher* d = QAbstractEventDispatcher::instance())
        d->wakeUp();
}

void bell(int percent)
{
    (void)percent;
#ifdef _WIN32
    MessageBeep(MB_OK);
#else
    fputc('\a', stderr);
#endif
}

// Qt's key to an X keysym (X11/keysymdef.h values)
unsigned long keysymOf(const QKeyEvent* e)
{
    int k = e->key();
    bool keypad = (e->modifiers() & Qt::KeypadModifier) != 0;
    if (keypad) {
        if (k >= Qt::Key_0 && k <= Qt::Key_9) return 0xffb0 + (unsigned long)(k - Qt::Key_0);   // XK_KP_0
        switch (k) {
        case Qt::Key_Enter: return 0xff8d;      // XK_KP_Enter
        case Qt::Key_Plus: return 0xffab;       // XK_KP_Add
        case Qt::Key_Minus: return 0xffad;      // XK_KP_Subtract
        case Qt::Key_Asterisk: return 0xffaa;   // XK_KP_Multiply
        case Qt::Key_Slash: return 0xffaf;      // XK_KP_Divide
        case Qt::Key_Period: return 0xffae;     // XK_KP_Decimal
        default: break;
        }
    }
    if (k >= Qt::Key_A && k <= Qt::Key_Z)
        return (unsigned long)(k - Qt::Key_A + 'a');
    if (k >= 0x20 && k <= 0x7e)
        return (unsigned long)k;
    if (k >= Qt::Key_F1 && k <= Qt::Key_F12)
        return 0xffbe + (unsigned long)(k - Qt::Key_F1);                                          // XK_F1
    switch (k) {
    case Qt::Key_Return: return 0xff0d;
    case Qt::Key_Enter: return 0xff0d;
    case Qt::Key_Backspace: return 0xff08;
    case Qt::Key_Tab: return 0xff09;
    case Qt::Key_Backtab: return 0xff09;      // Shift+Tab: Tab with Shift (keymap.cpp: ISO_Left_Tab)
    case Qt::Key_Escape: return 0xff1b;
    case Qt::Key_Delete: return 0xffff;
    case Qt::Key_Insert: return 0xff63;
    case Qt::Key_Home: return 0xff50;
    case Qt::Key_End: return 0xff57;
    case Qt::Key_PageUp: return 0xff55;
    case Qt::Key_PageDown: return 0xff56;
    case Qt::Key_Left: return 0xff51;
    case Qt::Key_Up: return 0xff52;
    case Qt::Key_Right: return 0xff53;
    case Qt::Key_Down: return 0xff54;
    case Qt::Key_Shift: return 0xffe1;
    case Qt::Key_Control: return 0xffe3;
    case Qt::Key_Alt: return 0xffe9;
    case Qt::Key_AltGr: return 0xffea;
    case Qt::Key_Meta: return 0xffeb;         // the Windows key: Super_L
    case Qt::Key_CapsLock: return 0xffe5;
    case Qt::Key_NumLock: return 0xff7f;
    case Qt::Key_ScrollLock: return 0xff14;
    case Qt::Key_Menu: return 0xff67;
    case Qt::Key_Print: return 0xff61;
    case Qt::Key_Pause: return 0xff13;
    case Qt::Key_Help: return 0xff6a;
    default: break;
    }
    // a Latin-1 letter or sign beyond ASCII: from the text it typed
    QString t = e->text();
    if (t.size() == 1 && t[0].unicode() >= 0xa0 && t[0].unicode() <= 0xff) {
        ushort c = t[0].unicode();
        if (c >= 0xc0 && c <= 0xde && c != 0xd7)
            c = (ushort)(c + 0x20);   // the small letter's keysym: Shift makes it a capital
        return c;
    }
    return 0;
}

unsigned int modState(Qt::KeyboardModifiers m)
{
    unsigned int s = 0;
    if (m & Qt::ShiftModifier) s |= xShiftMask;
    if (m & Qt::ControlModifier) s |= xControlMask;
    if (m & Qt::AltModifier) s |= xMod1Mask;
    if (m & Qt::MetaModifier) s |= xMod4Mask;
    return s;
}
unsigned int buttonState(Qt::MouseButtons b)
{
    unsigned int s = 0;
    if (b & Qt::LeftButton) s |= xButton1Mask;
    if (b & Qt::MiddleButton) s |= xButton2Mask;
    if (b & Qt::RightButton) s |= xButton3Mask;
    return s;
}

// the offscreen and minimal platforms (tests without a screen) can neither grab nor raise, and
// say so on every call
bool platformGrabs()
{
    static int can = -1;
    if (can < 0) {
        QString p = QGuiApplication::platformName();
        can = (p == QLatin1String("offscreen") || p == QLatin1String("minimal")) ? 0 : 1;
    }
    return can == 1;
}

// [patched] CowKit 0.37.7 (3b-M6): for tests/xpresenttest -- what is really on the screen there
bool grabScreen(int x, int y, int w, int h, uint32_t* out)
{
    if (w <= 0 || h <= 0)
        return false;
    QScreen* s = QGuiApplication::screenAt(QPoint(x, y));
    if (!s)
        s = QGuiApplication::primaryScreen();
    if (!s)
        return false;
    const QRect g = s->geometry();
    QPixmap pm = s->grabWindow(0, x - g.x(), y - g.y(), w, h);
    if (pm.isNull())
        return false;
    const QImage im = pm.toImage().convertToFormat(QImage::Format_RGB32);
    if (im.width() <= 0 || im.height() <= 0)
        return false;
    const double sx = double(im.width()) / w, sy = double(im.height()) / h;
    for (int j = 0; j < h; ++j) {
        const int yy = qMin(im.height() - 1, int((j + 0.5) * sy));
        for (int i = 0; i < w; ++i) {
            const int xx = qMin(im.width() - 1, int((i + 0.5) * sx));
            out[(size_t)j * (size_t)w + (size_t)i] = im.pixel(xx, yy) & 0xffffffu;
        }
    }
    return true;
}

// an X cursor-font glyph (X11/cursorfont.h) as the Qt standard cursor of the same meaning
Qt::CursorShape cursorShapeOf(int glyph)
{
    switch (glyph) {
    case 150: case 26: case 28:                         // watch, clock, coffee_mug
        return Qt::WaitCursor;
    case 152:                                           // xterm
        return Qt::IBeamCursor;
    case 30: case 34: case 36: case 90: case 130:       // cross, crosshair, diamond_cross, plus, tcross
        return Qt::CrossCursor;
    case 58: case 60:                                   // hand1, hand2
        return Qt::PointingHandCursor;
    case 52: case 120:                                  // fleur, sizing
        return Qt::SizeAllCursor;
    case 108: case 70: case 96: case 110: case 112:     // sb_h_double_arrow, left / right side, sb left / right arrow
        return Qt::SizeHorCursor;
    case 116: case 138: case 16: case 106: case 114: case 42:   // sb_v_double_arrow, top / bottom side, sb down / up, double_arrow
        return Qt::SizeVerCursor;
    case 134: case 14:                                  // top_left_corner, bottom_right_corner
        return Qt::SizeFDiagCursor;
    case 136: case 12:                                  // top_right_corner, bottom_left_corner
        return Qt::SizeBDiagCursor;
    case 92:                                            // question_arrow
        return Qt::WhatsThisCursor;
    case 24: case 88:                                   // circle, pirate
        return Qt::ForbiddenCursor;
    default:                                            // arrow, left_ptr, top_left_arrow, X_cursor, the rest
        return Qt::ArrowCursor;
    }
}

// [patched] 0.37.17, requested by Forrest Cowcat: for XServerVendor (core/backend.h)
const char* windowSystemName() { return "Qt 6"; }

}  // namespace be
}  // namespace cowx11
