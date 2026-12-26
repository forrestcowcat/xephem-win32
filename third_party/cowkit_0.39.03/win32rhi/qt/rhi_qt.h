// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#pragma once
#include "../win32rhi.h"
#include <QImage>
#include <QRegion>
#include <QWindow>
#include <QWidget>
#include <memory>

namespace win32rhi::qt {
// GUI thread only. The host starts one Win32RHI device before creating views,
// and destroys all views before stop(). With no device, use QBackingStore.
class Window final : public QWindow {
public:
    explicit Window(QWindow* parent=nullptr);
    ~Window() override;
    // Implicitly shared snapshot. Dirty rectangles are in source image pixels.
    // A null image clears the window. Empty destination stretches to fit.
    void setFrame(const QImage& image);
    void setFrame(const QImage& image, const QRegion& dirty);
    void setFill(QRgb rgb);
    void setDestination(QSize logicalPixels);
    bool usingRhi() const;
    QString lastError() const;
    void retry();
    // 0.37.35.55.06 (requested by Forrest Cowcat): true: a new frame (setFrame) is shown right away, not at the
    // window's next update request (requestUpdate waits for Qt's next tick, so a frame that arrives just after
    // one waits most of a refresh, and some refreshes get two frames, some none).  Fill, size and screen changes
    // still go through the update request.  false (the default, as before).
    void setPresentAtOnce(bool atOnce);
    bool presentAtOnce() const;
protected:
    bool event(QEvent* e) override;
    void exposeEvent(QExposeEvent*) override;
    void resizeEvent(QResizeEvent*) override;
private:
    struct State;
    std::unique_ptr<State> d;
    void submit(const QImage&,const QRegion*);
    void releaseSurface();
    void schedule();
    void render();
};

// This widget owns a native QWindow container. Place overlays inside the QImage.
class Widget final : public QWidget {
public:
    explicit Widget(QWidget* parent=nullptr);
    Window* view() const { return window_; }
    void setFrame(const QImage& image) { window_->setFrame(image); }
    void setFrame(const QImage& image,const QRegion& dirty) { window_->setFrame(image,dirty); }
private:
    Window* window_;
};
}
