// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// macOS, ARC. Hosts own the CAMetalLayer and update drawableSize in physical pixels.
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include "../backend.h"
#include "../frame.h"
#include <memory>
#include <climits>

namespace win32rhi::metal {
namespace {
id<MTLDevice> gpu;
id<MTLCommandQueue> commands;
id<MTLRenderPipelineState> pipeline;
std::string description;
constexpr char shader[]=R"msl(
#include <metal_stdlib>
using namespace metal;
vertex float4 triangle(uint i [[vertex_id]]) {
    float2 p=float2((i<<1)&2, i&2);
    return float4(p*2.0-1.0,0.0,1.0);
}
fragment float4 sampleDib(float4 pos [[position]], texture2d<float, access::read> image [[texture(0)]],
                          constant uint4& params [[buffer(0)]]) {
    uint2 xy=uint2(pos.xy);
    if (any(xy>=params.xy)) {
        uint c=params.z;
        return float4(float3((c>>16)&255u,(c>>8)&255u,c&255u)/255.0f,1.0f);
    }
    uint2 size=uint2(image.get_width(),image.get_height());
    uint2 t=((xy*2u+1u)*size)/(2u*params.xy);
    return float4(image.read(t).rgb,1.0f);
}
)msl";
class View final : public Presenter {
    CAMetalLayer* layer;
    id<MTLTexture> picture;
    bool refresh=true;
public:
    explicit View(CAMetalLayer* surface):layer(surface),picture(nil) {}
    Result render(id<MTLTexture> target,id<CAMetalDrawable> drawable,const Image& img,
                  int w,int h,const Rect* dirty,int n,uint32_t fill) {
        if (!detail::valid(img,w,h,dirty,n) || !img.pixels || !target ||
            uint64_t(w)*2*img.width>UINT32_MAX || uint64_t(h)*2*img.height>UINT32_MAX)
            return Result::Failed;
        const NSUInteger iw=NSUInteger(img.width), ih=NSUInteger(img.height);
        if (!picture || picture.width!=iw || picture.height!=ih) {
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                          width:iw height:ih mipmapped:NO];
            desc.usage=MTLTextureUsageShaderRead;
            // Default storage is appropriate on both discrete and unified-memory Macs.
            picture=[gpu newTextureWithDescriptor:desc];
            if (!picture) return Result::Failed;
            refresh=true;
        }
        const Rect all{0,0,img.width,img.height};
        if (refresh || n<0) { dirty=&all; n=1; }
        refresh=true;
        for (int i=0;i<n;++i) {
            auto r=dirty[i];
            if (!detail::clip(img,r.x,r.y,r.w,r.h)) continue;
            const auto region=MTLRegionMake2D(NSUInteger(r.x),NSUInteger(r.y),NSUInteger(r.w),NSUInteger(r.h));
            const auto* row=img.pixels+size_t(r.y)*size_t(img.stride)+size_t(r.x);
            [picture replaceRegion:region mipmapLevel:0 withBytes:row bytesPerRow:NSUInteger(img.stride)*4];
        }
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture=target;
        pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction=MTLStoreActionStore;
        id<MTLCommandBuffer> cb=[commands commandBuffer];
        id<MTLRenderCommandEncoder> encoder=[cb renderCommandEncoderWithDescriptor:pass];
        if (!encoder) return Result::Failed;
        const uint32_t params[]={uint32_t(w),uint32_t(h),fill,0};
        [encoder setRenderPipelineState:pipeline];
        [encoder setFragmentTexture:picture atIndex:0];
        [encoder setFragmentBytes:params length:sizeof(params) atIndex:0];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
        if (drawable) [cb presentDrawable:drawable];
        [cb commit];
        [cb waitUntilCompleted];
        if (cb.status!=MTLCommandBufferStatusCompleted) {
            if (cb.error.code==MTLCommandBufferErrorDeviceRemoved) return Result::DeviceLost;
            return Result::Failed;
        }
        refresh=false;
        return Result::Ok;
    }
    Result present(const Image& img,int w,int h,const Rect* dirty,int n,uint32_t fill) override {
        @autoreleasepool {
            const auto size=layer.drawableSize;
            if (!img.pixels || img.width<=0 || img.height<=0 || size.width<=0 || size.height<=0) {
                refresh=true; return Result::Ok;
            }
            if (size.width!=last.width || size.height!=last.height) refresh=true;
            last=size;
            if (!detail::valid(img,w,h,dirty,n)) return Result::Failed;
            id<CAMetalDrawable> drawable=[layer nextDrawable];
            if (!drawable) { refresh=true; return Result::Failed; }
            return render(drawable.texture,drawable,img,w,h,dirty,n,fill);
        }
    }
private:
    CGSize last{};
};
}
void stop() { pipeline=nil; commands=nil; gpu=nil; description.clear(); }
bool start(bool,std::string& why) {
    @autoreleasepool {
        gpu=MTLCreateSystemDefaultDevice();
        commands=[gpu newCommandQueue];
        if (!commands) { why="no default Metal device/queue"; stop(); return false; }
        NSError* error=nil;
        id<MTLLibrary> lib=[gpu newLibraryWithSource:[NSString stringWithUTF8String:shader] options:nil error:&error];
        if (lib) {
            auto pd=[[MTLRenderPipelineDescriptor alloc] init];
            pd.vertexFunction=[lib newFunctionWithName:@"triangle"];
            pd.fragmentFunction=[lib newFunctionWithName:@"sampleDib"];
            pd.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
            pipeline=[gpu newRenderPipelineStateWithDescriptor:pd error:&error];
        }
        if (!pipeline) {
            why=error ? error.localizedDescription.UTF8String : "no Metal pipeline";
            stop(); return false;
        }
        description=std::string("Metal on ")+gpu.name.UTF8String;
        return true;
    }
}
const char* info() { return description.c_str(); }
Presenter* createPresenter(void* target,std::string& why) {
    CAMetalLayer* layer=(__bridge CAMetalLayer*)target;
    if (!gpu || ![layer isKindOfClass:[CAMetalLayer class]] ||
        (layer.device && layer.device.registryID!=gpu.registryID) ||
        layer.pixelFormat!=MTLPixelFormatBGRA8Unorm) {
        why="expected BGRA8Unorm CAMetalLayer on the default Metal device";
        return nullptr;
    }
    layer.device=gpu;
    return new View(layer);
}
#ifdef COWKIT_METAL_TEST
bool testPixels() {
    View view(nil);
    auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
              width:128 height:96 mipmapped:NO];
    desc.usage=MTLTextureUsageRenderTarget;
    desc.storageMode=MTLStorageModePrivate;
    id<MTLTexture> out=[gpu newTextureWithDescriptor:desc];
    id<MTLBuffer> buffer=[gpu newBufferWithLength:128*96*4 options:MTLResourceStorageModeShared];
    if (!out || !buffer) return false;
    uint32_t data[]={0xff0000,0xff00,0xff,0,0xffffff,0,0xffff00,0};
    const Image img{data,3,2,4};
    const Rect change{-1,-1,2,2};
    for (int frame=0;frame<2;++frame) {
        if (frame) data[0]=data[1]=0;
        if (view.render(out,nil,img,96,64,&change,frame?1:-1,0xff00ff)!=Result::Ok) return false;
        id<MTLCommandBuffer> cmd=[commands commandBuffer];
        id<MTLBlitCommandEncoder> blit=[cmd blitCommandEncoder];
        [blit copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
            sourceSize:MTLSizeMake(128,96,1) toBuffer:buffer destinationOffset:0
            destinationBytesPerRow:512 destinationBytesPerImage:512*96];
        [blit endEncoding];
        [cmd commit];
        [cmd waitUntilCompleted];
        if (cmd.status!=MTLCommandBufferStatusCompleted) return false;
        const auto* pixels=static_cast<const uint32_t*>(buffer.contents);
        for (int y=0;y<96;++y) for (int x=0;x<128;++x) {
            const int i=y/32*4+x/32;
            const uint32_t expected=(x>=96 || y>=64) ? 0xff00ffu : (i==1 ? 0xff00u : data[i]);
            if (pixels[y*128+x]!=(0xff000000u|expected)) return false;
        }
    }
    return true;
}
#endif
}
