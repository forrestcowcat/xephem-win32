/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
// Modules and their resources (CowKit 0.38.09).  A module is a file of resources: a Windows DLL or program (its .rsrc
// section; no code of it ever runs), or a .res file as rc and windres write it.  The program's own .res is linked into it:
// cowkit_winapi_rc() in cowkit_winapi.cmake.
#include "resources.h"
#include <cstring>
#include <map>
#include <cwctype>
#include <fstream>
#include <iterator>
extern "C" {
extern const unsigned char yours_rc_begin[] __attribute__((weak));
extern const unsigned char yours_rc_end[] __attribute__((weak));
}
namespace yours {
namespace {
struct Module {
    std::vector<unsigned char> bytes;
    std::vector<Resource> all;
};
std::map<HMODULE, std::shared_ptr<Module>> modules;
uint32_t u16(const unsigned char *p) { return p[0] | uint32_t(p[1]) << 8; }
uint32_t u32(const unsigned char *p) { return u16(p) | u16(p + 2) << 16; }
std::wstring upper(std::wstring s) {
    for (auto &c : s)
        c = wchar_t(std::towupper(wint_t(c)));
    return s;
}
std::wstring numbered(uint32_t n) { return L"#" + std::to_wstring(n); }
std::wstring key(LPCWSTR s) {
    if (IS_INTRESOURCE(s))
        return numbered(uint32_t(uintptr_t(s)));
    return s[0] == L'#' ? std::wstring(s) : upper(s);
}
bool parseRes(const unsigned char *p, size_t n, std::vector<Resource> &out) {
    for (size_t at = 0; at + 32 <= n;) {
        const size_t size = u32(p + at), head = u32(p + at + 4);
        if (head < 32 || head > n - at || size > n - at - head)
            return false;
        size_t q = at + 8;
        auto name = [&] {
            if (u16(p + q) == 0xffff) {
                q += 4;
                return numbered(u16(p + q - 2));
            }
            std::wstring s;
            while (q + 2 <= at + head && u16(p + q))
                s += wchar_t(u16(p + q)), q += 2;
            q += 2;
            return upper(s);
        };
        Resource r;
        r.type = name();
        r.name = name();
        q = (q + 3) & ~size_t(3);
        r.language = q + 8 <= at + head ? u16(p + q + 6) : 0;
        r.data = p + at + head;
        r.size = size;
        if (r.type != L"#0")
            out.push_back(r);
        at += (head + size + 3) & ~size_t(3);
    }
    return true;
}
bool parsePe(const unsigned char *p, size_t n, std::vector<Resource> &out) {
    if (n < 64)
        return false;
    const size_t pe = u32(p + 60);
    if (pe > n || n - pe < 24 || std::memcmp(p + pe, "PE\0\0", 4))
        return false;
    const size_t sections = u16(p + pe + 6), opt = pe + 24, table = opt + u16(p + pe + 20);
    if (table > n || (n - table) / 40 < sections || table - opt < 128)
        return false;
    const bool wide = u16(p + opt) == 0x20b;
    const size_t dir = opt + (wide ? 112 : 96) + 16;
    if (dir + 8 > table)
        return false;
    const size_t rva = u32(p + dir);
    auto at = [&](size_t v, size_t want) -> const unsigned char * { // an address in memory to one in the file
        for (size_t i = 0; i < sections; ++i) {
            auto s = p + table + i * 40;
            const size_t from = u32(s + 12), raw = u32(s + 16), file = u32(s + 20);
            if (v >= from && v - from < raw && want <= raw - (v - from) && file <= n && raw <= n - file)
                return p + file + (v - from);
        }
        return nullptr;
    };
    if (!rva)
        return true;
    // three levels: type, name, language
    std::function<void(size_t, int, Resource)> walk = [&](size_t off, int level, Resource r) {
        auto d = at(rva + off, 16);
        if (!d)
            return;
        const size_t count = u16(d + 12) + u16(d + 14);
        d = at(rva + off + 16, count * 8);
        if (!d || level > 2)
            return;
        for (size_t i = 0; i < count; ++i) {
            const uint32_t id = u32(d + i * 8), to = u32(d + i * 8 + 4);
            std::wstring name = numbered(id & 0xffff);
            if (id & 0x80000000u) {
                name.clear();
                auto s = at(rva + (id & 0x7fffffff), 2);
                const size_t len = s ? u16(s) : 0;
                s = s ? at(rva + (id & 0x7fffffff) + 2, len * 2) : nullptr;
                for (size_t k = 0; s && k < len; ++k)
                    name += wchar_t(u16(s + k * 2));
                name = upper(name);
            }
            auto x = r;
            (level == 0 ? x.type : x.name) = level < 2 ? name : x.name;
            if (level == 2)
                x.language = id;
            if (to & 0x80000000u)
                walk(to & 0x7fffffff, level + 1, x);
            else if (auto leaf = at(rva + to, 16)) {
                x.size = u32(leaf + 4);
                x.data = at(u32(leaf), x.size);
                if (x.data)
                    out.push_back(x);
            }
        }
    };
    walk(0, 0, {});
    return true;
}
Module *module(HMODULE m) {
    if (!m)
        m = HMODULE(1);
    auto i = modules.find(m);
    if (i != modules.end())
        return i->second.get();
    if (m != HMODULE(1))
        return nullptr;
    auto own = std::make_shared<Module>();
    if (yours_rc_begin && yours_rc_end)
        parseRes(yours_rc_begin, size_t(yours_rc_end - yours_rc_begin), own->all);
    modules[m] = own;
    return own.get();
}
} // namespace
const Resource *resource(HMODULE m, LPCWSTR name, LPCWSTR type) {
    auto of = module(m);
    if (!of) {
        error = ERROR_INVALID_HANDLE;
        return nullptr;
    }
    const auto t = key(type), n = key(name);
    bool any = false;
    for (auto &r : of->all) {
        any |= r.type == t;
        if (r.type == t && r.name == n)
            return &r;
    }
    error = any ? ERROR_RESOURCE_NAME_NOT_FOUND : ERROR_RESOURCE_TYPE_NOT_FOUND;
    return nullptr;
}
} // namespace yours
using namespace yours;
HMODULE LoadLibraryW(LPCWSTR name) {
    auto path = systemPath(name);
    std::ifstream f(path, std::ios::binary);
    if (path.empty() || !f || path.find('/') == path.npos) { // Windows' own DLLs are not here: programs have to do without
        error = ERROR_MOD_NOT_FOUND;
        return nullptr;
    }
    auto m = std::make_shared<Module>();
    m->bytes.assign(std::istreambuf_iterator<char>(f), {});
    auto p = m->bytes.data();
    auto n = m->bytes.size();
    const bool good = n > 32 && (p[0] == 'M' && p[1] == 'Z' ? parsePe(p, n, m->all) : u32(p) == 0 && u32(p + 4) == 32 && parseRes(p, n, m->all));
    if (!good) {
        error = 193; // ERROR_BAD_EXE_FORMAT
        return nullptr;
    }
    static uintptr_t serial = 0x100;
    auto h = HMODULE(serial += 16);
    modules[h] = m;
    return h;
}
BOOL FreeLibrary(HMODULE m) { return m == HMODULE(1) || modules.erase(m) != 0; }
FARPROC GetProcAddress(HMODULE, LPCSTR) { // no code in a module
    error = 127;
    return nullptr;
}
HRSRC FindResourceW(HMODULE m, LPCWSTR name, LPCWSTR type) { return HRSRC(const_cast<Resource *>(resource(m, name, type))); }
HGLOBAL LoadResource(HMODULE, HRSRC r) { return HGLOBAL(r); }
LPVOID LockResource(HGLOBAL g) {
    auto r = reinterpret_cast<const Resource *>(g);
    return r ? const_cast<unsigned char *>(r->data) : nullptr;
}
DWORD SizeofResource(HMODULE, HRSRC r) { return r ? DWORD(reinterpret_cast<const Resource *>(r)->size) : 0; }
int LoadStringW(HINSTANCE m, UINT id, LPWSTR to, int room) {
    auto r = resource(m, MAKEINTRESOURCEW((id >> 4) + 1), RT_STRING); // sixteen in one
    if (!r || !to || room <= 0) {
        if (!room)
            missing("LoadStringW that gives the address of the text");
        if (to && room > 0)
            *to = 0;
        return 0;
    }
    auto p = r->data, end = r->data + r->size;
    for (UINT k = id & 15; k && p + 2 <= end; --k)
        p += 2 + size_t(u16(p)) * 2;
    int n = p + 2 <= end ? int(u16(p)) : 0;
    n = std::min({n, room - 1, int((end - p) / 2 - 1)});
    n = std::max(n, 0);
    for (int k = 0; k < n; ++k)
        to[k] = wchar_t(u16(p + 2 + k * 2));
    to[n] = 0;
    return n;
}
// ---- versions.  The program's own, or a file's
static const Resource *versionOf(LPCWSTR name, HMODULE &opened) {
    wchar_t own[4096];
    opened = nullptr;
    if (GetModuleFileNameW(nullptr, own, 4096) && systemPath(own) == systemPath(name))
        return resource(nullptr, MAKEINTRESOURCEW(1), RT_VERSION);
    opened = LoadLibraryW(name);
    return opened ? resource(opened, MAKEINTRESOURCEW(1), RT_VERSION) : nullptr;
}
DWORD GetFileVersionInfoSizeW(LPCWSTR name, LPDWORD zero) {
    HMODULE m;
    auto r = versionOf(name, m);
    DWORD n = r ? DWORD(r->size) : 0;
    if (m)
        FreeLibrary(m);
    if (zero)
        *zero = 0;
    return n;
}
BOOL GetFileVersionInfoW(LPCWSTR name, DWORD, DWORD room, LPVOID to) {
    HMODULE m;
    auto r = versionOf(name, m);
    if (r && to)
        std::memcpy(to, r->data, std::min<size_t>(room, r->size));
    if (m)
        FreeLibrary(m);
    return r && to;
}
// A block: its length, that of its value, 1 for a text, its name, the value, its own blocks; each from a multiple of four
BOOL VerQueryValueW(LPCVOID data, LPCWSTR what, LPVOID *out, PUINT size) {
    auto top = static_cast<const unsigned char *>(data);
    if (!top || !out || !size || !what)
        return FALSE;
    std::wstring path = what;
    size_t at = 0, end = u16(top);
    for (size_t from = 0;;) {
        Reader r(top + at, end - at);
        r.word();
        const size_t length = r.word();
        const bool text = r.word() == 1;
        r.text();
        auto even = [&] { return at + ((size_t(r.p - r.begin) + 3) & ~size_t(3)); };
        const size_t value = even();
        while (from < path.size() && path[from] == L'\\')
            ++from;
        if (from >= path.size()) {
            if (value > end)
                return FALSE;
            if (!text) {
                *out = const_cast<unsigned char *>(top + value);
                *size = UINT(length);
                return TRUE;
            }
            // our letters are wider than the file's: the text is kept here for as long as the program runs
            static std::map<std::wstring, std::wstring> kept;
            auto words = Reader(top + value, end - value).text();
            auto &one = kept.emplace(words, words).first->second;
            *out = &one[0];
            *size = UINT(one.size() + 1);
            return TRUE;
        }
        const auto next = std::min(path.find(L'\\', from), path.size());
        const auto name = path.substr(from, next - from);
        from = next;
        size_t child = (value + length * (text ? 2 : 1) + 3) & ~size_t(3);
        bool found = false;
        while (child + 6 < end) {
            const size_t n = u16(top + child);
            if (!n || child + n > end)
                return FALSE;
            Reader c(top + child + 6, n - 6);
            if (!lstrcmpiW(c.text().c_str(), name.c_str())) {
                at = child;
                end = child + n;
                found = true;
                break;
            }
            child = (child + n + 3) & ~size_t(3);
        }
        if (!found)
            return FALSE;
    }
}
