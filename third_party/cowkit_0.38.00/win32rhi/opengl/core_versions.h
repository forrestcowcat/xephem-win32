// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#pragma once
#include <string>
namespace win32rhi::opengl {
struct CoreVersion {
    int major, minor;
    const char* name;
    bool accepts(int m, int n) const {
        return m > major || (m == major && n >= minor);
    }
};
inline constexpr CoreVersion versions[] = {
    {4,6,"4.6"}, {4,5,"4.5"}, {4,4,"4.4"}, {4,3,"4.3"},
    {4,2,"4.2"}, {4,1,"4.1"}, {4,0,"4.0"}, {3,3,"3.3"}
};
template<class Attempt>
bool negotiate(const std::string& request, Attempt attempt, std::string& why)
{
    why.clear();
    bool tried = false;
    for (const auto& v : versions) {
        if (request != "auto" && request != v.name) continue;
        tried = true;
        std::string error;
        if (attempt(v, error)) { why.clear(); return true; }
        if (!why.empty()) why += ", ";
        why += v.name;
        why += ": " + error;
    }
    if (!tried) why = "COWKIT_GL_VERSION must be auto, 4.0 through 4.6, 3.3 or 2.1"; // 0.37.35.01: + 2.1 (rhi_opengl.cpp)
    return false;
}
}
