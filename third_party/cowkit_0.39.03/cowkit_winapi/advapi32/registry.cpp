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
// The registry (CowKit 0.38.09): one text file, $XDG_CONFIG_HOME/yours/registry (YOURS_REGISTRY: another one), a line for
// each value.  Written when a key is closed.  Asking for what Windows keeps there of its own finds nothing.
#include "../core/state.h"
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <winreg.h>
using namespace yours;
namespace {
struct Value {
    std::wstring name;
    DWORD type{};
    std::vector<BYTE> data;
};
struct Key {
    std::wstring path; // as it was first written
    std::map<std::wstring, Value> values;
};
struct Registry {
    std::mutex lock;
    std::map<std::wstring, Key> keys; // by the path in small letters
    std::map<HKEY, std::wstring> open;
    uintptr_t serial = 0xf0000000;
    bool loaded{}, changed{};
};
Registry &registry() {
    static auto r = new Registry;
    return *r;
}
std::wstring small(std::wstring s) {
    for (auto &c : s)
        c = wchar_t(std::towlower(wint_t(c)));
    return s;
}
std::string file() {
    if (auto own = std::getenv("YOURS_REGISTRY"))
        return own;
    auto base = std::getenv("XDG_CONFIG_HOME"), home = std::getenv("HOME");
    return (base && *base ? std::string(base) : std::string(home ? home : ".") + "/.config") + "/yours/registry";
}
std::string utf(const std::wstring &w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string u(size_t(n), 0);
    if (n)
        WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), &u[0], n, nullptr, nullptr);
    return u;
}
std::string escaped(const std::wstring &w) {
    std::string s;
    for (char c : utf(w))
        if (c == '\t' || c == '\n' || c == '%') {
            char t[4];
            std::snprintf(t, sizeof t, "%%%02x", unsigned(c));
            s += t;
        } else
            s += c;
    return s;
}
std::wstring plain(const std::string &s) {
    std::string u;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == '%' && i + 2 < s.size()) {
            u += char(std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else
            u += s[i];
    return wideName(u);
}
void load(Registry &r) {
    if (r.loaded)
        return;
    r.loaded = true;
    std::ifstream f(file());
    std::wstring at;
    for (std::string l; std::getline(f, l);) {
        std::istringstream s(l);
        std::string what, a, b, c;
        std::getline(s, what, '\t');
        std::getline(s, a, '\t');
        std::getline(s, b, '\t');
        std::getline(s, c, '\t');
        if (what == "K") {
            auto p = plain(a);
            at = small(p);
            r.keys[at].path = p;
        } else if (what == "V" && !at.empty()) {
            Value v;
            v.name = plain(a);
            v.type = DWORD(std::strtoul(b.c_str(), nullptr, 10));
            for (size_t i = 0; i + 1 < c.size(); i += 2)
                v.data.push_back(BYTE(std::strtol(c.substr(i, 2).c_str(), nullptr, 16)));
            r.keys[at].values[small(v.name)] = v;
        }
    }
}
void save(Registry &r) {
    if (!r.changed)
        return;
    r.changed = false;
    const std::filesystem::path to = file(), beside = to.string() + ".new";
    std::error_code e;
    if (to.has_parent_path())
        std::filesystem::create_directories(to.parent_path(), e);
    {
        std::ofstream f(beside);
        for (auto &k : r.keys) {
            f << "K\t" << escaped(k.second.path) << '\n';
            for (auto &v : k.second.values) {
                f << "V\t" << escaped(v.second.name) << '\t' << v.second.type << '\t';
                char t[3];
                for (auto b : v.second.data) {
                    std::snprintf(t, sizeof t, "%02x", b);
                    f << t;
                }
                f << '\n';
            }
        }
        if (!f.good())
            return;
    }
    std::filesystem::rename(beside, to, e);
}
bool pathOf(Registry &r, HKEY k, LPCWSTR sub, std::wstring &out) {
    static const std::pair<HKEY, const wchar_t *> roots[]{{HKEY_CLASSES_ROOT, L"HKCR"}, {HKEY_CURRENT_USER, L"HKCU"}, {HKEY_LOCAL_MACHINE, L"HKLM"}, {HKEY_USERS, L"HKU"}};
    out.clear();
    for (auto &x : roots)
        if (x.first == k)
            out = x.second;
    if (out.empty()) {
        auto i = r.open.find(k);
        if (i == r.open.end())
            return false;
        out = i->second;
    }
    if (sub && *sub)
        out += L"\\" + std::wstring(sub);
    while (out.size() > 1 && out.back() == L'\\')
        out.pop_back();
    return true;
}
Key *find(Registry &r, HKEY k, LPCWSTR sub = nullptr) {
    std::wstring p;
    if (!pathOf(r, k, sub, p))
        return nullptr;
    auto i = r.keys.find(small(p));
    return i == r.keys.end() ? nullptr : &i->second;
}
bool under(const std::wstring &key, const std::wstring &p) { return key.size() > p.size() && !key.compare(0, p.size(), p) && key[p.size()] == L'\\'; }
// Texts are 16 bits a letter for Windows' programs, but ours have wchar_t of their own: kept as the program gave them
LONG give(const Value &v, LPDWORD type, LPBYTE to, LPDWORD size) {
    if (type)
        *type = v.type;
    if (!size)
        return to ? ERROR_INVALID_PARAMETER : ERROR_SUCCESS;
    const auto room = *size;
    *size = DWORD(v.data.size());
    if (!to)
        return ERROR_SUCCESS;
    if (room < v.data.size())
        return ERROR_MORE_DATA;
    std::memcpy(to, v.data.data(), v.data.size());
    return ERROR_SUCCESS;
}
} // namespace
#define WITH_REGISTRY \
    auto &r = registry(); \
    std::lock_guard<std::mutex> hold(r.lock); \
    load(r);
