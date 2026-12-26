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

// QrhiPresenter_qt.cpp -- see QrhiPresenter_qt.h. CowKit 0.37.35.55.02, requested by Forrest Cowcat.
//
// Built with: COWKIT_QRHI_SHADERS (the generated file with the two .qsb, QrhiPresenter_qt_shaders.inc: made by
// qsb at build time, see cowkit_qrhi_presenter in CowKit's CMakeLists.txt); COWKIT_QRHI_D3D9 when Qt has
// not_cowkit's QRhi D3D9 backend (QRhi::D3D9, QRhiD3D9InitParams) and the shaders have SM3 bytecode.

#include "QrhiPresenter_qt.h"

#include <QByteArray>
#include <QGuiApplication>
#include <QMatrix4x4>
#include <QOffscreenSurface>
#include <QWindow>
#include <QtGlobal>
#include <cstring>
#include <memory>

#if QT_VERSION >= QT_VERSION_CHECK(6,6,0)
#include <rhi/qrhi.h>
#include <rhi/qrhi_platform.h>   // the back-ends' InitParams (and, patched, QRhiD3D9InitParams)
#include <rhi/qshader.h>
#else // Qt 6.4 / 6.5 (only to check this file on Linux): the same classes, private then
#include <QtGui/private/qrhi_p.h>
#include <QtGui/private/qrhigles2_p.h>
#include <QtGui/private/qshader_p.h>
#ifdef Q_OS_WIN
#include <QtGui/private/qrhid3d11_p.h>
#endif
#endif

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef COWKIT_QRHI_IMPORT_WINDOWS_PLUGIN
// a static Qt: the Windows platform plugin, linked into the program (here, so that a program with no Qt source of
// its own needs none; the build links Qt6::QWindowsIntegrationPlugin and sets this)
#include <QtPlugin>
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

#include "QrhiPresenter_qt_shaders.inc"   // qrhiPresenterVert[], qrhiPresenterFrag[] (and COWKIT_QRHI_SM3 if made with fxc)

namespace cowkit
{
  namespace originals
  {
    namespace qrhi
    {
      namespace
      {
        struct Device
        {
          Api api = Api::None;
          std::unique_ptr<QRhi> rhi;
          std::unique_ptr<QOffscreenSurface> fallback;   // OpenGL only
          std::string info;
          QShader vert, frag;
        };

        Device& device()
        {
          static Device d;
          return d;
        }

        // the program has no QGuiApplication (it is not a Qt program): one is made, and kept until the program
        // ends (Qt does not like a second one). DPI awareness 0: Qt leaves the process's as it was
        bool ensureApplication(std::string& why)
        {
          if (QCoreApplication::instance())
          {
            if (!qobject_cast<QGuiApplication*>(QCoreApplication::instance()))
            {
              why = "the program has a QCoreApplication, QRhi needs a QGuiApplication";
              return false;
            }
            return true;
          }

          static int argc = 3;
          static char arg0[] = "cowkit_qrhi";
          static char arg1[] = "-platform";
          static char arg2[] = "windows:dpiawareness=0";
          static char* argv[] = { arg0, arg1, arg2, nullptr };

#ifndef Q_OS_WIN
          argc = 1; // (Linux, only to check this file: the default platform)
#endif
          new QGuiApplication( argc, argv );   // kept: QCoreApplication::instance() from now on
          return QGuiApplication::instance() != nullptr;
        }

        QShader loadShader(const unsigned char* data,std::size_t size)
        {
          return QShader::fromSerialized( QByteArray::fromRawData( reinterpret_cast<const char*>(data), int(size) ) );
        }

#ifdef Q_OS_WIN
        // The picture's own child window, made here (not by Qt): the swap chain needs a window whose size is
        // exactly the picture's, and Qt reads a foreign window's size from Windows each time (its frame taken
        // off, which a child without a border has not), so the program's window itself, with its menu bar and
        // frame, would give a wrong one. Its mouse messages go to the program's window, as if it were not
        // there (HTTRANSPARENT), and it erases nothing (the picture covers it).
        LRESULT CALLBACK childProc(HWND hwnd,UINT msg,WPARAM wParam,LPARAM lParam)
        {
          switch (msg)
          {
            case WM_NCHITTEST:   return HTTRANSPARENT;
            case WM_ERASEBKGND:  return 1;
            case WM_PAINT:       ::ValidateRect( hwnd, NULL ); return 0;
            default:             return ::DefWindowProcW( hwnd, msg, wParam, lParam );
          }
        }

