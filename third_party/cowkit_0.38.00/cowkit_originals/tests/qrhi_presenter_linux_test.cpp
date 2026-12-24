/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// qrhi_presenter_linux_test.cpp -- CowKit 0.37.35.55.02 (requested by Forrest Cowcat): QrhiPresenter_qt end to end on
// Linux (Xvfb + Mesa, OpenGL). A window made elsewhere, its id passed as the "HWND"; a known image presented (its
// stride wider than its width), the screen grabbed with ImageMagick's import, every pixel compared; then smaller.
// Not in CMake (it needs an X server and import). Build and run (in a folder with a CMakeLists.txt that includes
// ../rhi/QrhiPresenter_qt.cmake, calls cowkit_qrhi_presenter(ckqrhi) and links this to ckqrhi and Qt6::Gui):
//   xvfb-run -a -s "-screen 0 1024x768x24" env LIBGL_ALWAYS_SOFTWARE=1 ./qrhi_presenter_linux_test
//   (and again with COWKIT_QRHI_RGBA8=1). Pass: "0 of 60000 pixels differ", "0 of 19200 pixels differ", exit 0.
#include "cowkit_originals/rhi/QrhiPresenter_qt.h"
#include <QGuiApplication>
#include <QWindow>
#include <QScreen>
#include <QImage>
#include <QThread>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace cowkit::originals::qrhi;
int main(int argc,char** argv){
  QGuiApplication app(argc,argv);
  QWindow native; native.setSurfaceType(QSurface::OpenGLSurface); native.resize(300,200); native.show();
  for(int i=0;i<50;++i){ app.processEvents(); QThread::msleep(10);} 
  std::string why;
  if(!start(Api::OpenGL,why)){ std::printf("start: %s\n",why.c_str()); return 1; }
  std::printf("info: %s\n",info());
  Presenter* p=createPresenter(reinterpret_cast<void*>(native.winId()),why);
  if(!p){ std::printf("presenter: %s\n",why.c_str()); return 1; }
  const int w=native.width(), h=native.height(); const int stride=w+7;
  std::vector<uint32_t> px(size_t(stride)*h);
  for(int y=0;y<h;++y) for(int x=0;x<w;++x) px[size_t(y)*stride+x]= 0xAB000000u | (uint32_t(x&255)<<16) | (uint32_t(y&255)<<8) | uint32_t((x*7+y*3)&255);
  Image img{px.data(),w,h,stride};
  for(int i=0;i<5;++i){ Result r=p->present(img); if(r!=Result::Ok){std::printf("present %d\n",int(r)); return 1;} app.processEvents(); QThread::msleep(30);} 
  std::system("import -window root /tmp/qp_root.png");
  QImage root("/tmp/qp_root.png"); const QPoint o=native.mapToGlobal(QPoint(0,0)); std::printf("window at %d,%d\n",o.x(),o.y());
  QImage g=root.copy(o.x(),o.y(),w,h).convertToFormat(QImage::Format_RGB32);
  std::printf("grab %dx%d window %dx%d\n",g.width(),g.height(),w,h);
  int bad=0; for(int y=0;y<h&&y<g.height();++y) for(int x=0;x<w&&x<g.width();++x){ uint32_t e=px[size_t(y)*stride+x]&0xFFFFFFu; uint32_t a=uint32_t(g.pixel(x,y))&0xFFFFFFu; if(e!=a){ if(bad<5) std::printf("(%d,%d) want %06x got %06x\n",x,y,e,a); ++bad;} }
  std::printf("%d of %d pixels differ\n",bad,w*h);
  // a resize
  native.resize(160,120); for(int i=0;i<20;++i){ app.processEvents(); QThread::msleep(10);} 
  Image small{px.data(),160,120,stride}; Result r=Result::Ok; for(int i=0;i<5;++i){ r=p->present(small); app.processEvents(); QThread::msleep(30);} std::printf("after resize: %d\n",int(r));
  std::system("import -window root /tmp/qp_root2.png"); QImage g2=QImage("/tmp/qp_root2.png").copy(o.x(),o.y(),160,120).convertToFormat(QImage::Format_RGB32);
  int bad2=0; for(int y=0;y<120;++y) for(int x=0;x<160;++x) if((px[size_t(y)*stride+x]&0xFFFFFFu)!=(uint32_t(g2.pixel(x,y))&0xFFFFFFu)) ++bad2;
  std::printf("after resize: %d of %d pixels differ\n",bad2,160*120); bad+=bad2;
  delete p; stop(); return bad!=0;
}
