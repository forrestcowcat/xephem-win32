// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#pragma once
#include "../frame.h"
#include <cstring>
#include <string>
#ifdef _WIN32
#define CK_ES_CALL __stdcall
#else
#define CK_ES_CALL
#endif
namespace win32rhi::gles {
struct Version { int major,minor; const char* name; };
inline constexpr Version versions[]={{3,2,"3.2"},{3,1,"3.1"},{3,0,"3.0"}};
inline bool validRequest(const std::string& s) {
    for (auto v:versions) if (s==v.name) return true;
    return s=="auto";
}
inline constexpr char vertex[]=R"(#version 300 es
precision highp float;
precision highp int;
void main() {
    vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(p*2.0-1.0,0.0,1.0);
})";
inline constexpr char fragment[]=R"(#version 300 es
precision highp float;
precision highp int;
uniform highp sampler2D picture;
uniform ivec3 bounds;
uniform vec3 fillColor;
out vec4 color;
void main() {
    ivec2 p=ivec2(gl_FragCoord.xy);
    p.y=bounds.z-1-p.y;
    vec3 rgb=fillColor;
    if(all(lessThan(p,bounds.xy))) {
        ivec2 t=((2*p+1)*textureSize(picture,0))/(2*bounds.xy);
        rgb=texelFetch(picture,t,0).bgr;
    }
    color=vec4(rgb,1.0);
})";
// Use only GLES 3.0 core commands. A little-endian DIB is uploaded as RGBA
// and swizzled in the shader. No BGRA or desktop GL extensions required.
#define ES_FUNCTIONS(F) \
 F(const unsigned char*,GetString,unsigned) \
 F(void,GetIntegerv,unsigned,int*) \
 F(unsigned,GetError,void) \
 F(unsigned,CreateShader,unsigned) \
 F(void,ShaderSource,unsigned,int,const char* const*,const int*) \
 F(void,CompileShader,unsigned) \
 F(void,GetShaderiv,unsigned,unsigned,int*) \
 F(void,GetShaderInfoLog,unsigned,int,int*,char*) \
 F(void,DeleteShader,unsigned) \
 F(unsigned,CreateProgram,void) \
 F(void,AttachShader,unsigned,unsigned) \
 F(void,LinkProgram,unsigned) \
 F(void,GetProgramiv,unsigned,unsigned,int*) \
 F(void,GetProgramInfoLog,unsigned,int,int*,char*) \
 F(void,UseProgram,unsigned) \
 F(int,GetUniformLocation,unsigned,const char*) \
 F(void,Uniform3i,int,int,int,int) \
 F(void,Uniform3f,int,float,float,float) \
 F(void,GenTextures,int,unsigned*) \
 F(void,DeleteTextures,int,const unsigned*) \
 F(void,BindTexture,unsigned,unsigned) \
 F(void,TexParameteri,unsigned,unsigned,int) \
 F(void,PixelStorei,unsigned,int) \
 F(void,TexImage2D,unsigned,int,int,int,int,int,unsigned,unsigned,const void*) \
 F(void,TexSubImage2D,unsigned,int,int,int,int,int,unsigned,unsigned,const void*) \
 F(void,Viewport,int,int,int,int) \
 F(void,Disable,unsigned) \
 F(void,DrawArrays,unsigned,int,int)

