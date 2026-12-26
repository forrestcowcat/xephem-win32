// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#include "../opengl/core_versions.h"
#include "../frame.h"
#include <cstdio>
#include <climits>
#include <initializer_list>
#define CHECK(expr) do { if (!(expr)) { std::printf("FAIL line %d\n", __LINE__); return 1; } } while(false)
int main() {
    using namespace win32rhi;
    using namespace opengl;
    std::string why;
    for (int target = 0; target <= 8; ++target) {
        int calls = 0;
        const bool ok = negotiate("auto", [&](CoreVersion v, std::string& err) {
            err = "unavailable";
            const int index = calls++;
            return v.major == (index == 7 ? 3 : 4) && v.minor == (index == 7 ? 3 : 6-index) &&
                   index == target;
        }, why);
        CHECK(ok == (target < 8) && why.empty() == ok && calls == (ok ? target+1 : 8));
    }
    for (const auto& expected : versions) {
        int calls = 0;
        CHECK(!negotiate(expected.name, [&](CoreVersion v, std::string&) {
            calls += (std::string(v.name) == expected.name ? 1 : 10);
            return false;
        }, why));
        CHECK(calls == 1 && !why.empty());
        CHECK(expected.accepts(4,6) && !expected.accepts(3,2));
    }
    CHECK(!negotiate("4.7", [](CoreVersion, std::string&) { return true; }, why));
    uint32_t pixels[8]{};
    Image image{pixels,3,2,4};
    CHECK(detail::valid(image,1,1,nullptr,-1));
    CHECK(!detail::valid(image,1,1,nullptr,1));
    CHECK(!detail::valid(image,0,1,nullptr,0));
    image.stride = 2;
    CHECK(!detail::valid(image,1,1,nullptr,0));
    for (int x0 : {INT_MIN,-2,-1,0,1,2,3,INT_MAX})
    for (int y0 : {INT_MIN,-1,0,1,2,INT_MAX})
    for (int w0 : {INT_MIN,-1,0,1,2,INT_MAX})
    for (int h0 : {INT_MIN,-1,0,1,2,INT_MAX}) {
        int x=x0, y=y0, w=w0, h=h0;
        const bool ok = detail::clip(image,x,y,w,h);
        bool any = false;
        for(int i=0;i<3;++i) for(int j=0;j<2;++j) {
            const bool in = i>=x0 && j>=y0 && i<int64_t(x0)+w0 && j<int64_t(y0)+h0;
            any |= in;
            CHECK(in == (ok && i>=x && j>=y && i<x+w && j<y+h));
        }
        CHECK(any == ok);
    }
    std::puts("Core negotiation, frame validation and 1728 clip cases PASS");
}
