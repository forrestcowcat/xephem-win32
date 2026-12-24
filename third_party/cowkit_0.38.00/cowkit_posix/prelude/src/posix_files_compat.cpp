/*
 * CowKit posix_compat -- POSIX directory, regex, passwd and user-id functions
 * for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 *
 * Standard C++ only: std::filesystem (dirent, realpath, getcwd), std::regex
 * (regex), std::this_thread (sleep), std::mt19937 (drand48); from the C
 * runtime _dupenv_s / getenv (passwd, setenv) and _putenv_s (setenv). No Win32 calls in this
 * file (those are in posix_win32_compat.cpp).
 */
#include <dirent.h>
#include <regex.h>
#include <pwd.h>
#include <unistd.h>
#include <libgen.h>
#include <errno.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <new>
#include <regex>
#include <string>
#include <map>     /* qt3b_m5_02: cowkit_getenv */
#include <mutex>   /* qt3b_m5_02: cowkit_getenv */
#include <system_error>
#include <thread>
#include <chrono>
#include <random>

/* After the standard headers: its getcwd() macro is for the callers' code. */
#include <cowkit_posix_prelude.h>

namespace fs = std::filesystem;

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (MinGW-w64): MinGW-w64 has opendir / readdir / closedir / rewinddir (its own <dirent.h> and library) */
#if !(defined(__MINGW32__) && defined(__GNUC__))   /* 0.37.39.00: MinGW-w64 itself, not MSVC with -D__MINGW32__ */
/* ---------------------------------------------------------------- dirent */

struct cowkit_DIR {
    fs::path path;
    fs::directory_iterator it;
    int dots = 0;          /* 0: "." next, 1: ".." next, 2: real entries */
    dirent entry{};
};

static void cowkit_open_iterator(cowkit_DIR *d)
{
    std::error_code ec;
    d->it = fs::directory_iterator(d->path, fs::directory_options::skip_permission_denied, ec);
    if (ec)
        d->it = fs::directory_iterator();
    d->dots = 0;
}

static dirent *cowkit_fill(cowkit_DIR *d, const std::string &name, unsigned char type)
{
    if (name.size() > COWKIT_NAME_MAX)
        return nullptr;
    std::memset(&d->entry, 0, sizeof d->entry);
    d->entry.d_reclen = static_cast<unsigned short>(sizeof(dirent));
    d->entry.d_type = type;
    std::memcpy(d->entry.d_name, name.c_str(), name.size() + 1);
    return &d->entry;
}

extern "C" DIR *opendir(const char *name)
{
    if (name == nullptr || *name == '\0')
        return nullptr;
    std::error_code ec;
    fs::path p(name);
    if (!fs::is_directory(p, ec))
        return nullptr;
    cowkit_DIR *d = new (std::nothrow) cowkit_DIR;
    if (d == nullptr)
        return nullptr;
    d->path = p;
    cowkit_open_iterator(d);
    return d;
}

extern "C" struct dirent *readdir(DIR *d)
{
    if (d == nullptr)
        return nullptr;
    if (d->dots == 0) { d->dots = 1; return cowkit_fill(d, ".", DT_DIR); }
    if (d->dots == 1) { d->dots = 2; return cowkit_fill(d, "..", DT_DIR); }
    const fs::directory_iterator end;
    while (d->it != end) {
        const fs::directory_entry &e = *d->it;
        std::string name;
        bool ok = true;
        try {
            name = e.path().filename().string();   /* ANSI code page, like fopen */
        } catch (...) {
            ok = false;                            /* name not representable: skip it */
        }
        std::error_code ec;
        unsigned char type = DT_UNKNOWN;
        if (e.is_directory(ec)) type = DT_DIR;
        else if (e.is_regular_file(ec)) type = DT_REG;
        d->it.increment(ec);
        if (ec)
            d->it = fs::directory_iterator();
        if (ok) {
            dirent *r = cowkit_fill(d, name, type);
            if (r != nullptr)
                return r;
        }
    }
    return nullptr;
}

extern "C" int closedir(DIR *d)
{
    if (d == nullptr)
        return -1;
    delete d;
    return 0;
}

extern "C" void rewinddir(DIR *d)
{
    if (d != nullptr)
        cowkit_open_iterator(d);
}

#endif   /* not MinGW-w64 */

/* ----------------------------------------------------------------- regex */

namespace {
struct CowkitRegex {
    std::regex re;
};
}

