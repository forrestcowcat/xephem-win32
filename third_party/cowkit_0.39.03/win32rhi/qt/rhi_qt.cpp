// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#include "rhi_qt.h"
#include <QBackingStore>
#include <QEvent>
#include <QScreen>
#include <QPainter>
#include <QPlatformSurfaceEvent>
#include <QVBoxLayout>
#include <climits>
#include <vector>

namespace win32rhi::qt {
struct Window::State {
    std::unique_ptr<Presenter> presenter;
    std::unique_ptr<QBackingStore> store;
    WId id{};
    QImage image;
    QRegion pending;
    QSize destination;
    QRgb fill=qRgb(0,0,0);
    QString error;
    bool full=true, fallback=false, ready=false, drawing=false, gpu=false;
    bool atOnce=false;   // 0.37.35.55.06: setPresentAtOnce
};

Window::Window(QWindow* parent):QWindow(parent),d(new State) {
    setSurfaceType(QSurface::RasterSurface);
    connect(this,&QWindow::screenChanged,this,[this] { d->full=true; schedule(); });
}
Window::~Window() { releaseSurface(); }
bool Window::usingRhi() const { return d->gpu; }
QString Window::lastError() const { return d->error; }
void Window::releaseSurface() {
    d->presenter.reset();
    d->store.reset();
    d->id=WId{};
    d->full=true;
    d->fallback=d->gpu=false;
}
void Window::retry() {
    releaseSurface();
    d->error.clear();
    schedule();
}
void Window::schedule() {
    if (d->ready && isExposed()) requestUpdate();
}
void Window::setFrame(const QImage& img) { submit(img,nullptr); }
void Window::setFrame(const QImage& img,const QRegion& dirty) { submit(img,&dirty); }
void Window::submit(const QImage& img,const QRegion* dirty) {
    if (!dirty || img.isNull() || img.size()!=d->image.size() ||
        img.format()!=d->image.format()) d->full=true;
    d->image=img;
    if (!d->full) {
        d->pending |= dirty->intersected(img.rect());
        if (d->pending.rectCount()>256) d->full=true;
    }
    if (d->full) d->pending=QRegion();
    if (d->atOnce && d->ready && isExposed()) render();   // 0.37.35.55.06: setPresentAtOnce
    else schedule();
}
void Window::setPresentAtOnce(bool atOnce) { d->atOnce=atOnce; }
bool Window::presentAtOnce() const { return d->atOnce; }
void Window::setFill(QRgb rgb) {
    rgb |= 0xff000000u;
    if (rgb==d->fill) return;
    d->fill=rgb;
    if (d->image.hasAlphaChannel() || d->image.isNull()) d->full=true;
    schedule();
}
void Window::setDestination(QSize size) {
    d->destination=size;
    schedule();
}
bool Window::event(QEvent* e) {
    if (e->type()==QEvent::PlatformSurface) {
        auto* surface=static_cast<QPlatformSurfaceEvent*>(e);
        if (surface->surfaceEventType()==QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
            d->ready=false;
            releaseSurface();
        } else {
            d->ready=true;
            d->full=true;
        }
    } else if (e->type()==QEvent::UpdateRequest) {
        render();
        return true;
    } else if (e->type()==QEvent::WinIdChange) {
        releaseSurface();
        schedule();
    }
#if QT_VERSION >= QT_VERSION_CHECK(6,6,0)
    else if (e->type()==QEvent::DevicePixelRatioChange) {
        d->full=true;
        schedule();
    }
#endif
    return QWindow::event(e);
}
void Window::exposeEvent(QExposeEvent*) {
    if (isExposed()) { d->full=true; schedule(); }
}
void Window::resizeEvent(QResizeEvent*) {
    d->full=true;
    schedule();
}

// RGB32 snapshots retain the original stride and storage. Composite real alpha
// explicitly because the common Presenter contract ignores the high byte.
static QImage opaque(const QImage& input,QRgb fill) {
    if (input.isNull()) {
        QImage blank(1,1,QImage::Format_RGB32);
        blank.fill(fill);
        return blank;
    }
    if (!input.hasAlphaChannel()) return input.convertToFormat(QImage::Format_RGB32);
    QImage flat(input.size(),QImage::Format_RGB32);
    if (flat.isNull()) return {};
    flat.fill(fill);
    QPainter painter(&flat);
    painter.drawImage(flat.rect(),input,input.rect());
    painter.end();
    return flat;
}
void Window::render() {
    if (!d->ready || !isExposed() || size().isEmpty() || d->drawing) return;
    d->drawing=true;
    struct Unlock { bool& flag; ~Unlock(){flag=false;} } unlock{d->drawing};
    const WId id=winId();
    if (!id) return;
    if (id!=d->id) { releaseSurface(); d->id=id; }
    const auto target=d->destination.isEmpty()?size():d->destination;
    const auto ratio=devicePixelRatio();
    const double dw=target.width()*ratio,dh=target.height()*ratio;
    if (dw>INT_MAX || dh>INT_MAX) {d->error=QStringLiteral("Destination too large");return;}
    const QImage image=opaque(d->image,d->fill);
    if (image.isNull() || image.bytesPerLine()%4 || image.bytesPerLine()/4>INT_MAX) {
        d->error=QStringLiteral("Invalid RGB32 storage");
        d->full=true;
        return;
    }
    if (!d->fallback && !d->presenter && started()!=Api::None) {
        std::string reason;
        d->store.reset();
        d->presenter.reset(createPresenter(reinterpret_cast<void*>(id),reason));
        d->full=true;
        if (!d->presenter) {
            d->error=QString::fromStdString(reason);
            d->fallback=true;
        }
    }
    if (d->presenter) {
        std::vector<Rect> rects;
        if (!d->full) {
            for (const QRect& r:d->pending) rects.push_back({r.x(),r.y(),r.width(),r.height()});
        }
        const Image frame{reinterpret_cast<const uint32_t*>(image.constBits()),
            image.width(),image.height(),static_cast<int>(image.bytesPerLine()/4)};
        const Result result=d->presenter->present(frame,qMax(1,qRound(dw)),qMax(1,qRound(dh)),
            rects.empty()?nullptr:rects.data(),d->full?-1:static_cast<int>(rects.size()),d->fill&0xffffffu);
        if (result==Result::Ok) {
            d->full=false; d->pending=QRegion(); d->gpu=true;
            d->error.clear();
            return;
        }
        d->error=result==Result::DeviceLost ? QStringLiteral("Win32RHI device lost") :
                                               QStringLiteral("Win32RHI present failed");
        d->presenter.reset();
        d->fallback=true;
    }
    // Keep the last frame visible on failure without stopping other views.
    d->gpu=false; d->full=true;
    if (!d->store) d->store.reset(new QBackingStore(this));
    auto& store=*d->store;
    store.resize(size());
    const QRegion area(QRect(QPoint(),size()));
    store.beginPaint(area);
    {
        QPainter painter(store.paintDevice());
        painter.fillRect(QRect(QPoint(),size()),QColor::fromRgb(d->fill));
        painter.setRenderHint(QPainter::SmoothPixmapTransform,false);
        painter.drawImage(QRect(QPoint(),target),image,image.rect());
    }
    store.endPaint();
    store.flush(area);
}

Widget::Widget(QWidget* parent):QWidget(parent),window_(new Window) {
    auto* container=QWidget::createWindowContainer(window_,this);
    auto* layout=new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);
    layout->addWidget(container);
}
}