        const wchar_t childClass[] = L"CowKitQrhiPresenter";

        HWND makeChild(HWND parent)
        {
          static bool registered = false;
          HINSTANCE const instance = ::GetModuleHandleW( NULL );

          if (!registered)
          {
            WNDCLASSEXW wc;
            std::memset( &wc, 0, sizeof(wc) );
            wc.cbSize = sizeof(wc);
            wc.style = CS_OWNDC;              // OpenGL wants its own DC
            wc.lpfnWndProc = childProc;
            wc.hInstance = instance;
            wc.hCursor = NULL;                // the parent's cursor shows (HTTRANSPARENT)
            wc.lpszClassName = childClass;
            registered = ::RegisterClassExW( &wc ) != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
          }

          RECT client;
          ::GetClientRect( parent, &client );

          // the parent paints nothing over it (the picture was all its client area paints)
          const LONG_PTR style = ::GetWindowLongPtrW( parent, GWL_STYLE );
          if (!(style & WS_CLIPCHILDREN))
            ::SetWindowLongPtrW( parent, GWL_STYLE, style | WS_CLIPCHILDREN );

          return ::CreateWindowExW( WS_EX_NOPARENTNOTIFY, childClass, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                    0, 0, client.right > 1 ? client.right : 1, client.bottom > 1 ? client.bottom : 1,
                                    parent, NULL, instance, NULL );
        }
#endif

        // the quad: position (0..1, top-left first) and texture coordinate, two triangles
        const float quad[] =
        {
          0.f, 0.f,  0.f, 0.f,
          0.f, 1.f,  0.f, 1.f,
          1.f, 0.f,  1.f, 0.f,
          1.f, 0.f,  1.f, 0.f,
          0.f, 1.f,  0.f, 1.f,
          1.f, 1.f,  1.f, 1.f
        };

        class QrhiPresenter : public Presenter
        {
        public:

          QrhiPresenter(QWindow* w,void* c) : window( w ), child( c ) {}

          ~QrhiPresenter() override
          {
            pipeline.reset();
            srb.reset();
            sampler.reset();
            texture.reset();
            ubuf.reset();
            vbuf.reset();
            rpDesc.reset();
            swapChain.reset();
#ifndef Q_OS_WIN
            QWindow* const parent = window->parent();
#endif
            delete window;   // the QWindow: on Windows a foreign one, the HWND is destroyed below
#ifndef Q_OS_WIN
            delete parent;   // the foreign wrapper of the program's window (the window itself stays)
#else
            if (child)
              ::DestroyWindow( static_cast<HWND>(child) );
#endif
          }

          bool create(std::string& why)
          {
            QRhi* const rhi = device().rhi.get();

            swapChain.reset( rhi->newSwapChain() );
            swapChain->setWindow( window );
            swapChain->setFlags( QRhiSwapChain::NoVSync );   // as Direct3D 9's D3DPRESENT_INTERVAL_IMMEDIATE
            rpDesc.reset( swapChain->newCompatibleRenderPassDescriptor() );
            swapChain->setRenderPassDescriptor( rpDesc.get() );

            if (!swapChain->createOrResize())
            {
              why = "no swap chain on the window";
              return false;
            }

            vbuf.reset( rhi->newBuffer( QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(quad) ) );
            ubuf.reset( rhi->newBuffer( QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 64 ) );
            sampler.reset( rhi->newSampler( QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None,
                                            QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge ) );

            if (!vbuf->create() || !ubuf->create() || !sampler->create())
            {
              why = "no buffers";
              return false;
            }

            pendingVertices = true;
            return true;
          }