extern "C" int regcomp(regex_t *preg, const char *pattern, int cflags)
{
    if (preg == nullptr || pattern == nullptr)
        return REG_BADPAT;
    preg->re_nsub = 0;
    preg->cowkit_impl = nullptr;
    preg->cowkit_flags = cflags;
    auto syntax = (cflags & REG_EXTENDED) ? std::regex::extended : std::regex::basic;
    if (cflags & REG_ICASE) syntax |= std::regex::icase;
    if (cflags & REG_NOSUB) syntax |= std::regex::nosubs;
    try {
        CowkitRegex *r = new CowkitRegex{std::regex(pattern, syntax)};
        preg->re_nsub = r->re.mark_count();
        preg->cowkit_impl = r;
        return 0;
    } catch (const std::regex_error &) {
        return REG_BADPAT;
    } catch (const std::bad_alloc &) {
        return REG_ESPACE;
    }
}

extern "C" int regexec(const regex_t *preg, const char *string, size_t nmatch,
                       regmatch_t pmatch[], int eflags)
{
    if (preg == nullptr || preg->cowkit_impl == nullptr || string == nullptr)
        return REG_BADPAT;
    const CowkitRegex *r = static_cast<const CowkitRegex *>(preg->cowkit_impl);
    auto flags = std::regex_constants::match_default;
    if (eflags & REG_NOTBOL) flags |= std::regex_constants::match_not_bol;
    if (eflags & REG_NOTEOL) flags |= std::regex_constants::match_not_eol;
    try {
        std::cmatch m;
        if (!std::regex_search(string, m, r->re, flags))
            return REG_NOMATCH;
        if (!(preg->cowkit_flags & REG_NOSUB) && pmatch != nullptr) {
            for (size_t i = 0; i < nmatch; ++i) {
                if (i < m.size() && m[i].matched) {
                    pmatch[i].rm_so = static_cast<regoff_t>(m.position(i));
                    pmatch[i].rm_eo = static_cast<regoff_t>(m.position(i) + m.length(i));
                } else {
                    pmatch[i].rm_so = -1;
                    pmatch[i].rm_eo = -1;
                }
            }
        }
        return 0;
    } catch (...) {
        return REG_ESPACE;
    }
}

extern "C" void regfree(regex_t *preg)
{
    if (preg == nullptr)
        return;
    delete static_cast<CowkitRegex *>(preg->cowkit_impl);
    preg->cowkit_impl = nullptr;
}

extern "C" size_t regerror(int errcode, const regex_t *, char *errbuf, size_t errbuf_size)
{
    const char *msg = errcode == REG_NOMATCH ? "regexec() failed to match"
                    : errcode == REG_ESPACE  ? "out of memory"
                    : errcode == REG_BADPAT  ? "invalid regular expression"
                    : "unknown regex error";
    size_t len = std::strlen(msg) + 1;
    if (errbuf != nullptr && errbuf_size > 0) {
        size_t n = len < errbuf_size ? len : errbuf_size;
        std::memcpy(errbuf, msg, n - 1);
        errbuf[n - 1] = '\0';
    }
    return len;
}

/* ---------------------------------------------------------------- passwd */

namespace {
// Synthetic identity for the single Windows user. Not a Windows access token.
constexpr uid_t cowkit_user_id = 1000;
struct CowkitPasswd {
    std::string name, dir;
    char empty[1] = {'\0'};
    char shell[8] = "cmd.exe";
    passwd pw{};
};

/* An environment variable: true and its value when it is set (also when set
   to ""), false when it is not.  MSVC: _dupenv_s, its getenv without warning
   C4996 (m45_05, requested by Forrest Cowcat); elsewhere std::getenv. */
bool cowkit_env_get(const char *var, std::string &value)
{
#ifdef _MSC_VER
    char *buf = nullptr;
    size_t len = 0;
    if (_dupenv_s(&buf, &len, var) != 0 || buf == nullptr)
        return false;
    value.assign(buf);
    std::free(buf);
    return true;
#else
    const char *v = std::getenv(var);
    if (v == nullptr)
        return false;
    value.assign(v);
    return true;
#endif
}


std::string cowkit_env(const char *var)
{
    std::string v;
    cowkit_env_get(var, v);
    return v;
}

passwd *cowkit_current_user()
{
    thread_local CowkitPasswd u;
    u.name = cowkit_env("USERNAME");
    u.dir = cowkit_env("HOME");
    if (u.dir.empty())
        u.dir = cowkit_env("USERPROFILE");
    u.pw.pw_name = u.name.data();
    u.pw.pw_passwd = u.empty;
    u.pw.pw_uid = cowkit_user_id;
    u.pw.pw_gid = 0;
    u.pw.pw_age = u.empty;
    u.pw.pw_comment = u.empty;
    u.pw.pw_gecos = u.name.data();
    u.pw.pw_dir = u.dir.data();
    u.pw.pw_shell = u.shell;
    return &u.pw;
}
}

