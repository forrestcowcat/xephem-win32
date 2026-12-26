// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#pragma once
#include "es_pipeline.h"
#ifdef _WIN32
#define CK_EGL_CALL __stdcall
#else
#define CK_EGL_CALL
#endif
namespace win32rhi::gles {
using Handle=void*;
using Proc=void (CK_EGL_CALL*)();
template<class T,class U> bool assign(T& out,U value) {
    static_assert(sizeof(out)==sizeof(value));
    std::memcpy(&out,&value,sizeof(out));
    return out!=nullptr;
}
#define EGL_FUNCTIONS(F) \
 F(Handle,GetDisplay,Handle) \
 F(const char*,QueryString,Handle,int) \
 F(unsigned,Initialize,Handle,int*,int*) \
 F(unsigned,Terminate,Handle) \
 F(unsigned,GetError,void) \
 F(unsigned,BindAPI,unsigned) \
 F(unsigned,QueryAPI,void) \
 F(unsigned,ChooseConfig,Handle,const int*,Handle*,int,int*) \
 F(Handle,CreateContext,Handle,Handle,Handle,const int*) \
 F(unsigned,DestroyContext,Handle,Handle) \
 F(Handle,CreatePbufferSurface,Handle,Handle,const int*) \
 F(Handle,CreateWindowSurface,Handle,Handle,Handle,const int*) \
 F(unsigned,DestroySurface,Handle,Handle) \
 F(Handle,GetCurrentDisplay,void) \
 F(Handle,GetCurrentContext,void) \
 F(Handle,GetCurrentSurface,int) \
 F(unsigned,MakeCurrent,Handle,Handle,Handle,Handle) \
 F(unsigned,SwapBuffers,Handle,Handle) \
 F(unsigned,SwapInterval,Handle,int) \
 F(Proc,GetProcAddress,const char*)
struct Egl {
#define DECL(ret,name,...) ret (CK_EGL_CALL *name)(__VA_ARGS__)=nullptr;
    EGL_FUNCTIONS(DECL)
#undef DECL
    Handle display{},config{},root{},context{};
    bool initialized=false,owned=false;
    static constexpr int end=0x3038, es=0x30A0;
    struct Guard {
        Egl& e;
        unsigned api;
        Handle d,c,draw,read;
        explicit Guard(Egl& g):e(g),api(e.QueryAPI()),d(e.GetCurrentDisplay()),c(e.GetCurrentContext()),
            draw(e.GetCurrentSurface(0x3059)),read(e.GetCurrentSurface(0x305A)) {}
        ~Guard() {
            e.MakeCurrent(e.display,nullptr,nullptr,nullptr);
            e.BindAPI(api);
            if (c) e.MakeCurrent(d,draw,read,c);
        }
    };
    bool bind(Handle surface) { return BindAPI(es) && MakeCurrent(display,surface,surface,context); }
    template<class Lib,class Symbol>
    bool open(Lib lib,Symbol symbol,bool window,const std::string& request,bool software,
              Pipeline& gl,std::string& selected,std::string& why) {
#define LOAD(ret,name,...) if (!assign(name,lib("egl" #name))) { why="missing egl" #name; return false; }
        EGL_FUNCTIONS(LOAD)
#undef LOAD
        display=GetDisplay(nullptr);
        owned=display && QueryString(display,0x3054)==nullptr; // EGL_VERSION
        GetError(); // uninitialized display may set EGL_NOT_INITIALIZED
        if (!display || !Initialize(display,nullptr,nullptr)) { why="eglInitialize failed"; return false; }
        initialized=true;
        Guard guard(*this);
        const int cfg[]={0x3033,window?5:1,0x3040,0x40,0x3024,8,0x3023,8,0x3022,8,end};
        int count=0;
        if (!BindAPI(es) || !ChooseConfig(display,cfg,&config,1,&count) || !count) {
            why="no EGL ES3 RGB8 configuration"; return false;
        }
        const int size[]={0x3057,1,0x3056,1,end};
        root=CreatePbufferSurface(display,config,size);
        if (!root) { why="eglCreatePbufferSurface failed"; return false; }
        for (const auto& v:versions) {
            if (request!="auto" && request!=v.name) continue;
            const int attrs[]={0x3098,3,0x30fb,v.minor,end};
            const int legacy[]={0x3098,3,end};
            context=CreateContext(display,config,nullptr,v.minor?attrs:legacy);
            if (!context) { why="eglCreateContext "+std::string(v.name)+" error "+std::to_string(GetError()); continue; }
            auto resolve=[&](auto& out,const char* name) {
                return assign(out,symbol(name)) || assign(out,GetProcAddress(name));
            };
            if (!bind(root)) why="eglMakeCurrent failed";
            else if (gl.open(resolve,v,software,why)) { selected=v.name; why.clear(); return true; }
            MakeCurrent(display,nullptr,nullptr,nullptr);
            DestroyContext(display,context); context=nullptr;
        }
        return false;
    }
    void close() {
        if (context) DestroyContext(display,context);
        if (root) DestroySurface(display,root);
        // Do not terminate a default EGLDisplay in use by another component.
        if (initialized && owned && GetCurrentDisplay()!=display) Terminate(display);
        *this={};
    }
};
#undef EGL_FUNCTIONS
}
#undef CK_EGL_CALL