LONG RegCreateKeyExW(HKEY k, LPCWSTR sub, DWORD, LPWSTR, DWORD, REGSAM, SECURITY_ATTRIBUTES *, PHKEY out, LPDWORD how) {
    WITH_REGISTRY
    std::wstring p;
    if (!out || !pathOf(r, k, sub, p))
        return ERROR_INVALID_HANDLE;
    const bool there = r.keys.count(small(p)) != 0;
    if (!there) { // and those above it
        for (size_t at = p.find(L'\\'); at != p.npos; at = p.find(L'\\', at + 1))
            if (auto up = p.substr(0, at); !r.keys.count(small(up)))
                r.keys[small(up)].path = up;
        r.keys[small(p)].path = p;
        r.changed = true;
    }
    if (how)
        *how = there ? REG_OPENED_EXISTING_KEY : REG_CREATED_NEW_KEY;
    *out = HKEY(++r.serial);
    r.open[*out] = p;
    return ERROR_SUCCESS;
}
LONG RegOpenKeyExW(HKEY k, LPCWSTR sub, DWORD, REGSAM, PHKEY out) {
    WITH_REGISTRY
    std::wstring p;
    if (!out || !pathOf(r, k, sub, p))
        return ERROR_INVALID_HANDLE;
    if (p.find(L'\\') != p.npos && !r.keys.count(small(p)))
        return ERROR_FILE_NOT_FOUND;
    *out = HKEY(++r.serial);
    r.open[*out] = p;
    return ERROR_SUCCESS;
}
LONG RegCloseKey(HKEY k) {
    WITH_REGISTRY
    save(r);
    return r.open.erase(k) || uintptr_t(k) >> 31 ? ERROR_SUCCESS : ERROR_INVALID_HANDLE;
}
LONG RegQueryValueExW(HKEY k, LPCWSTR name, LPDWORD, LPDWORD type, LPBYTE to, LPDWORD size) {
    WITH_REGISTRY
    auto x = find(r, k);
    auto v = x ? x->values.find(small(name ? name : L"")) : std::map<std::wstring, Value>::iterator();
    return !x || v == x->values.end() ? ERROR_FILE_NOT_FOUND : give(v->second, type, to, size);
}
LONG RegSetValueExW(HKEY k, LPCWSTR name, DWORD, DWORD type, const BYTE *data, DWORD size) {
    WITH_REGISTRY
    auto x = find(r, k);
    if (!x)
        return ERROR_INVALID_HANDLE;
    Value v{name ? name : L"", type, {}};
    if (data)
        v.data.assign(data, data + size);
    x->values[small(v.name)] = v;
    r.changed = true;
    return ERROR_SUCCESS;
}
LONG RegDeleteValueW(HKEY k, LPCWSTR name) {
    WITH_REGISTRY
    auto x = find(r, k);
    if (!x || !x->values.erase(small(name ? name : L"")))
        return ERROR_FILE_NOT_FOUND;
    r.changed = true;
    return ERROR_SUCCESS;
}
static LONG removeKey(HKEY k, LPCWSTR sub, bool all) {
    WITH_REGISTRY
    std::wstring p;
    if (!pathOf(r, k, sub, p))
        return ERROR_INVALID_HANDLE;
    p = small(p);
    auto i = r.keys.find(p);
    if (i == r.keys.end())
        return ERROR_FILE_NOT_FOUND;
    for (auto n = r.keys.begin(); n != r.keys.end();)
        if (under(n->first, p)) {
            if (!all)
                return ERROR_ACCESS_DENIED;
            n = r.keys.erase(n);
        } else
            ++n;
    r.keys.erase(p);
    r.changed = true;
    save(r);
    return ERROR_SUCCESS;
}
LONG RegDeleteKeyW(HKEY k, LPCWSTR sub) { return removeKey(k, sub, false); }
DWORD SHDeleteKeyW(HKEY k, LPCWSTR sub) { return DWORD(removeKey(k, sub, true)); }
LONG RegEnumValueW(HKEY k, DWORD i, LPWSTR name, LPDWORD room, LPDWORD, LPDWORD type, LPBYTE to, LPDWORD size) {
    WITH_REGISTRY
    auto x = find(r, k);
    if (!x || i >= x->values.size())
        return ERROR_NO_MORE_ITEMS;
    auto v = x->values.begin();
    std::advance(v, i);
    if (!name || !room || *room <= v->second.name.size())
        return ERROR_MORE_DATA;
    lstrcpynW(name, v->second.name.c_str(), int(*room));
    *room = DWORD(v->second.name.size());
    return give(v->second, type, to, size);
}
LONG RegEnumKeyExW(HKEY k, DWORD i, LPWSTR name, LPDWORD room, LPDWORD, LPWSTR, LPDWORD, FILETIME *) {
    WITH_REGISTRY
    std::wstring p;
    if (!pathOf(r, k, nullptr, p))
        return ERROR_INVALID_HANDLE;
    const auto low = small(p);
    for (auto &x : r.keys)
        if (under(x.first, low) && x.first.find(L'\\', low.size() + 1) == x.first.npos && !i--) {
            auto s = x.second.path.substr(p.size() + 1);
            if (!name || !room || *room <= s.size())
                return ERROR_MORE_DATA;
            lstrcpynW(name, s.c_str(), int(*room));
            *room = DWORD(s.size());
            return ERROR_SUCCESS;
        }
    return ERROR_NO_MORE_ITEMS;
}
