/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Win32RHI: CowKit's own graphics layer for Windows, with no Qt -- one small interface over the GPU APIs
 * (Direct3D 11 first; Direct3D 12, Vulkan, Direct3D 9 later), in the spirit of Qt's QRhi.  Its first
 * user: cowkit_x11's Win32 windows (tier 3a, MINE), which it presents: GDI draws the X picture, Win32RHI
 * shows it, and when it cannot, GDI shows it itself.  Written from scratch (Forrest Cowcat, 2026-12-18:
 * "那就自己写 开始").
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
// Linux test only (0.37.35.01, requested by Forrest Cowcat: "GL 2.1 补上"): the OpenGL 2.1 (GLSL 120) shaders of
// opengl/rhi_opengl.cpp on Mesa (EGL surfaceless, compatibility context), every pixel against the Core path's integer
// rule ((2p+1)*T)/(2B). run_gl21_headless.sh pulls the two shaders out of rhi_opengl.cpp into shaders.h first.
#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include "shaders.h"
static GLuint compile(GLenum t,const char* src){GLuint s=glCreateShader(t);glShaderSource(s,1,&src,0);glCompileShader(s);GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char l[1024];glGetShaderInfoLog(s,1024,0,l);printf("compile: %s\n",l);} return s;}
int main(){
  auto getDisplay=(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
  EGLDisplay d=getDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
  EGLint ma,mi; if(!eglInitialize(d,&ma,&mi)){puts("no egl");return 2;}
  eglBindAPI(EGL_OPENGL_API);
  EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_NONE}; EGLConfig cfg; EGLint n=0; eglChooseConfig(d,ca,&cfg,1,&n);
  EGLint ctxa[]={EGL_CONTEXT_MAJOR_VERSION,2,EGL_CONTEXT_MINOR_VERSION,1,EGL_NONE};
  EGLContext c=eglCreateContext(d,n?cfg:nullptr,EGL_NO_CONTEXT,ctxa);
  if(!c||!eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,c)){puts("no ctx");return 2;}
  printf("GL_VERSION %s / %s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER));
  GLuint p=glCreateProgram(); glAttachShader(p,compile(GL_VERTEX_SHADER,vs21)); glAttachShader(p,compile(GL_FRAGMENT_SHADER,fs21));
  glBindAttribLocation(p,0,"position"); glLinkProgram(p); GLint ok; glGetProgramiv(p,GL_LINK_STATUS,&ok); if(!ok){puts("link fail");return 1;}
  glUseProgram(p);
  static const GLfloat tri[]={-1,-1,3,-1,-1,3};
  glEnableVertexAttribArray(0); glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,tri);
  glUniform1i(glGetUniformLocation(p,"picture"),0);
  struct Case{int iw,ih,w,h,cw,ch;} cases[]={{7,5,13,9,16,12},{256,240,256,240,256,240},{256,240,512,480,640,480},{256,240,602,480,640,500},{602,480,1280,960,1300,1000},{3,3,1,1,4,4},{256,224,900,700,900,700}};
  long total=0,bad=0;
  for(auto& k:cases){
    std::vector<uint32_t> img(k.iw*k.ih); for(int i=0;i<k.iw*k.ih;i++) img[i]=0xFF000000u|((i*2654435761u)&0xFFFFFFu);
    GLuint tex; glGenTextures(1,&tex); glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,k.iw,k.ih,0,GL_BGRA,GL_UNSIGNED_BYTE,img.data());
    GLuint rb,fb; glGenRenderbuffers(1,&rb); glBindRenderbuffer(GL_RENDERBUFFER,rb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,k.cw,k.ch);
    glGenFramebuffers(1,&fb); glBindFramebuffer(GL_FRAMEBUFFER,fb); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
    glViewport(0,0,k.cw,k.ch);
    glUniform3f(glGetUniformLocation(p,"bounds"),k.w,k.h,k.ch); glUniform2f(glGetUniformLocation(p,"textureSize"),k.iw,k.ih);
    glUniform3f(glGetUniformLocation(p,"fillColor"),0x12/255.f,0x34/255.f,0x56/255.f);
    glDrawArrays(GL_TRIANGLES,0,3);
    std::vector<uint32_t> out(k.cw*k.ch); glReadPixels(0,0,k.cw,k.ch,GL_BGRA,GL_UNSIGNED_BYTE,out.data());
    for(int y=0;y<k.ch;y++)for(int x=0;x<k.cw;x++){
      uint32_t got=out[(k.ch-1-y)*k.cw+x]&0xFFFFFF; uint32_t want;
      if(x<k.w&&y<k.h){ int tx=int(((2LL*x+1)*k.iw)/(2LL*k.w)), ty=int(((2LL*y+1)*k.ih)/(2LL*k.h)); want=img[ty*k.iw+tx]&0xFFFFFF;} else want=0x123456;
      total++; if(got!=want){bad++;}
    }
  }
  printf("pixels %ld, differ from the Core path's integer rule %ld\n",total,bad);
  return bad?1:0;
}
