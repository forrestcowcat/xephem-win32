// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// Real Qt event delivery with a test Presenter. Never linked into the adapter.
#include "qt/rhi_qt.h"
#include <QApplication>
#include <QScreen>
#include <QPixmap>
#include <QEventLoop>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::abort(); } } while(false)
namespace {
int alive=0,calls=0,w=0,h=0,count=0,stride=0;
uint32_t first=0,fill=0;
const void* address=nullptr;
QRegion damage;
bool reject=false;
win32rhi::Result result=win32rhi::Result::Ok;
struct Probe final:win32rhi::Presenter {
    Probe(){++alive;}
    ~Probe() override {--alive;}
    win32rhi::Result present(const win32rhi::Image& img,int x,int y,const win32rhi::Rect* r,int n,uint32_t color) override {
        ++calls; w=x;h=y;count=n;stride=img.stride;fill=color;
        address=img.pixels; first=img.pixels[0]&0xffffffu;
        damage=QRegion();
        for (int i=0;i<n;++i) damage|=QRect(r[i].x,r[i].y,r[i].w,r[i].h);
        return result;
    }
};
void pump(){
    QEventLoop loop;
    QTimer::singleShot(100,&loop,&QEventLoop::quit);
    loop.exec();
}
}
namespace win32rhi {
Api started(){return Api::D3D11;}
Presenter* createPresenter(void* id,std::string& why) {
    CHECK(id);
    if (reject) { why="mock unavailable"; return nullptr; }
    return new Probe;
}
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    using namespace win32rhi;
    uint32_t data[]={0xff1d7bc9u,0xffabcdefu,0,0,0,0,0,0};
    QImage img(reinterpret_cast<uchar*>(data),3,2,16,QImage::Format_RGB32);
    {
        qt::Window window;
        window.resize(160,120);
        window.setDestination({96,64});
        window.setFill(qRgb(65,119,18));
        window.setFrame(img);
        CHECK(!alive);
        window.show();pump();
        CHECK(window.usingRhi() && alive==1 && calls && count==-1);
        CHECK(address==data && stride==4 && first==0x1d7bc9u && fill==0x417712u);
        CHECK(w==qRound(96*window.devicePixelRatio()) && h==qRound(64*window.devicePixelRatio()));
        window.setFrame(img,QRegion(-1,-1,2,2));
        window.setFrame(img,QRegion(2,1,4,4));
        pump();
        CHECK(count==2 && damage==(QRegion(0,0,1,1)|QRegion(2,1,1,1)));
        window.setFrame(img,QRegion());pump();CHECK(count==0);
        QImage alpha(3,2,QImage::Format_ARGB32_Premultiplied);
        alpha.fill(Qt::transparent);
        window.setFrame(alpha);pump();CHECK(first==fill && count==-1);
        QImage rgb(3,2,QImage::Format_RGB888);
        rgb.fill(QColor(10,20,30));
        window.setFrame(rgb);pump();CHECK(first==0x0a141e);
        window.hide();pump();
        window.setFrame(img);window.show();pump();
        CHECK(window.usingRhi() && first==0x1d7bc9u && count==-1);
        window.destroy();pump();CHECK(!alive);
        window.show();window.resize(240,160);pump();CHECK(alive==1 && count==-1);
        result=Result::DeviceLost;
        window.setFrame(img);pump();
        CHECK(!alive && !window.usingRhi() && !window.lastError().isEmpty());
        if (QGuiApplication::platformName()==QStringLiteral("offscreen")) {
            const QImage capture=window.screen()->grabWindow(window.winId()).toImage();
            CHECK(!capture.isNull());
            CHECK((capture.pixel(5,5)&0xffffffu)==0x1d7bc9u);
            CHECK((capture.pixel(capture.width()-4,capture.height()-4)&0xffffffu)==0x417712u);
        }
        result=Result::Ok;reject=true;
        window.retry();pump();CHECK(window.lastError()==QStringLiteral("mock unavailable"));
        reject=false;window.retry();pump();
        CHECK(alive==1 && window.usingRhi() && count==-1 && window.lastError().isEmpty());
        window.setFrame({});pump();CHECK(first==fill);
    }
    CHECK(!alive);
    {
        qt::Widget widget;
        widget.resize(128,96);
        widget.setFrame(img);
        widget.show();pump();
        CHECK(widget.view()->usingRhi() && alive==1);
    }
    pump();CHECK(alive==0);
    std::printf("Qt %s adapter contract PASS\n",qVersion());
}
