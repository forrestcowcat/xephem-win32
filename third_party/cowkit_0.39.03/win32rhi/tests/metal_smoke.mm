// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#import <QuartzCore/CAMetalLayer.h>
#include "../win32rhi.h"
#include <cstdio>
#include <memory>
namespace win32rhi::metal { bool testPixels(); }
int main() {
    using namespace win32rhi;
    @autoreleasepool {
        std::string why;
        if (!start(apiOfKey("metal"),false,why)) { std::puts(why.c_str()); return 1; }
        std::puts(info());
        CAMetalLayer* surface=[CAMetalLayer layer];
        surface.pixelFormat=MTLPixelFormatBGRA8Unorm;
        std::unique_ptr<Presenter> p(createPresenter((__bridge void*)surface,why));
        const bool ok=p && started()==Api::Metal && metal::testPixels();
        p.reset();
        stop();
        std::printf("Metal offscreen %s %s\n",ok?"PASS":"FAIL",why.c_str());
        return ok ? 0 : 1;
    }
}