/* [patched] qt3b_m5_02, requested by Forrest Cowcat: getenv and strerror for the Consed code
   under MSVC (cowkit_posix_prelude.h maps the calls here; MSVC C4996).
   cowkit_getenv: getenv's contract -- a pointer to the value, or NULL; the pointer stays valid
   until the same variable is asked for again.  The values live in a table that only grows.
   cowkit_strerror: strerror_s into one buffer per thread.
   [patched] CowKit 0.37.3 (Consed qt3b_m5_04), requested by Forrest Cowcat: moved out of the
   anonymous namespace above, where 0.37.2 had put them by mistake (they had internal linkage, so
   consed.exe could not link them: LNK2001 cowkit_getenv / cowkit_strerror, Windows 2026-12-17);
   extern "C" as the prelude declares them. */
#ifdef _MSC_VER
extern "C" char *cowkit_getenv(const char *name)
{
    static std::mutex m;
    static std::map<std::string, std::string> values;
    std::string v;
    if (name == nullptr || !cowkit_env_get(name, v))
        return nullptr;
    std::lock_guard<std::mutex> lock(m);
    std::string &slot = values[name];
    slot = v;
    return &slot[0];
}

extern "C" char *cowkit_strerror(int errnum)
{
    thread_local char buf[256];
    if (strerror_s(buf, sizeof buf, errnum) != 0)
        snprintf(buf, sizeof buf, "Unknown error %d", errnum);
    return buf;
}
#endif

extern "C" struct passwd *getpwuid(uid_t uid)
{
    return uid == cowkit_user_id ? cowkit_current_user() : nullptr;
}

extern "C" struct passwd *getpwnam(const char *name)
{
    if (name == nullptr)
        return nullptr;
    passwd *p = cowkit_current_user();
    return std::strcmp(name, p->pw_name) == 0 ? p : nullptr;
}

/* ------------------------------------------------------------- user ids */

extern "C" uid_t getuid(void) { return cowkit_user_id; }
extern "C" uid_t geteuid(void) { return cowkit_user_id; }
extern "C" gid_t getgid(void) { return 0; }
extern "C" gid_t getegid(void) { return 0; }

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (MinGW-w64): MinGW-w64 has sleep */
#if !(defined(__MINGW32__) && defined(__GNUC__))   /* 0.37.39.00: MinGW-w64 itself, not MSVC with -D__MINGW32__ */
/* ----------------------------------------------------------------- sleep */

extern "C" unsigned int (sleep)(unsigned int seconds)
{
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    return 0;
}

#endif   /* not MinGW-w64 */

/* ------------------------------------------------------------ environment */

extern "C" int setenv(const char *name, const char *value, int overwrite)
{
    if (name == nullptr || *name == '\0' || std::strchr(name, '=') != nullptr || value == nullptr) {
        errno = EINVAL;
        return -1;
    }
    std::string existing;
    if (!overwrite && cowkit_env_get(name, existing))   /* m45_05: was std::getenv (C4996) */
        return 0;
    return _putenv_s(name, value) == 0 ? 0 : -1;   /* C runtime: also updates getenv */
}

extern "C" int unsetenv(const char *name)
{
    if (name == nullptr || *name == '\0' || std::strchr(name, '=') != nullptr) {
        errno = EINVAL;
        return -1;
    }
    return _putenv_s(name, "") == 0 ? 0 : -1;      /* "" removes the variable */
}

/* ------------------------------------------------------------------ paths */

static char *cowkit_copy_out(const std::string &s, char *buf, size_t size)
{
    if (s.size() + 1 > size) {
        errno = ERANGE;
        return nullptr;
    }
    std::memcpy(buf, s.c_str(), s.size() + 1);
    return buf;
}

extern "C" char *realpath(const char *path, char *resolved)
{
    if (path == nullptr) {
        errno = EINVAL;
        return nullptr;
    }
    std::error_code ec;
    const fs::path full = fs::canonical(fs::path(path), ec);   /* must exist, as on POSIX */
    if (ec) {
        errno = ENOENT;
        return nullptr;
    }
    const std::string s = full.generic_string();              /* '/' separators */
    if (resolved == nullptr) {
        resolved = static_cast<char *>(std::malloc(s.size() + 1));
        if (resolved == nullptr) {
            errno = ENOMEM;
            return nullptr;
        }
        std::memcpy(resolved, s.c_str(), s.size() + 1);
        return resolved;
    }
    return cowkit_copy_out(s, resolved, 4096);                /* PATH_MAX on Linux */
}