          Result present(const Image& image) override
          {
            QRhi* const rhi = device().rhi.get();

            if (!rhi || !image.pixels || image.width <= 0 || image.height <= 0)
              return Result::Failed;

            // the picture's window as big as the image, at the top left of the program's client area
            const QSize size( image.width, image.height );
#ifdef Q_OS_WIN
            {
              RECT r;
              HWND const hwnd = static_cast<HWND>(child);

              if (::GetClientRect( hwnd, &r ) && (r.right != image.width || r.bottom != image.height))
                ::SetWindowPos( hwnd, NULL, 0, 0, image.width, image.height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE );
            }
#else
            if (window->size() != size)
              window->setGeometry( 0, 0, image.width, image.height );
#endif
            const QSize surface( swapChain->surfacePixelSize() );

            if (surface.isEmpty())
              return Result::Ok;   // minimized: nothing to show

            if (swapChain->currentPixelSize() != surface && !swapChain->createOrResize())
              return Result::Failed;

            QRhi::FrameOpResult begun = rhi->beginFrame( swapChain.get() );

            if (begun == QRhi::FrameOpSwapChainOutOfDate)
            {
              if (!swapChain->createOrResize())
                return Result::Failed;

              begun = rhi->beginFrame( swapChain.get() );
            }

            if (begun == QRhi::FrameOpDeviceLost)
              return Result::DeviceLost;

            if (begun != QRhi::FrameOpSuccess)
              return Result::Failed;

            QRhiResourceUpdateBatch* const updates = rhi->nextResourceUpdateBatch();

            if (pendingVertices)
            {
              updates->uploadStaticBuffer( vbuf.get(), quad );

              // 0..1 with y down to clip space, corrected for the back-end (Vulkan's y, OpenGL's depth)
              QMatrix4x4 mvp( rhi->clipSpaceCorrMatrix() );
              mvp.ortho( 0.f, 1.f, 1.f, 0.f, -1.f, 1.f );
              updates->updateDynamicBuffer( ubuf.get(), 0, 64, mvp.constData() );

              pendingVertices = false;
            }

            if (!texture || texture->pixelSize() != size)
            {
              if (!makeTexture( size ))
              {
                rhi->endFrame( swapChain.get() );
                updates->release();
                return Result::Failed;
              }
            }

            upload( updates, image );

            QRhiCommandBuffer* const cb = swapChain->currentFrameCommandBuffer();
            const QSize target( swapChain->currentPixelSize() );

            cb->beginPass( swapChain->currentFrameRenderTarget(), Qt::black, { 1.0f, 0 }, updates );
            cb->setGraphicsPipeline( pipeline.get() );
            cb->setViewport( QRhiViewport( 0, 0, float(target.width()), float(target.height()) ) );
            cb->setShaderResources();

            const QRhiCommandBuffer::VertexInput input( vbuf.get(), 0 );
            cb->setVertexInput( 0, 1, &input );
            cb->draw( 6 );
            cb->endPass();

            const QRhi::FrameOpResult ended = rhi->endFrame( swapChain.get() );

            if (ended == QRhi::FrameOpDeviceLost)
              return Result::DeviceLost;

            return ended == QRhi::FrameOpSuccess || ended == QRhi::FrameOpSwapChainOutOfDate ? Result::Ok : Result::Failed;
          }

        private:

          bool makeTexture(const QSize& size)
          {
            QRhi* const rhi = device().rhi.get();

            // 0x00RRGGBB in memory is B, G, R, x: BGRA8 as it is; where that is not there, RGBA8 and the bytes
            // swapped on upload
            // (COWKIT_QRHI_RGBA8=1: RGBA8 even so, to test that path)
            bgra = rhi->isTextureFormatSupported( QRhiTexture::BGRA8 ) && !qEnvironmentVariableIntValue( "COWKIT_QRHI_RGBA8" );

            pipeline.reset();
            srb.reset();
            texture.reset( rhi->newTexture( bgra ? QRhiTexture::BGRA8 : QRhiTexture::RGBA8, size ) );

            if (!texture->create())
              return false;

            srb.reset( rhi->newShaderResourceBindings() );
            srb->setBindings({
              QRhiShaderResourceBinding::uniformBuffer( 0, QRhiShaderResourceBinding::VertexStage, ubuf.get() ),
              QRhiShaderResourceBinding::sampledTexture( 1, QRhiShaderResourceBinding::FragmentStage, texture.get(), sampler.get() )
            });

            if (!srb->create())
              return false;

            pipeline.reset( rhi->newGraphicsPipeline() );
            pipeline->setShaderStages({
              { QRhiShaderStage::Vertex, device().vert },
              { QRhiShaderStage::Fragment, device().frag }
            });

            QRhiVertexInputLayout layout;
            layout.setBindings({ { 4 * sizeof(float) } });
            layout.setAttributes({
              { 0, 0, QRhiVertexInputAttribute::Float2, 0 },
              { 0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof(float) }
            });

            pipeline->setVertexInputLayout( layout );
            pipeline->setShaderResourceBindings( srb.get() );
            pipeline->setRenderPassDescriptor( rpDesc.get() );

            return pipeline->create();
          }

