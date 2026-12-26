// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#pragma once
#include "win32rhi.h"
#include <cstddef>
namespace win32rhi::detail {
// Called for nonempty images. D3D11 row pitch is a UINT in bytes.
inline bool valid(const Image& img, int w, int h, const Rect* dirty, int count) {
    return w > 0 && h > 0 && (count <= 0 || dirty) &&
        img.stride >= img.width && img.width > 0 && img.height > 0 &&
        static_cast<uint32_t>(img.stride) <= UINT32_MAX / sizeof(uint32_t) &&
        static_cast<std::size_t>(img.height) <= SIZE_MAX / sizeof(uint32_t) /
            static_cast<std::size_t>(img.stride);
}
inline bool clip(const Image& img, int& x, int& y, int& w, int& h) {
    if (w <= 0 || h <= 0 || x >= img.width || y >= img.height) return false;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (w > img.width - x) w = img.width - x;
    if (h > img.height - y) h = img.height - y;
    return w > 0 && h > 0;
}
}
