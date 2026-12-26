/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
#include "../core/drawing.h"
#include <QApplication>
#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QRegion>
namespace yours::platform {
static std::unique_ptr<QApplication> owned;
void shutdown() {
    if (owned) {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        owned.reset();
    }
}
void boot() {
    if (QCoreApplication::instance())
        return;
#ifdef YOURS_DESKTOP
    extern void prepareDesktop();
    prepareDesktop();
#endif
    static int argc = 1;
    static char name[] = "YOURS";
    static char *argv[] = {name, nullptr};
    owned = std::make_unique<QApplication>(argc, argv);
    owned->setQuitOnLastWindowClosed(false);
#ifdef YOURS_DESKTOP
    extern void attachDesktop();
    attachDesktop();
#endif
}
static QColor rgb(COLORREF c) { return QColor(c & 255, (c >> 8) & 255, (c >> 16) & 255); }
static QImage view(Bitmap &b) {
    return QImage(reinterpret_cast<uchar *>(b.pixels.data()), b.w, b.h, b.w * 4, QImage::Format_RGB32);
}
static QFont face(const LOGFONTW &f) {
    boot();
    QFont font;
    if (f.lfFaceName[0])
        font.setFamily(QString::fromWCharArray(f.lfFaceName));
    font.setPixelSize(f.lfHeight ? std::abs(f.lfHeight) : 13);
    font.setBold(f.lfWeight >= FW_BOLD);
    font.setUnderline(f.lfUnderline);
    font.setItalic(f.lfItalic);
    font.setStrikeOut(f.lfStrikeOut);
    if (f.lfQuality == NONANTIALIASED_QUALITY)
        font.setStyleStrategy(QFont::NoAntialias);
    return font;
}
bool metrics(const LOGFONTW &f, const std::wstring &s, SIZE *sz, TEXTMETRICW *m) {
    QFontMetrics fm(face(f));
    if (sz)
        *sz = {fm.horizontalAdvance(QString::fromStdWString(s)), fm.height()};
    if (m) {
        *m = {};
        m->tmAscent = fm.ascent();
        m->tmDescent = fm.descent();
        m->tmHeight = fm.height();
        m->tmAveCharWidth = fm.averageCharWidth();
        m->tmMaxCharWidth = fm.maxWidth();
        m->tmWeight = f.lfWeight;
        m->tmItalic = f.lfItalic;
        m->tmUnderlined = f.lfUnderline;
        m->tmStruckOut = f.lfStrikeOut;
        m->tmCharSet = f.lfCharSet;
    }
    return true;
}
HANDLE font(const void *data, DWORD len, DWORD *count) {
    boot();
    int n = QFontDatabase::addApplicationFontFromData(QByteArray(static_cast<const char *>(data), len));
    *count = n < 0 ? 0 : DWORD(QFontDatabase::applicationFontFamilies(n).size());
    return HANDLE(intptr_t(n + 1));
}
bool removeFont(HANDLE f) { return f && QFontDatabase::removeApplicationFont(int(intptr_t(f) - 1)); }
static QRect box(RECT r) { return {r.left, r.top, r.right - r.left, r.bottom - r.top}; }
bool draw(const Draw &d, Command &cmd) {
    auto &b = *d.image;
    auto im = view(b);
    QRegion clip(im.rect());
    auto apply = [&](const Clip &c) {
        QRegion piece(box(c.box));
        if (c.rx > 0 && c.ry > 0) {
            QPainterPath path;
            path.addRoundedRect(box(c.box), c.rx / 2., c.ry / 2.);
            piece = QRegion(path.toFillPolygon().toPolygon());
        }
        if (c.exclude)
            clip -= piece;
        else
            clip &= piece;
    };
    for (auto &a : d.bounds)
        apply(a);
    for (auto &a : d.clip)
        apply(a);
    auto r = cmd.r;
    QPoint at(r.left, r.top), org(d.origin.x, d.origin.y);
    if (cmd.op == Op::Read || cmd.op == Op::Pixel) {
        auto p = at + org;
        if (!clip.contains(p))
            return false;
        auto &v = b.pixels[size_t(b.bottom ? b.h - 1 - p.y() : p.y()) * b.w + p.x()];
        if (cmd.op == Op::Read)
            cmd.color = RGB(v >> 16, v >> 8, v);
        else
            v = rgb(cmd.color).rgb() & 0xffffff;
        return true;
    }
    QImage src;
    if (cmd.op == Op::Copy) {
        if (!cmd.src || empty(r))
            return false;
        src = view(*cmd.src);
        if (cmd.src->bottom)
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
            src = src.flipped(Qt::Vertical);
#else
            src = src.mirrored(false, true);
#endif
        QRect rect(cmd.dx, cmd.dy, r.right - r.left, r.bottom - r.top);
        if (!src.rect().contains(rect))
            return false;
        src = src.copy(rect);
    }
    QPainter p(&im);
    if (!p.isActive())
        return false;
    if (b.bottom) {
        p.translate(0, b.h);
        p.scale(1, -1);
    }
    p.setClipRegion(clip);
    p.translate(org);
    p.setPen(d.pen ? QPen(rgb(d.ink), d.width, Qt::SolidLine, Qt::FlatCap) : QPen(Qt::NoPen));
    p.setBrush(d.brush ? QBrush(rgb(d.fill)) : QBrush(Qt::NoBrush));
    if (d.rop == R2_XORPEN && cmd.op != Op::Text && cmd.op != Op::Copy)
        p.setCompositionMode(QPainter::RasterOp_SourceXorDestination);
    auto q = box(r);
    switch (cmd.op) {
    case Op::Fill:
        p.fillRect(q, rgb(cmd.color));
        break;
    case Op::Frame:
        p.setPen(rgb(cmd.color));
        p.setBrush(Qt::NoBrush);
        p.drawRect(q.adjusted(0, 0, -1, -1));
        break;
    case Op::Copy:
        p.drawImage(at, src);
        break;
    case Op::Line:
        p.drawLine(at, {r.right, r.bottom});
        break;
    case Op::Box:
        p.drawRect(q.adjusted(0, 0, -1, -1));
        break;
    case Op::Round:
        p.drawRoundedRect(q.adjusted(0, 0, -1, -1), cmd.dx / 2., cmd.dy / 2.);
        break;
    case Op::Oval:
        p.drawEllipse(q.adjusted(0, 0, -1, -1));
        break;
    case Op::Text: {
        p.setFont(face(d.font));
        QFontMetrics fm(p.font());
        auto text = QString::fromStdWString(cmd.text);
        int width = fm.horizontalAdvance(text);
        if ((d.align & 6) == TA_CENTER)
            at.rx() -= width / 2;
        else if (d.align & TA_RIGHT)
            at.rx() -= width;
        if ((d.align & 24) == TA_BASELINE)
            at.ry() -= fm.ascent();
        else if (d.align & TA_BOTTOM)
            at.ry() -= fm.height();
        if (d.mode == OPAQUE)
            p.fillRect(QRect(at, QSize(width, fm.height())), rgb(d.bg));
        p.setPen(rgb(d.text));
        p.drawText(at + QPoint(0, fm.ascent()), text);
        break;
    }
    default:
        return false;
    }
    return true;
}
} // namespace yours::platform
