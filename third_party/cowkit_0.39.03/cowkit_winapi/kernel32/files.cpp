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
// Files, folders and their dates (CowKit 0.38.09).  A name may be /home/x or Z:\home\x; one that is not there as it is
// written is looked for without regard to capitals, as Windows' programs expect.
#include "../core/state.h"
#include <cerrno>
#include <chrono>
#include <cstring>
#include <ctime>
#include <cwctype>
#include <fcntl.h>
#include <filesystem>
#include <fnmatch.h>
#include <mutex>
#include <sys/stat.h>
#include <unistd.h>
namespace fs = std::filesystem;
namespace yours {
extern bool drives;
__attribute__((weak)) bool drives = false;
std::wstring wideName(const std::string &u) {
    std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, u.data(), int(u.size()), nullptr, 0)), 0);
    if (!w.empty())
        MultiByteToWideChar(CP_UTF8, 0, u.data(), int(u.size()), &w[0], int(w.size()));
    return w;
}
std::string systemPath(LPCWSTR name) {
    if (!name)
        return {};
    if (std::iswalpha(wint_t(name[0])) && name[1] == L':') // one drive, the root
        name += 2;
    int n = WideCharToMultiByte(CP_UTF8, 0, name, -1, nullptr, 0, nullptr, nullptr);
    std::string u(size_t(std::max(n, 1)), 0);
    WideCharToMultiByte(CP_UTF8, 0, name, -1, &u[0], n, nullptr, nullptr);
    u.resize(u.size() - 1);
    std::replace(u.begin(), u.end(), '\\', '/');
    struct stat st;
    if (u.empty() || !::lstat(u.c_str(), &st))
        return u;
    // piece by piece; from the first one that is not there at all, as given
    std::string done = u[0] == '/' ? "/" : "";
    for (size_t at = u[0] == '/' ? 1 : 0; at < u.size();) {
        auto end = std::min(u.find('/', at), u.size());
        auto piece = u.substr(at, end - at);
        if (!piece.empty() && ::lstat((done + piece).c_str(), &st)) {
            std::error_code e;
            bool found = false;
            auto want = wideName(piece);
            for (auto &x : fs::directory_iterator(done.empty() ? "." : done, e))
                if (!lstrcmpiW(wideName(x.path().filename().string()).c_str(), want.c_str())) {
                    piece = x.path().filename().string();
                    found = true;
                    break;
                }
            if (!found)
                return done + u.substr(at);
        }
        done += piece;
        if (end < u.size())
            done += '/';
        at = end + 1;
    }
    return done;
}
std::wstring shownPath(const std::string &path) {
    auto w = wideName(path);
    if (drives) {
        std::replace(w.begin(), w.end(), L'/', L'\\');
        if (!w.empty() && w[0] == L'\\')
            w.insert(0, L"Z:");
    }
    return w;
}
DWORD givePath(const std::wstring &w, LPWSTR to, DWORD room) { // as GetFullPathNameW counts
    if (!to || room <= w.size())
        return DWORD(w.size() + 1);
    std::copy_n(w.c_str(), w.size() + 1, to);
    return DWORD(w.size());
}
namespace {
struct Search {
    std::vector<WIN32_FIND_DATAW> found;
    size_t at{};
};
std::mutex gate;
std::map<HANDLE, std::shared_ptr<Search>> searches;
std::map<HANDLE, int> files; // open ones
uintptr_t serial = 0xc00000;
int fileOf(HANDLE h) {
    std::lock_guard<std::mutex> hold(gate);
    auto i = files.find(h);
    if (i == files.end()) {
        error = ERROR_INVALID_HANDLE;
        return -1;
    }
    return i->second;
}
DWORD reason() {
    switch (errno) {
    case ENOENT: return ERROR_FILE_NOT_FOUND;
    case ENOTDIR: return ERROR_PATH_NOT_FOUND;
    case EEXIST: return ERROR_FILE_EXISTS;
    case ENOSPC: return 112;
    case EMFILE: case ENFILE: return 4;
    }
    return ERROR_ACCESS_DENIED;
}
// 100 ns since 1601
constexpr int64_t begin1601 = 11644473600ll;
FILETIME stamp(const timespec &t) {
    auto v = uint64_t((int64_t(t.tv_sec) + begin1601) * 10000000 + t.tv_nsec / 100);
    return {DWORD(v), DWORD(v >> 32)};
}
template <class T> void describe(const struct stat &st, const std::string &name, T &d) {
    DWORD a = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : 0;
    auto cut = name.rfind('/');
    auto last = cut == name.npos ? name : name.substr(cut + 1);
    if (last.size() > 1 && last[0] == '.' && last != "..")
        a |= FILE_ATTRIBUTE_HIDDEN;
    if (!(st.st_mode & S_IWUSR))
        a |= FILE_ATTRIBUTE_READONLY;
    d.dwFileAttributes = a ? a : FILE_ATTRIBUTE_NORMAL;
#ifdef __APPLE__
    d.ftCreationTime = d.ftLastWriteTime = stamp(st.st_mtimespec);
    d.ftLastAccessTime = stamp(st.st_atimespec);
#else
    d.ftCreationTime = d.ftLastWriteTime = stamp(st.st_mtim);
    d.ftLastAccessTime = stamp(st.st_atim);
#endif
    d.nFileSizeHigh = DWORD(uint64_t(st.st_size) >> 32);
    d.nFileSizeLow = DWORD(st.st_size);
}
SYSTEMTIME fields(const std::tm &t, int ms) {
    return {WORD(t.tm_year + 1900), WORD(t.tm_mon + 1), WORD(t.tm_wday), WORD(t.tm_mday), WORD(t.tm_hour), WORD(t.tm_min), WORD(t.tm_sec), WORD(ms)};
}
SYSTEMTIME now(bool local) {
    timespec t{};
    clock_gettime(CLOCK_REALTIME, &t);
    std::tm f{};
    local ? localtime_r(&t.tv_sec, &f) : gmtime_r(&t.tv_sec, &f);
    return fields(f, int(t.tv_nsec / 1000000));
}
} // namespace
BOOL closeFile(HANDLE h) {
    std::lock_guard<std::mutex> hold(gate);
    auto i = files.find(h);
    if (i == files.end())
        return FALSE;
    ::close(i->second);
    files.erase(i);
    return TRUE;
}
} // namespace yours
using namespace yours;
HANDLE CreateFileW(LPCWSTR name, DWORD access, DWORD, SECURITY_ATTRIBUTES *, DWORD how, DWORD, HANDLE) {
    if (name && !std::wcsncmp(name, L"\\\\.\\", 4)) {
        missing("CreateFileW: pipes and devices");
        error = ERROR_NOT_SUPPORTED;
        return INVALID_HANDLE_VALUE;
    }
    auto path = systemPath(name);
    const bool reads = access & (GENERIC_READ | GENERIC_ALL), writes = access & (GENERIC_WRITE | GENERIC_ALL);
    int flags = (reads && writes ? O_RDWR : writes ? O_WRONLY : O_RDONLY) | O_CLOEXEC;
    struct stat st;
    const bool there = !path.empty() && !::stat(path.c_str(), &st);
    if (there && S_ISDIR(st.st_mode)) {
        error = ERROR_ACCESS_DENIED;
        return INVALID_HANDLE_VALUE;
    }
    switch (how) {
    case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
    case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
    case OPEN_ALWAYS: flags |= O_CREAT; break;
    case OPEN_EXISTING: break;
    case TRUNCATE_EXISTING: flags |= O_TRUNC; break;
    default: error = ERROR_INVALID_PARAMETER; return INVALID_HANDLE_VALUE;
    }
    int fd = path.empty() ? (errno = ENOENT, -1) : ::open(path.c_str(), flags, 0666);
    if (fd < 0) {
        error = reason();
        return INVALID_HANDLE_VALUE;
    }
    error = there && (how == CREATE_ALWAYS || how == OPEN_ALWAYS) ? ERROR_ALREADY_EXISTS : 0;
    std::lock_guard<std::mutex> hold(gate);
    auto h = HANDLE(serial += 4);
    files[h] = fd;
    return h;
}
BOOL ReadFile(HANDLE h, LPVOID to, DWORD n, LPDWORD got, LPOVERLAPPED) {
    if (got)
        *got = 0;
    int fd = fileOf(h);
    if (fd < 0)
        return FALSE;
    DWORD all = 0;
    while (all < n) {
        auto r = ::read(fd, static_cast<char *>(to) + all, n - all);
        if (r < 0 && errno == EINTR)
            continue;
        if (r < 0) {
            error = reason();
            return FALSE;
        }
        if (!r)
            break;
        all += DWORD(r);
    }
    if (got)
        *got = all;
    return TRUE;
}
BOOL WriteFile(HANDLE h, const void *from, DWORD n, LPDWORD put, LPOVERLAPPED) {
    if (put)
        *put = 0;
    int fd = fileOf(h);
    if (fd < 0)
        return FALSE;
    DWORD all = 0;
    while (all < n) {
        auto r = ::write(fd, static_cast<const char *>(from) + all, n - all);
        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0) {
            error = reason();
            return FALSE;
        }
        all += DWORD(r);
    }
    if (put)
        *put = all;
    return TRUE;
}
DWORD GetFileSize(HANDLE h, LPDWORD high) {
    int fd = fileOf(h);
    struct stat st;
    if (fd < 0 || ::fstat(fd, &st))
        return INVALID_FILE_SIZE;
    if (high)
        *high = DWORD(uint64_t(st.st_size) >> 32);
    error = 0;
    return DWORD(st.st_size);
}
DWORD SetFilePointer(HANDLE h, LONG low, LONG *high, DWORD from) {
    int fd = fileOf(h);
    if (fd < 0)
        return INVALID_SET_FILE_POINTER;
    off_t to = high ? off_t(uint64_t(uint32_t(*high)) << 32 | uint32_t(low)) : off_t(low);
    auto r = ::lseek(fd, to, from == FILE_BEGIN ? SEEK_SET : from == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (r < 0) {
        error = 131; // ERROR_NEGATIVE_SEEK
        return INVALID_SET_FILE_POINTER;
    }
    if (high)
        *high = LONG(uint64_t(r) >> 32);
    error = 0;
    return DWORD(r);
}
BOOL SetEndOfFile(HANDLE h) {
    int fd = fileOf(h);
    return fd >= 0 && !::ftruncate(fd, ::lseek(fd, 0, SEEK_CUR));
}
BOOL FlushFileBuffers(HANDLE h) {
    int fd = fileOf(h);
    return fd >= 0 && !::fsync(fd);
}
BOOL DeleteFileW(LPCWSTR name) {
    if (!::unlink(systemPath(name).c_str()))
        return TRUE;
    error = reason();
    return FALSE;
}
BOOL MoveFileW(LPCWSTR a, LPCWSTR b) {
    auto to = systemPath(b);
    struct stat st;
    if (!::lstat(to.c_str(), &st)) {
        error = ERROR_ALREADY_EXISTS;
        return FALSE;
    }
    std::error_code e;
    fs::rename(systemPath(a), to, e);
    if (e)
        error = ERROR_ACCESS_DENIED;
    return !e;
}
BOOL CopyFileW(LPCWSTR a, LPCWSTR b, BOOL onlyNew) {
    std::error_code e;
    bool done = fs::copy_file(systemPath(a), systemPath(b), onlyNew ? fs::copy_options::none : fs::copy_options::overwrite_existing, e);
    if (!done)
        error = e == std::errc::file_exists ? ERROR_FILE_EXISTS : ERROR_FILE_NOT_FOUND;
    return done;
}
BOOL CreateDirectoryW(LPCWSTR name, SECURITY_ATTRIBUTES *) {
    if (!name || !*name) {
        error = ERROR_PATH_NOT_FOUND;
        return FALSE;
    }
    if (!::mkdir(systemPath(name).c_str(), 0777))
        return TRUE;
    error = errno == EEXIST ? ERROR_ALREADY_EXISTS : ERROR_PATH_NOT_FOUND;
    return FALSE;
}
DWORD GetFileAttributesW(LPCWSTR name) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    return GetFileAttributesExW(name, GetFileExInfoStandard, &d) ? d.dwFileAttributes : INVALID_FILE_ATTRIBUTES;
}
DWORD GetFileAttributesA(LPCSTR name) { return GetFileAttributesW(name ? wideName(name).c_str() : nullptr); }
BOOL GetFileAttributesExW(LPCWSTR name, GET_FILEEX_INFO_LEVELS, LPVOID out) {
    struct stat st;
    auto path = systemPath(name);
    if (path.empty() || !out || ::stat(path.c_str(), &st)) {
        error = ERROR_FILE_NOT_FOUND;
        return FALSE;
    }
    while (path.size() > 1 && path.back() == '/')
        path.pop_back();
    describe(st, path, *static_cast<WIN32_FILE_ATTRIBUTE_DATA *>(out));
    return TRUE;
}
HANDLE FindFirstFileW(LPCWSTR name, WIN32_FIND_DATAW *out) {
    if (!name || !out) {
        error = ERROR_INVALID_PARAMETER;
        return INVALID_HANDLE_VALUE;
    }
    std::wstring all = name;
    auto cut = all.find_last_of(L"\\/");
    auto folder = cut == all.npos ? std::string(".") : systemPath(all.substr(0, cut + 1).c_str());
    auto mask = cut == all.npos ? all : all.substr(cut + 1);
    if (mask == L"*.*") // Windows: also the names without a dot
        mask = L"*";
    int n = WideCharToMultiByte(CP_UTF8, 0, mask.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string want(size_t(std::max(1, n)), 0);
    WideCharToMultiByte(CP_UTF8, 0, mask.c_str(), -1, &want[0], n, nullptr, nullptr);
    auto s = std::make_shared<Search>();
    std::vector<std::string> names{".", ".."};
    std::error_code e;
    for (auto &x : fs::directory_iterator(folder.empty() ? "." : folder, e))
        names.push_back(x.path().filename().string());
    if (e) {
        error = ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    std::sort(names.begin() + 2, names.end());
    for (auto &x : names) {
        struct stat st;
        if (::fnmatch(want.c_str(), x.c_str(), FNM_NOESCAPE | FNM_CASEFOLD) || ::stat((folder + "/" + x).c_str(), &st))
            continue;
        WIN32_FIND_DATAW d{};
        describe(st, x, d);
        lstrcpynW(d.cFileName, wideName(x).c_str(), 260);
        s->found.push_back(d);
    }
    if (s->found.empty()) {
        error = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    *out = s->found[s->at++];
    std::lock_guard<std::mutex> hold(gate);
    auto h = HANDLE(serial += 4);
    searches[h] = s;
    return h;
}
BOOL FindNextFileW(HANDLE h, WIN32_FIND_DATAW *out) {
    std::lock_guard<std::mutex> hold(gate);
    auto i = searches.find(h);
    if (i == searches.end() || !out) {
        error = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    if (i->second->at >= i->second->found.size()) {
        error = ERROR_NO_MORE_FILES;
        return FALSE;
    }
    *out = i->second->found[i->second->at++];
    return TRUE;
}
BOOL FindClose(HANDLE h) {
    std::lock_guard<std::mutex> hold(gate);
    return searches.erase(h) != 0;
}
// ---- names
DWORD GetFullPathNameW(LPCWSTR name, DWORD room, LPWSTR to, LPWSTR *last) {
    if (!name || !*name)
        return 0;
    std::error_code e;
    auto full = fs::absolute(fs::path(systemPath(name)), e).lexically_normal().string();
    if (e)
        return 0;
    auto w = shownPath(full);
    auto n = givePath(w, to, room);
    if (last && n == w.size()) {
        auto at = w.find_last_of(L"\\/");
        *last = at == w.npos || at + 1 == w.size() ? nullptr : to + at + 1;
    }
    return n;
}
DWORD GetFullPathNameA(LPCSTR name, DWORD room, LPSTR to, LPSTR *last) {
    std::vector<wchar_t> w(4096);
    auto n = GetFullPathNameW(name ? wideName(name).c_str() : nullptr, DWORD(w.size()), w.data(), nullptr);
    if (!n || n >= w.size())
        return 0;
    int u = WideCharToMultiByte(CP_ACP, 0, w.data(), -1, nullptr, 0, nullptr, nullptr);
    if (!to || int(room) < u)
        return DWORD(u);
    WideCharToMultiByte(CP_ACP, 0, w.data(), -1, to, int(room), nullptr, nullptr);
    if (last) {
        auto cut = std::string(to).find_last_of("\\/");
        *last = cut == std::string::npos ? to : to + cut + 1;
    }
    return DWORD(u - 1);
}
DWORD GetLongPathNameW(LPCWSTR name, LPWSTR to, DWORD room) {
    struct stat st;
    auto path = systemPath(name);
    if (path.empty() || ::stat(path.c_str(), &st)) {
        error = ERROR_FILE_NOT_FOUND;
        return 0;
    }
    return givePath(name[0] && name[1] == L':' ? shownPath(path) : drives ? shownPath(path) : wideName(path), to, room);
}
DWORD GetTempPathW(DWORD room, LPWSTR to) {
    std::error_code e;
    auto p = fs::temp_directory_path(e).string();
    if (p.empty() || p.back() != '/')
        p += '/';
    return givePath(shownPath(p), to, room);
}
DWORD GetCurrentDirectoryW(DWORD room, LPWSTR to) {
    std::error_code e;
    return givePath(shownPath(fs::current_path(e).string()), to, room);
}
BOOL SetCurrentDirectoryW(LPCWSTR name) {
    std::error_code e;
    fs::current_path(systemPath(name), e);
    if (e)
        error = ERROR_PATH_NOT_FOUND;
    return !e;
}
DWORD GetModuleFileNameW(HMODULE m, LPWSTR out, DWORD n) {
    std::error_code e;
    auto p = fs::read_symlink("/proc/self/exe", e);
    if (m > HMODULE(1) || e || !out || !n)
        return 0;
    auto w = shownPath(p.string());
    const DWORD some = std::min<DWORD>(DWORD(w.size()), n - 1);
    std::copy_n(w.c_str(), some, out);
    out[some] = 0;
    if (some < w.size()) {
        error = ERROR_INSUFFICIENT_BUFFER;
        return n;
    }
    return some;
}
// ---- dates
BOOL FileTimeToSystemTime(const FILETIME *f, SYSTEMTIME *s) {
    if (!f || !s)
        return FALSE;
    auto v = uint64_t(f->dwHighDateTime) << 32 | f->dwLowDateTime;
    auto t = time_t(int64_t(v / 10000000) - begin1601);
    std::tm d{};
    if (!gmtime_r(&t, &d))
        return FALSE;
    *s = fields(d, int(v / 10000 % 1000));
    return TRUE;
}
BOOL SystemTimeToFileTime(const SYSTEMTIME *s, FILETIME *f) {
    if (!s || !f)
        return FALSE;
    std::tm d{};
    d.tm_year = s->wYear - 1900;
    d.tm_mon = s->wMonth - 1;
    d.tm_mday = s->wDay;
    d.tm_hour = s->wHour;
    d.tm_min = s->wMinute;
    d.tm_sec = s->wSecond;
    *f = stamp({timegm(&d), long(s->wMilliseconds) * 1000000});
    return TRUE;
}
BOOL SystemTimeToTzSpecificLocalTime(const void *zone, const SYSTEMTIME *s, SYSTEMTIME *local) {
    if (zone)
        missing("SystemTimeToTzSpecificLocalTime with a time zone");
    FILETIME f;
    if (!local || !SystemTimeToFileTime(s, &f))
        return FALSE;
    auto t = time_t(int64_t((uint64_t(f.dwHighDateTime) << 32 | f.dwLowDateTime) / 10000000) - begin1601);
    std::tm d{};
    localtime_r(&t, &d);
    *local = fields(d, s->wMilliseconds);
    return TRUE;
}
void GetLocalTime(SYSTEMTIME *s) { *s = now(true); }
void GetSystemTime(SYSTEMTIME *s) { *s = now(false); }
UINT GetTempFileNameW(LPCWSTR folder, LPCWSTR head, UINT number, LPWSTR to) {
    static UINT next = UINT(::getpid()) * 16;
    std::wstring h = std::wstring(head ? head : L"").substr(0, 3);
    for (int tries = 0; to && tries < 65536; ++tries) {
        const UINT n = number ? number & 0xffff : ++next & 0xffff ? next & 0xffff : 1;
        wchar_t digits[8];
        std::swprintf(digits, 8, L"%X", n);
        std::wstring name = folder ? folder : L".";
        const wchar_t slash = name.find(L'\\') != name.npos ? L'\\' : L'/';
        if (!name.empty() && name.back() != L'\\' && name.back() != L'/')
            name += slash;
        name += h + digits + L".tmp";
        if (name.size() >= MAX_PATH)
            break;
        std::copy_n(name.c_str(), name.size() + 1, to);
        if (number)
            return n;
        auto f = CreateFileW(to, GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            CloseHandle(f);
            return n;
        }
        if (error != ERROR_FILE_EXISTS)
            break;
    }
    return 0;
}
BOOL RemoveDirectoryW(LPCWSTR name) {
    if (!::rmdir(systemPath(name).c_str()))
        return TRUE;
    error = reason();
    return FALSE;
}