          void upload(QRhiResourceUpdateBatch* updates,const Image& image)
          {
            const std::size_t rowBytes = std::size_t(image.width) * 4;
            QByteArray data( int(rowBytes * std::size_t(image.height)), Qt::Uninitialized );
            char* out = data.data();

            for (int y=0; y < image.height; ++y)
            {
              const std::uint32_t* const row = image.pixels + std::ptrdiff_t(y) * image.stride;

              if (bgra)
              {
                std::memcpy( out, row, rowBytes );
              }
              else
              {
                std::uint32_t* const dst = reinterpret_cast<std::uint32_t*>(out);

                for (int x=0; x < image.width; ++x)
                {
                  const std::uint32_t p = row[x];   // 0x00RRGGBB -> bytes R, G, B, 0xFF
                  dst[x] = ((p >> 16) & 0xFFU) | (p & 0xFF00U) | ((p & 0xFFU) << 16) | 0xFF000000U;
                }
              }

              out += rowBytes;
            }

            QRhiTextureSubresourceUploadDescription sub( data );
            updates->uploadTexture( texture.get(), QRhiTextureUploadDescription( { 0, 0, sub } ) );
          }

          QWindow* window;
          void* child;      // Windows: the picture's own child HWND
          std::unique_ptr<QRhiSwapChain> swapChain;
          std::unique_ptr<QRhiRenderPassDescriptor> rpDesc;
          std::unique_ptr<QRhiBuffer> vbuf, ubuf;
          std::unique_ptr<QRhiSampler> sampler;
          std::unique_ptr<QRhiTexture> texture;
          std::unique_ptr<QRhiShaderResourceBindings> srb;
          std::unique_ptr<QRhiGraphicsPipeline> pipeline;
          bool pendingVertices = true;
          bool bgra = true;
        };
      }

      const char* key(const Api api)
      {
        switch (api)
        {
          case Api::D3D11:  return "d3d11";
          case Api::D3D12:  return "d3d12";
          case Api::D3D9:   return "d3d9";
          case Api::OpenGL: return "opengl";
          default:          return "";
        }
      }

      const char* displayName(const Api api)
      {
        switch (api)
        {
          case Api::D3D11:  return "Direct3D 11";
          case Api::D3D12:  return "Direct3D 12";
          case Api::D3D9:   return "Direct3D 9";
          case Api::OpenGL: return "OpenGL";
          default:          return "none";
        }
      }

      Api apiOfKey(const char* const k)
      {
        if (!k)
          return Api::None;

        const std::string s( k );

        for (const Api api : { Api::D3D11, Api::D3D12, Api::D3D9, Api::OpenGL })
        {
          if (s == key( api ))
            return api;
        }

        return Api::None;
      }

      bool built(const Api api)
      {
        switch (api)
        {
#ifdef Q_OS_WIN
          case Api::D3D11:
#if QT_VERSION >= QT_VERSION_CHECK(6,6,0)
          case Api::D3D12:
#endif
            return true;
#if defined(COWKIT_QRHI_D3D9) && defined(COWKIT_QRHI_SM3)
          case Api::D3D9:
            return true;
#endif
#endif
          case Api::OpenGL:
            return true;
          default:
            return false;
        }
      }

