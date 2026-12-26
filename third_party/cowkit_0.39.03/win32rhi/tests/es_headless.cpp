// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// Linux test only. EGL_PLATFORM=surfaceless, requires Mesa EGL/GLES runtime.
#include "../gles/egl.h"
#include <dlfcn.h>
#include <cstdio>
#include <cassert>
using namespace win32rhi;
using namespace win32rhi::gles;
int main(int argc,char** argv) {
    auto lib=dlopen("libEGL.so.1",RTLD_NOW);
    auto es=dlopen("libGLESv2.so.2",RTLD_NOW);
    assert(lib && es);
    Egl e;
    Pipeline gl;
    std::string selected,why;
    if (!e.open([&](const char* s){return dlsym(lib,s);},[&](const char* s){return dlsym(es,s);},
        false,argc>1?argv[1]:"auto",true,gl,selected,why)) {
        std::puts(why.c_str()); e.close(); return 1;
    }
    std::printf("requested %s actual %s %s\n",selected.c_str(),gl.version.c_str(),gl.renderer.c_str());
    void (*read)(int,int,int,int,unsigned,unsigned,void*)=nullptr;
    assign(read,dlsym(es,"glReadPixels"));
    assert(read);
    const int attrs[]={0x3057,128,0x3056,96,Egl::end};
    const auto a=e.CreatePbufferSurface(e.display,e.config,attrs);
    const auto b=e.CreatePbufferSurface(e.display,e.config,attrs);
    assert(a && b);
    uint32_t pixels[]={0x12ff0000,0xff00,255,42,0xffffff,0,0xffff00,42};
    const Image img{pixels,3,2,4};
    Picture one,two;
    auto test=[&](Handle target,Picture& p,int w,int h,int n,uint32_t expected0){
        Egl::Guard guard(e);
        assert(e.bind(target));
        const Rect change[]={{-1,-1,2,2},{0,0,1,1}};
        assert(gl.draw(p,128,96,img,w,h,change,n,0x417712)==Result::Ok);
        uint32_t out[128*96]{};
        read(0,0,128,96,0x1908,0x1401,out);
        assert(!gl.GetError());
        for(int y=0;y<96;++y) for(int x=0;x<128;++x){
            uint32_t expected=0x417712;
            if(x<w && y<h) {
                const int i=(2*x+1)*3/(2*w)+(2*y+1)*2/(2*h)*4;
                expected=i==0?expected0:i==1?0xff00:pixels[i];
            }
            const auto c=out[(95-y)*128+x];
            assert((c>>24)==255 && (((c&255)<<16)|(c&0xff00)|((c>>16)&255))==expected);
        }
        assert(e.SwapBuffers(e.display,target));
    };
    test(a,one,96,64,-1,0xff0000);
    test(b,two,96,64,0,0xff0000);
    pixels[0]=pixels[1]=0;
    test(a,one,96,64,2,0);
    test(b,two,96,64,0,0xff0000);
    test(a,one,192,64,0,0);
    test(a,one,96,128,0,0);
    test(a,one,123,91,0,0);
    assert(!e.GetCurrentContext());
    e.DestroySurface(e.display,a); e.DestroySurface(e.display,b);
    e.close();
    std::puts("7 frames / 86016 pixels PASS");
}