extern "C" char *cowkit_getcwd(char *buf, int size)
{
    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);
    if (ec) {
        errno = ENOENT;
        return nullptr;
    }
    const std::string s = cwd.generic_string();               /* '/' separators */
    if (buf == nullptr) {                                     /* glibc / C runtime extension */
        size_t n = size > 0 ? static_cast<size_t>(size) : s.size() + 1;
        if (s.size() + 1 > n) {
            errno = ERANGE;
            return nullptr;
        }
        buf = static_cast<char *>(std::malloc(n));
        if (buf == nullptr) {
            errno = ENOMEM;
            return nullptr;
        }
        std::memcpy(buf, s.c_str(), s.size() + 1);
        return buf;
    }
    if (size <= 0) {
        errno = EINVAL;
        return nullptr;
    }
    return cowkit_copy_out(s, buf, static_cast<size_t>(size));
}

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (MinGW-w64): MinGW-w64 has basename / dirname (its own <libgen.h> and library) */
#if !(defined(__MINGW32__) && defined(__GNUC__))   /* 0.37.39.00: MinGW-w64 itself, not MSVC with -D__MINGW32__ */
static bool cowkit_is_sep(char c) { return c == '/' || c == '\\'; }

extern "C" char *basename(char *path)
{
    static char dot[] = ".";
    static char slash[] = "/";
    if (path == nullptr || *path == '\0')
        return dot;
    size_t n = std::strlen(path);
    while (n > 1 && cowkit_is_sep(path[n - 1]))               /* trailing separators */
        path[--n] = '\0';
    if (n == 1 && cowkit_is_sep(path[0]))
        return slash;
    char *p = path + n;
    while (p > path && !cowkit_is_sep(p[-1]) && !(p - path == 2 && p[-1] == ':'))
        --p;
    return *p != '\0' ? p : path;                            /* "C:/" -> "C:" */
}

extern "C" char *dirname(char *path)
{
    static char dot[] = ".";
    if (path == nullptr || *path == '\0')
        return dot;
    size_t start = (std::strlen(path) >= 2 && path[1] == ':') ? 2 : 0;   /* keep "C:" */
    size_t n = std::strlen(path);
    while (n > start + 1 && cowkit_is_sep(path[n - 1]))       /* trailing separators */
        --n;
    while (n > start && !cowkit_is_sep(path[n - 1]))          /* the last component */
        --n;
    if (n == start) {                                         /* no directory part */
        if (start == 0)
            return dot;
        path[start] = '\0';                                   /* "C:file" -> "C:" */
        return path;
    }
    while (n > start + 1 && cowkit_is_sep(path[n - 1]))       /* separators before it */
        --n;
    path[n] = '\0';
    return path;
}

#endif   /* not MinGW-w64 */

/* ---------------------------------------------------------------- drand48 */

static std::mutex cowkit_rng_mutex;

static std::mt19937 &cowkit_rng()
{
    static std::mt19937 rng(0x1234ABCDu);    /* glibc's drand48 also starts from a fixed seed */
    return rng;
}

extern "C" void srand48(long seed)
{
    std::lock_guard<std::mutex> guard(cowkit_rng_mutex);
    cowkit_rng().seed(static_cast<std::mt19937::result_type>(seed));
}

extern "C" double drand48(void)
{
    std::lock_guard<std::mutex> guard(cowkit_rng_mutex);
    return std::uniform_real_distribution<double>(0.0, 1.0)(cowkit_rng());   /* [0, 1) */
}

extern "C" long lrand48(void)
{
    std::lock_guard<std::mutex> guard(cowkit_rng_mutex);
    return static_cast<long>(cowkit_rng()() >> 1);                         /* [0, 2^31) */
}

/* --------------------------------------------------------- fork and sbrk */

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (MinGW-w64): there the function is cowkit_fork and fork() a macro for it (unistd.h):
   gcc knows fork as a built-in that returns int, and MinGW-w64's pid_t is 64 bits wide on 64-bit Windows */
#if (defined(__MINGW32__) && defined(__GNUC__))   /* 0.37.39.00: MinGW-w64 itself, not MSVC with -D__MINGW32__ */
extern "C" pid_t cowkit_fork(void)
#else
extern "C" pid_t fork(void)
#endif
{
    errno = ENOSYS;           /* "Function not implemented": NOT PORTED YET (no fork on Windows) */
    return -1;
}

extern "C" void *sbrk(intptr_t increment)
{
    static char marker;       /* a fixed address: memory "grows" by 0 between two sbrk(0) */
    if (increment != 0) {
        errno = ENOMEM;
        return reinterpret_cast<void *>(-1);
    }
    return &marker;
}