      bool start(const Api api,std::string& why)
      {
        Device& d = device();

        if (d.rhi)
        {
          why = "already started";
          return false;
        }

        if (!built( api ))
        {
          why = api == Api::D3D9 ? "not in this build (it needs a Qt with not_cowkit's QRhi D3D9 backend, and fxc for the shaders)"
                                 : "not in this build";
          return false;
        }

        if (!ensureApplication( why ))
          return false;

        QRhi* rhi = nullptr;

        switch (api)
        {
#ifdef Q_OS_WIN
          case Api::D3D11:
          {
            QRhiD3D11InitParams params;
            rhi = QRhi::create( QRhi::D3D11, &params );
            break;
          }
#if QT_VERSION >= QT_VERSION_CHECK(6,6,0)
          case Api::D3D12:
          {
            QRhiD3D12InitParams params;
            rhi = QRhi::create( QRhi::D3D12, &params );
            break;
          }
#endif
#if defined(COWKIT_QRHI_D3D9) && defined(COWKIT_QRHI_SM3)
          case Api::D3D9:
          {
            QRhiD3D9InitParams params;
            rhi = QRhi::create( QRhi::D3D9, &params );
            break;
          }
#endif
#endif
          case Api::OpenGL:
          {
            d.fallback.reset( QRhiGles2InitParams::newFallbackSurface() );
            QRhiGles2InitParams params;
            params.fallbackSurface = d.fallback.get();
            rhi = QRhi::create( QRhi::OpenGLES2, &params );
            break;
          }
          default:
            break;
        }

        if (!rhi)
        {
          d.fallback.reset();
          why = "QRhi::create failed (no such device or driver)";
          return false;
        }

        d.rhi.reset( rhi );
        d.api = api;
        d.vert = loadShader( qrhiPresenterVert, sizeof(qrhiPresenterVert) );
        d.frag = loadShader( qrhiPresenterFrag, sizeof(qrhiPresenterFrag) );

        if (!d.vert.isValid() || !d.frag.isValid())
        {
          stop();
          why = "the shaders could not be read";
          return false;
        }

        d.info = std::string( displayName( api ) ) + " on " + rhi->driverInfo().deviceName.constData();
        return true;
      }

      void stop()
      {
        Device& d = device();

        d.rhi.reset();
        d.fallback.reset();
        d.api = Api::None;
        d.info.clear();
        d.vert = QShader();
        d.frag = QShader();
      }

      Api started()
      {
        return device().api;
      }

      const char* info()
      {
        return device().info.c_str();
      }

      Presenter* createPresenter(void* const hwnd,std::string& why)
      {
        if (!device().rhi)
        {
          why = "not started";
          return nullptr;
        }

        if (!hwnd)
        {
          why = "no window";
          return nullptr;
        }

#ifdef Q_OS_WIN
        HWND const child = makeChild( static_cast<HWND>(hwnd) );

        if (!child)
        {
          why = "the picture's child window could not be made";
          return nullptr;
        }

        QWindow* const window = QWindow::fromWinId( WId(reinterpret_cast<quintptr>(child)) );

        if (!window)
        {
          ::DestroyWindow( child );
          why = "Qt could not take the window (QWindow::fromWinId)";
          return nullptr;
        }
#else
        // (elsewhere, only to check this file: a Qt window inside the program's)
        void* const child = nullptr;
        QWindow* const parent = QWindow::fromWinId( WId(reinterpret_cast<quintptr>(hwnd)) );
        QWindow* const window = new QWindow( parent );
        window->setFlag( Qt::WindowTransparentForInput );
#endif

        switch (device().api)
        {
          case Api::OpenGL: window->setSurfaceType( QSurface::OpenGLSurface ); break;
#if QT_VERSION >= QT_VERSION_CHECK(6,1,0)
          case Api::D3D11:
          case Api::D3D12:
          case Api::D3D9:   window->setSurfaceType( QSurface::Direct3DSurface ); break;
#endif
          default: break;
        }

#ifndef Q_OS_WIN
        window->setGeometry( 0, 0, 1, 1 );
        window->show();
#endif
        std::unique_ptr<QrhiPresenter> presenter( new QrhiPresenter( window, child ) );

        if (!presenter->create( why ))
          return nullptr;

        return presenter.release();
      }
    }
  }
}