struct Picture { unsigned texture=0; int w=0,h=0; bool full=true; };
struct Pipeline {
#define DECL(ret,name,...) ret (CK_ES_CALL *name)(__VA_ARGS__) = nullptr;
    ES_FUNCTIONS(DECL)
#undef DECL
    int sizeLoc=-1,fillLoc=-1,limit=0;
    std::string renderer,version;
    template<class Resolver>
    bool open(Resolver resolve, Version v, bool software, std::string& why) {
#define LOAD(ret,name,...) if (!resolve(name,"gl" #name)) {why="missing gl" #name; return false;}
        ES_FUNCTIONS(LOAD)
#undef LOAD
        const auto* str=GetString(0x1F02);
        const auto* gpu=GetString(0x1F01);
        if (!str || !gpu || std::strncmp(reinterpret_cast<const char*>(str),"OpenGL ES ",10)!=0) {
            why="expected an OpenGL ES context"; return false;
        }
        version=reinterpret_cast<const char*>(str);
        renderer=reinterpret_cast<const char*>(gpu);
        int major=0,minor=0;
        GetIntegerv(0x821B,&major); GetIntegerv(0x821C,&minor);
        if (major<v.major || (major==v.major && minor<v.minor)) {
            why="driver returned "+version; return false;
        }
        if (!software && (renderer.find("llvmpipe")!=std::string::npos ||
            renderer.find("softpipe")!=std::string::npos || renderer.find("SwiftShader")!=std::string::npos ||
            renderer.find("Microsoft Basic Render")!=std::string::npos || renderer.find("WARP")!=std::string::npos)) {
            why="software renderer refused: "+renderer; return false;
        }
        const unsigned program=CreateProgram();
        int ok=0;
        char log[1024]{};
        auto compile=[&](unsigned type,const char* source) {
            const unsigned shader=CreateShader(type);
            ShaderSource(shader,1,&source,nullptr);
            CompileShader(shader);
            GetShaderiv(shader,0x8B81,&ok);
            if (ok) AttachShader(program,shader);
            else GetShaderInfoLog(shader,1024,nullptr,log);
            DeleteShader(shader);
            return ok!=0;
        };
        if (!compile(0x8B31,vertex) || !compile(0x8B30,fragment)) {
            why=std::string("GLSL ES compile: ")+log; return false;
        }
        LinkProgram(program); GetProgramiv(program,0x8B82,&ok);
        if (!ok) { GetProgramInfoLog(program,1024,nullptr,log); why=std::string("ES link: ")+log; return false; }
        UseProgram(program);
        sizeLoc=GetUniformLocation(program,"bounds");
        fillLoc=GetUniformLocation(program,"fillColor");
        Disable(0x0BD0); // GL_DITHER
        GetIntegerv(0x0D33,&limit);
        if (sizeLoc<0 || fillLoc<0 || limit<=0 || GetError()) { why="ES pipeline initialization failed"; return false; }
        return true;
    }
    Result draw(Picture& p,int cw,int ch,const Image& img,int w,int h,const Rect* dirty,int n,uint32_t fill) {
        if (!img.pixels || cw<=0 || ch<=0 || !detail::valid(img,w,h,dirty,n) ||
            img.width>limit || img.height>limit || int64_t(w)*2*img.width>INT32_MAX ||
            int64_t(h)*2*img.height>INT32_MAX) return Result::Failed;
        constexpr unsigned tex=0x0DE1,rgba=0x1908,bytes=0x1401,rowLength=0x0CF2;
        if (!p.texture) GenTextures(1,&p.texture);
        BindTexture(tex,p.texture);
        if (p.w!=img.width || p.h!=img.height) {
            TexParameteri(tex,0x2801,0x2600);
            TexParameteri(tex,0x2800,0x2600);
            TexImage2D(tex,0,0x8058,img.width,img.height,0,rgba,bytes,nullptr);
            p.w=img.width; p.h=img.height; p.full=true;
        }
        const Rect all{0,0,p.w,p.h};
        if (p.full || n<0) { dirty=&all; n=1; }
        PixelStorei(rowLength,img.stride);
        for (int i=0;i<n;++i) {
            Rect r=dirty[i];
            if (!detail::clip(img,r.x,r.y,r.w,r.h)) continue;
            TexSubImage2D(tex,0,r.x,r.y,r.w,r.h,rgba,bytes,
                img.pixels+size_t(r.y)*size_t(img.stride)+size_t(r.x));
        }
        PixelStorei(rowLength,0);
        Viewport(0,0,cw,ch);
        Uniform3i(sizeLoc,w,h,ch);
        auto channel=[](uint32_t x){return static_cast<float>(x&255u)/255.0f;};
        Uniform3f(fillLoc,channel(fill>>16),channel(fill>>8),channel(fill));
        DrawArrays(4,0,3);
        const auto error=GetError();
        p.full=error!=0;
        if (error) { p.w=0; return error==0x0507 ? Result::DeviceLost : Result::Failed; }
        return Result::Ok;
    }
};
#undef ES_FUNCTIONS
}
#undef CK_ES_CALL
