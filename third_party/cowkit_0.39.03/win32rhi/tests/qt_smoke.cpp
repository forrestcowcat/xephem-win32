// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#include "qt/rhi_qt.h"
#include <QApplication>
#include <QPainter>
#include <QEventLoop>
#include <QTimer>
#include <cstdio>
#include <windows.h>
namespace {
using namespace win32rhi;
void settle() {
    QEventLoop loop;
    QTimer::singleShot(300,&loop,&QEventLoop::quit);
    loop.exec();
}
bool check(qt::Window& view,int x,int y,QRgb expected,bool gpu) {
    if (!view.isExposed() || view.usingRhi()!=gpu || !view.lastError().isEmpty()) {
        std::fprintf(stderr,"exposed=%d GPU=%d error=%s\n",int(view.isExposed()),int(view.usingRhi()),
            qPrintable(view.lastError()));
        return false;
    }
    const auto scale=view.devicePixelRatio();
    POINT p{qRound(x*scale),qRound(y*scale)};
    if (!ClientToScreen(reinterpret_cast<HWND>(view.winId()),&p)) return false;
    const HDC screen=GetDC(nullptr);
    if (!screen) return false;
    const COLORREF c=GetPixel(screen,p.x,p.y);
    ReleaseDC(nullptr,screen);
    if (c==CLR_INVALID) return false;
    const QRgb got=qRgb(GetRValue(c),GetGValue(c),GetBValue(c));
    if (got==expected) return true;
    std::fprintf(stderr,"pixel (%d,%d) expected %08x got %08x\n",x,y,unsigned(expected),unsigned(got));
    return false;
}
bool run(bool gpu) {
    qt::Widget panel;
    panel.setWindowFlags(Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint);
    panel.setGeometry(50,70,200,140);
    qt::Window plain;
    plain.setFlags(Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint);
    plain.setGeometry(290,70,200,140);
    const auto blue=qRgb(29,123,201), red=qRgb(227,66,25), fill=qRgb(65,119,18);
    QImage image(4,2,QImage::Format_RGB32);
    image.fill(blue);
    {
        QPainter p(&image);
        p.fillRect(2,0,2,2,QColor::fromRgb(red));
    }
    auto& child=*panel.view();
    child.setDestination({160,100});
    child.setFill(fill);
    panel.setFrame(image);
    plain.setFrame(image);
    panel.show();
    plain.show();
    settle();
    if (!check(child,20,25,blue,gpu) || !check(child,140,25,red,gpu) ||
        !check(child,180,110,fill,gpu) || !check(plain,30,30,blue,gpu)) return false;
    image.setPixel(0,0,red);
    panel.setFrame(image,QRegion(0,0,1,1));
    settle();
    if (!check(child,20,25,red,gpu) || !check(child,60,25,blue,gpu) ||
        !check(plain,30,30,blue,gpu)) return false;
    panel.resize(220,155);
    plain.hide();
    plain.destroy();
    plain.show();
    settle();
    return check(child,210,130,fill,gpu) && check(plain,30,30,blue,gpu);
}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    using namespace win32rhi;
    if (argc!=2) return 2;
    const std::string name=argv[1];
    const bool gpu=name!="cpu";
    std::string why;
    std::printf("Qt %s / %s\n",qVersion(),name.c_str());
    if (gpu && !start(apiOfKey(name),false,why)) {std::puts(why.c_str());return 1;}
    if (gpu) std::puts(info());
    const bool passed=key(started())==(gpu?name:std::string()) && run(gpu);
    if (gpu) stop();
    std::printf("Qt adapter %s %s\n",name.c_str(),passed?"PASS":"FAIL");
    return passed?0:1;
}
