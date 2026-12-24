// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <memory>
#include "egl.h"
#include "../backend.h"

namespace win32rhi::gles {
namespace {
constexpr wchar_t className[]=L"CowKit.Win32RHI.ES.0.37.34.00";
ATOM registered{};
Pipeline gl;
Egl egl;
HMODULE libGL{},libES{},libEGL{};
std::string description;
struct Wgl {
    HGLRC (WINAPI *create)(HDC){};
    BOOL (WINAPI *destroy)(HGLRC){};
    BOOL (WINAPI *make)(HDC,HGLRC){};
    HGLRC (WINAPI *current)(){};
    HDC (WINAPI *dc)(){};
    PROC (WINAPI *get)(LPCSTR){};
    HGLRC (WINAPI *profile)(HDC,HGLRC,const int*){};
    HGLRC context{};
    int format{};
    PIXELFORMATDESCRIPTOR pfd{};
    template<class T> bool load(T& result,const char* name) {
        PROC p=get(name);
        const auto n=reinterpret_cast<uintptr_t>(p);
        if (n<=3 || n==UINTPTR_MAX) p=GetProcAddress(libGL,name);
        return assign(result,p);
    }
    struct Guard {
        HDC dc;
        HGLRC rc;
        Wgl& api;
        explicit Guard(Wgl& w):dc(w.dc()),rc(w.current()),api(w){}
        ~Guard(){api.make(dc,rc);}
    };
} native;
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_NCHITTEST) return HTTRANSPARENT;
    if (msg==WM_ERASEBKGND) return 1;
    return DefWindowProcW(h,msg,wp,lp);
}
struct Surface {
    HWND child{};
    HDC dc{};
    Handle surface{};
    bool open(HWND host,int w,int h) {
        const DWORD style=host ? WS_CHILD|WS_DISABLED|WS_CLIPSIBLINGS : WS_POPUP;
        child=CreateWindowExW(WS_EX_NOACTIVATE,className,L"",style,0,0,w,h,host,nullptr,GetModuleHandleW(nullptr),nullptr);
        if (!child) return false;
        if (egl.context) {
            surface=egl.CreateWindowSurface(egl.display,egl.config,child,nullptr);
            return surface!=nullptr;
        }
        dc=GetDC(child);
        if (!dc) return false;
        if (!host) {
            PIXELFORMATDESCRIPTOR want{};
            want.nSize=static_cast<WORD>(sizeof(want)); want.nVersion=1;
            want.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
            want.iPixelType=PFD_TYPE_RGBA; want.cColorBits=24;
            native.format=ChoosePixelFormat(dc,&want);
            if (!native.format || !DescribePixelFormat(dc,native.format,static_cast<UINT>(sizeof(want)),&native.pfd)
                || (native.pfd.dwFlags&want.dwFlags)!=want.dwFlags ||
                native.pfd.cRedBits<8 || native.pfd.cGreenBits<8 || native.pfd.cBlueBits<8) return false;
        }
        return SetPixelFormat(dc,native.format,&native.pfd)!=FALSE;
    }
    void close() {
        if (surface) egl.DestroySurface(egl.display,surface);
        if (child && IsWindow(child)) {
            if (dc) ReleaseDC(child,dc);
            DestroyWindow(child);
        }
        surface=nullptr; child=nullptr; dc=nullptr;
    }
    ~Surface(){close();}
} root;
void releaseNative() {
    if (native.context) native.destroy(native.context);
    native={}; root.close();
    if (libGL) FreeLibrary(libGL);
    libGL=nullptr;
}
bool openNative(const std::string& request,bool software,std::string& selected,std::string& why) {
    wchar_t buf[MAX_PATH]{};
    const UINT len=GetSystemDirectoryW(buf,MAX_PATH);
    if (!len || len>=MAX_PATH) {why="system directory unavailable";return false;}
    libGL=LoadLibraryW((std::wstring(buf)+L"\\opengl32.dll").c_str());
    if (!libGL || !assign(native.create,GetProcAddress(libGL,"wglCreateContext")) ||
        !assign(native.destroy,GetProcAddress(libGL,"wglDeleteContext")) ||
        !assign(native.make,GetProcAddress(libGL,"wglMakeCurrent")) ||
        !assign(native.current,GetProcAddress(libGL,"wglGetCurrentContext")) ||
        !assign(native.dc,GetProcAddress(libGL,"wglGetCurrentDC")) ||
        !assign(native.get,GetProcAddress(libGL,"wglGetProcAddress")) || !root.open(nullptr,1,1)) {
        why="no WGL bootstrap";return false;
    }
    Wgl::Guard guard(native);
    native.context=native.create(root.dc);
    const auto bootstrap=native.context;
    if (!bootstrap || !native.make(root.dc,bootstrap) ||
        !native.load(native.profile,"wglCreateContextAttribsARB")) {
        why="WGL_ARB_create_context unavailable";return false;
    }
    const char* (WINAPI *extensions)(HDC)=nullptr;
    const char* list=native.load(extensions,"wglGetExtensionsStringARB") ? extensions(root.dc) : nullptr;
    if (!list || (!std::strstr(list,"WGL_EXT_create_context_es_profile") &&
                  !std::strstr(list,"WGL_EXT_create_context_es2_profile"))) {
        why="WGL ES profile not advertised";return false;
    }
    for (const auto& v:versions) {
        if (request!="auto" && request!=v.name) continue;
        if (!native.make(root.dc,bootstrap)) {why="WGL rebind failed";return false;}
        const int attrs[]={0x2091,v.major,0x2092,v.minor,0x9126,4,0};
        HGLRC candidate=native.profile(root.dc,nullptr,attrs);
        if (!candidate || !native.make(root.dc,candidate)) {
            why=std::string("WGL ES ")+v.name+" error "+std::to_string(GetLastError());
            if (candidate) native.destroy(candidate);
            continue;
        }
        if (gl.open([](auto& out,const char* name){return native.load(out,name);},v,software,why)) {
            native.context=candidate; native.destroy(bootstrap); selected=v.name; return true;
        }
        native.make(nullptr,nullptr); native.destroy(candidate);
    }
    return false;
}
bool openEgl(const std::string& request,bool software,std::string& selected,std::string& why) {
    wchar_t path[32768]{};
    const DWORD len=GetModuleFileNameW(nullptr,path,32768);
    if (!len || len>=32768) {why="executable directory unavailable"; return false;}
    const std::wstring exe(path);
    const auto dir=exe.substr(0,exe.find_last_of(L"\\/")+1);
    // Load a matched pair from the executable directory only.
    const auto load=[&](const wchar_t* name) {
        return LoadLibraryExW((dir+name).c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);
    };
    libES=load(L"libGLESv2.dll");
    if (libES) libEGL=load(L"libEGL.dll");
    if (!libES || !libEGL) {
        why="matching libGLESv2.dll and libEGL.dll required next to executable";return false;
    }
    return egl.open([](const char* name){return GetProcAddress(libEGL,name);},
        [](const char* name){return GetProcAddress(libES,name);},true,request,software,gl,selected,why);
}
class View final:public Presenter {
    HWND host;
    Surface target;
    Picture picture;
    bool added=false;
    int width=0,height=0;
    int interval=-1;   // 0.37.35.55.06: the swap interval set on this surface (-1: not yet)
public:
    explicit View(HWND h):host(h){}
    bool open() {
        RECT r{};
        if (!GetClientRect(host,&r) || !target.open(host,r.right>0?r.right:1,r.bottom>0?r.bottom:1)) return false;
        const LONG_PTR style=GetWindowLongPtrW(host,GWL_STYLE);
        if (!(style&WS_CLIPCHILDREN)) {
            SetLastError(ERROR_SUCCESS);
            if (!SetWindowLongPtrW(host,GWL_STYLE,style|WS_CLIPCHILDREN) && GetLastError()) return false;
            added=true;
        }
        return true;
    }
    ~View() override {
        if (picture.texture) {
            if (egl.context) {
                Egl::Guard guard(egl);
                if (egl.bind(egl.root)) gl.DeleteTextures(1,&picture.texture);
            } else {
                Wgl::Guard guard(native);
                if (native.make(root.dc,native.context)) gl.DeleteTextures(1,&picture.texture);
            }
        }
        target.close();
        if (added && IsWindow(host)) {
            const auto style=GetWindowLongPtrW(host,GWL_STYLE);
            SetWindowLongPtrW(host,GWL_STYLE,style&~static_cast<LONG_PTR>(WS_CLIPCHILDREN));
            InvalidateRect(host,nullptr,TRUE);
        }
    }
    Result present(const Image& img,int w,int h,const Rect* dirty,int n,uint32_t fill) override {
        RECT r{};
        if (!GetClientRect(host,&r) || !IsWindow(target.child)) return Result::Failed;
        if (r.right<=0 || r.bottom<=0 || !img.pixels || img.width<=0 || img.height<=0) {
            picture.full=true;return Result::Ok;
        }
        if (!detail::valid(img,w,h,dirty,n)) return Result::Failed;
        const bool resized=width!=r.right || height!=r.bottom;
        if (resized) {
            if (!SetWindowPos(target.child,nullptr,0,0,r.right,r.bottom,
                SWP_NOACTIVATE|SWP_NOZORDER|SWP_SHOWWINDOW)) return Result::Failed;
            width=r.right; height=r.bottom; picture.full=true;
        }
        auto draw=[&](){return gl.draw(picture,width,height,img,w,h,dirty,n,fill);};
        if (egl.context) {
            Egl::Guard guard(egl);
            if (!egl.bind(target.surface)) { picture.full=true; return Result::DeviceLost; }
            // 0.37.35.55.06: setVsync (requested by Forrest Cowcat); eglSwapInterval is for the bound surface
            if (interval!=(vsync()?1:0)) { interval=vsync()?1:0; egl.SwapInterval(egl.display,interval); }
            // Some EGL window systems apply the new back-buffer size at swap.
            for (int i=0;i<(resized?2:1);++i) {
                const auto result=draw();
                if (result!=Result::Ok) return result;
                if (!egl.SwapBuffers(egl.display,target.surface)) {picture.full=true;return Result::DeviceLost;}
            }
            return Result::Ok;
        }
        Wgl::Guard guard(native);
        if (!native.make(target.dc,native.context)) { picture.full=true; return Result::DeviceLost; }
        if (interval!=(vsync()?1:0)) {   // 0.37.35.55.06: setVsync, WGL_EXT_swap_control when there is one
            BOOL (WINAPI *swapInterval)(int)=nullptr;
            interval=vsync()?1:0;
            if (native.load(swapInterval,"wglSwapIntervalEXT")) swapInterval(interval);
        }
        const auto result=draw();
        if (result!=Result::Ok) return result;
        if (!SwapBuffers(target.dc)) { picture.full=true; return Result::DeviceLost; }
        return Result::Ok;
    }
};
std::string option(const char* name) {
    char value[16]{};
    const DWORD n=GetEnvironmentVariableA(name,value,16);
    if (n>=16) return "invalid";
    return n?value:"auto";
}
}
void stop() {
    releaseNative();
    egl.close();
    if (libEGL) FreeLibrary(libEGL);
    if (libES) FreeLibrary(libES);
    libEGL=libES=nullptr;
    gl={}; description.clear();
    if (registered) UnregisterClassW(className,GetModuleHandleW(nullptr));
    registered=0;
}
bool start(bool software,std::string& why) {
    const auto provider=option("COWKIT_GLES_PROVIDER"), request=option("COWKIT_GLES_VERSION");
    if (!validRequest(request)) {why="COWKIT_GLES_VERSION expects auto, 3.2, 3.1 or 3.0";return false;}
    if (provider!="auto" && provider!="egl" && provider!="wgl") {
        why="COWKIT_GLES_PROVIDER expects auto, wgl or egl";return false;
    }
    WNDCLASSW wc{};
    wc.style=CS_OWNDC; wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpfnWndProc=proc; wc.lpszClassName=className;
    registered=RegisterClassW(&wc);
    if (!registered) {why="cannot register ES child window";return false;}
    std::string selected,reason;
    if (provider!="egl" && openNative(request,software,selected,reason)) {
        description="OpenGL ES on "+gl.renderer+" (WGL, requested "+selected+", actual "+gl.version+")";
    } else {
        releaseNative();
        gl={};
        if (provider=="wgl" || !openEgl(request,software,selected,why)) {
            if (!reason.empty()) why=reason+(why.empty()?std::string{}:" / EGL: "+why);
            stop(); return false;
        }
        description="OpenGL ES on "+gl.renderer+" (EGL, requested "+selected+", actual "+gl.version+")";
    }
    why.clear();return true;
}
const char* info(){return description.c_str();}
Presenter* createPresenter(void* target,std::string& why) {
    HWND host=static_cast<HWND>(target);
    if (!IsWindow(host) || (!native.context && !egl.context)) {why="invalid ES device or window";return nullptr;}
    auto view=std::make_unique<View>(host);
    if (!view->open()) {why="cannot create ES window surface";return nullptr;}
    return view.release();
}
}
