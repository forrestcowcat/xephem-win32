/*
 * CowKit posix_compat -- the POSIX functions that need Win32, for MSVC builds:
 * processes (kill, waitpid, getppid), signals (sigaction), file locks (fcntl,
 * flock), uname, and read/close on sockets.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Threads (pthread_create ... pthread_exit) added for the tier-2 X server.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 *
 * Standard C++ cannot do any of these, so this is the one file of
 * posix_compat that calls Win32 (and Winsock). Everything else is in
 * posix_files_compat.cpp.
 */
#include <winsock2.h>
#include <windows.h>
#include <tlhelp32.h>
#include <io.h>
#include <process.h>

#include <atomic>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <cowkit_posix_prelude.h>
#include <pthread.h>
#include <new>
#include <utility>
#include <vector>
#include <sys/wait.h>
#include <sys/file.h>
#include <sys/utsname.h>
#include <unistd.h>

/* ------------------------------------------------------------- processes */

/* A process ended by kill() exits with 128 + the signal number, the code a
   Unix shell reports for a killed child. */
extern "C" int kill(pid_t pid, int sig)
{
    if (pid <= 0) {                     /* process groups: none on Windows */
        errno = ENOSYS;
        return -1;
    }
    if (sig == 0) {                     /* only: does it exist? */
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
        if (h == nullptr) {
            errno = (GetLastError() == ERROR_ACCESS_DENIED) ? EPERM : ESRCH;
            return -1;
        }
        DWORD code = 0;
        const BOOL ok = GetExitCodeProcess(h, &code);
        CloseHandle(h);
        if (!ok || code != STILL_ACTIVE) {
            errno = ESRCH;
            return -1;
        }
        return 0;
    }
    switch (sig) {
    case SIGKILL: case SIGTERM: case SIGINT: case SIGHUP: case SIGQUIT: case SIGABRT:
        break;
    default:                            /* no way to deliver other signals */
        errno = EINVAL;
        return -1;
    }
    HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(pid));
    if (h == nullptr) {
        errno = (GetLastError() == ERROR_ACCESS_DENIED) ? EPERM : ESRCH;
        return -1;
    }
    const BOOL ok = TerminateProcess(h, 128u + static_cast<UINT>(sig));
    CloseHandle(h);
    if (!ok) {
        errno = EPERM;
        return -1;
    }
    return 0;
}

extern "C" pid_t waitpid(pid_t pid, int *status, int options)
{
    if (pid <= 0) {                     /* "any child": Windows keeps no child list */
        errno = ECHILD;
        return -1;
    }
    HANDLE h = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                           static_cast<DWORD>(pid));
    if (h == nullptr) {
        errno = ECHILD;
        return -1;
    }
    const DWORD w = WaitForSingleObject(h, (options & WNOHANG) ? 0 : INFINITE);
    if (w == WAIT_TIMEOUT) {            /* still running */
        CloseHandle(h);
        return 0;
    }
    if (w != WAIT_OBJECT_0) {
        CloseHandle(h);
        errno = EINTR;
        return -1;
    }
    DWORD code = 0;
    GetExitCodeProcess(h, &code);
    CloseHandle(h);
    if (status != nullptr)
        *status = static_cast<int>((code & 0xffu) << 8);   /* WIFEXITED, WEXITSTATUS = code */
    return pid;
}

extern "C" pid_t wait(int *status)
{
    (void)status;
    errno = ECHILD;                     /* no child list: see waitpid */
    return -1;
}

extern "C" pid_t getppid(void)
{
    const DWORD self = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return 0;
    PROCESSENTRY32 pe;
    pe.dwSize = sizeof pe;
    DWORD parent = 0;
    for (BOOL more = Process32First(snap, &pe); more; more = Process32Next(snap, &pe)) {
        if (pe.th32ProcessID == self) {
            parent = pe.th32ParentProcessID;
            break;
        }
    }
    CloseHandle(snap);
    return static_cast<pid_t>(parent);
}

/* --------------------------------------------------------------- signals */

extern "C" int sigemptyset(sigset_t *set)
{
    if (set == nullptr) {
        errno = EINVAL;
        return -1;
    }
    *set = 0;
    return 0;
}

extern "C" int sigaddset(sigset_t *set, int signum)
{
    if (set == nullptr || signum <= 0 || signum > 31) {
        errno = EINVAL;
        return -1;
    }
    *set |= 1ul << signum;
    return 0;
}

// [patched] 0.37.23.06, requested by Forrest Cowcat (found while porting XEphem)
extern "C" int sigprocmask(int how, const sigset_t *set, sigset_t *oldset)
{
    static thread_local sigset_t mask = 0;
    if (set != nullptr && how != SIG_BLOCK && how != SIG_UNBLOCK && how != SIG_SETMASK) {
        errno = EINVAL;
        return -1;
    }
    if (oldset != nullptr)
        *oldset = mask;
    if (set != nullptr) {
        if (how == SIG_BLOCK)
            mask |= *set;
        else if (how == SIG_UNBLOCK)
            mask &= ~*set;
        else
            mask = *set;
    }
    return 0;
}

extern "C" int sigaction(int signum, const struct sigaction *act, struct sigaction *oldact)
{
    static struct sigaction table[32];  /* only remembered, for oldact */
    if (signum <= 0 || signum > 31 || signum == SIGKILL) {
        errno = EINVAL;
        return -1;
    }
    if (oldact != nullptr)
        *oldact = table[signum];
    if (act != nullptr) {
        table[signum] = *act;
        /* Signals the C runtime can deliver go to signal(); SIGCHLD, SIGPIPE,
           SIGALRM, SIGHUP never happen on Windows, so the handler stays unused. */
        switch (signum) {
        case SIGINT: case SIGILL: case SIGFPE: case SIGSEGV: case SIGTERM: case SIGABRT:
            signal(signum, act->sa_handler);
            break;
        default:
            break;
        }
    }
    return 0;
}

/* ------------------------------------------------------------ file locks */

static int cowkit_lock(int fd, bool lock, bool exclusive, bool wait,
                       unsigned long long start, unsigned long long length)
{
    const intptr_t osf = _get_osfhandle(fd);
    if (osf == -1) {
        errno = EBADF;
        return -1;
    }
    HANDLE h = reinterpret_cast<HANDLE>(osf);
    OVERLAPPED ov;
    std::memset(&ov, 0, sizeof ov);
    ov.Offset = static_cast<DWORD>(start & 0xffffffffu);
    ov.OffsetHigh = static_cast<DWORD>(start >> 32);
    const DWORD lenLow = static_cast<DWORD>(length & 0xffffffffu);
    const DWORD lenHigh = static_cast<DWORD>(length >> 32);
    if (!lock) {
        if (!UnlockFileEx(h, 0, lenLow, lenHigh, &ov) && GetLastError() != ERROR_NOT_LOCKED) {
            errno = EINVAL;
            return -1;
        }
        return 0;                       /* unlocking what is not locked is fine (POSIX) */
    }
    DWORD flags = 0;
    if (exclusive)
        flags |= LOCKFILE_EXCLUSIVE_LOCK;
    if (!wait)
        flags |= LOCKFILE_FAIL_IMMEDIATELY;
    if (!LockFileEx(h, flags, 0, lenLow, lenHigh, &ov)) {
        errno = (GetLastError() == ERROR_LOCK_VIOLATION) ? EAGAIN : EACCES;
        return -1;
    }
    return 0;
}

extern "C" int fcntl(int fd, int cmd, ...)
{
    if (cmd != F_GETLK && cmd != F_SETLK && cmd != F_SETLKW) {
        errno = EINVAL;                 /* NOT PORTED YET: only the record-lock commands */
        return -1;
    }
    va_list ap;
    va_start(ap, cmd);
    struct flock *fl = va_arg(ap, struct flock *);
    va_end(ap);
    if (fl == nullptr) {
        errno = EINVAL;
        return -1;
    }
    long long base = 0;
    if (fl->l_whence == SEEK_CUR)
        base = _lseeki64(fd, 0, SEEK_CUR);
    else if (fl->l_whence == SEEK_END)
        base = _filelengthi64(fd);
    if (base < 0) {
        errno = EBADF;
        return -1;
    }
    long long start = base + fl->l_start;
    long long length = fl->l_len;
    if (length < 0) {                   /* POSIX: the bytes before l_start */
        start += length;
        length = -length;
    }
    if (start < 0) {
        errno = EINVAL;
        return -1;
    }
    const unsigned long long ulen =
        length == 0 ? ~0ull - static_cast<unsigned long long>(start)   /* to the end and beyond */
                    : static_cast<unsigned long long>(length);
    const unsigned long long ustart = static_cast<unsigned long long>(start);

    if (cmd == F_GETLK) {               /* would this lock be granted? */
        if (fl->l_type == F_UNLCK)
            return 0;
        if (cowkit_lock(fd, true, fl->l_type == F_WRLCK, false, ustart, ulen) == 0) {
            cowkit_lock(fd, false, false, false, ustart, ulen);
            fl->l_type = F_UNLCK;
        } else {
            fl->l_pid = -1;             /* Windows does not say who holds it */
        }
        return 0;
    }
    if (fl->l_type == F_UNLCK)
        return cowkit_lock(fd, false, false, false, ustart, ulen);
    return cowkit_lock(fd, true, fl->l_type == F_WRLCK, cmd == F_SETLKW, ustart, ulen);
}

extern "C" int flock(int fd, int operation)
{
    const bool wait = (operation & LOCK_NB) == 0;
    switch (operation & ~LOCK_NB) {
    case LOCK_SH: return cowkit_lock(fd, true, false, wait, 0, ~0ull);
    case LOCK_EX: return cowkit_lock(fd, true, true, wait, 0, ~0ull);
    case LOCK_UN: return cowkit_lock(fd, false, false, false, 0, ~0ull);
    default:
        errno = EINVAL;
        return -1;
    }
}

/* ----------------------------------------------------------------- uname */

extern "C" int uname(struct utsname *name)
{
    if (name == nullptr) {
        errno = EFAULT;
        return -1;
    }
    std::memset(name, 0, sizeof *name);
    std::snprintf(name->sysname, sizeof name->sysname, "%s", "Windows_NT");

    DWORD n = sizeof name->nodename;
    if (!GetComputerNameA(name->nodename, &n))
        std::snprintf(name->nodename, sizeof name->nodename, "%s", "localhost");

    /* RtlGetVersion gives the real version (GetVersionEx answers what the
       manifest claims). It is in ntdll.dll on every Windows NT. */
    RTL_OSVERSIONINFOW vi;
    std::memset(&vi, 0, sizeof vi);
    vi.dwOSVersionInfoSize = sizeof vi;
    typedef LONG (WINAPI *RtlGetVersionFn)(PRTL_OSVERSIONINFOW);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    RtlGetVersionFn rtlGetVersion = ntdll != nullptr
        ? reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void (*)(void)>(GetProcAddress(ntdll, "RtlGetVersion")))
        : nullptr;
    if (rtlGetVersion != nullptr && rtlGetVersion(&vi) == 0) {
        std::snprintf(name->release, sizeof name->release, "%lu.%lu",
                      vi.dwMajorVersion, vi.dwMinorVersion);
        std::snprintf(name->version, sizeof name->version, "build %lu", vi.dwBuildNumber);
    } else {
        std::snprintf(name->release, sizeof name->release, "%s", "unknown");
    }

    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    const char *machine = "unknown";
    switch (si.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_INTEL: machine = "x86"; break;
    case PROCESSOR_ARCHITECTURE_AMD64: machine = "x86_64"; break;
    case PROCESSOR_ARCHITECTURE_ARM64: machine = "arm64"; break;
    case PROCESSOR_ARCHITECTURE_ARM:   machine = "arm"; break;
    default: break;
    }
    std::snprintf(name->machine, sizeof name->machine, "%s", machine);
    return 0;
}

/* --------------------------------------------------------------- sockets */

/* CowKit 0.37.27 (Consed 29.4.0.06), requested by Forrest Cowcat: read() on a socket blocks, as POSIX's does,
   also when the program's event loop has made the socket non-blocking (Qt's QSocketNotifier, WSAAsyncSelect):
   on WSAEWOULDBLOCK wait with select() until there is something to read (as the Consed Qt port's own
   recv() loop in nSystemReadALine.cpp did; a blocking socket never gives WSAEWOULDBLOCK, so nothing
   changes for it). */
extern "C" int cowkit_socket_read(int s, void *buffer, unsigned int count)
{
    for (;;) {
        const int n = recv(static_cast<SOCKET>(s), static_cast<char *>(buffer),
                           static_cast<int>(count), 0);
        if (n != SOCKET_ERROR)
            return n;
        if (WSAGetLastError() != WSAEWOULDBLOCK) {
            errno = EIO;
            return -1;
        }
        fd_set fdsRead;
        FD_ZERO(&fdsRead);
        FD_SET(static_cast<SOCKET>(s), &fdsRead);
        select(0, &fdsRead, nullptr, nullptr, nullptr);
    }
}

extern "C" int cowkit_socket_close(int s)
{
    if (closesocket(static_cast<SOCKET>(s)) == SOCKET_ERROR) {
        errno = EBADF;
        return -1;
    }
    return 0;
}

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (MinGW-w64): MinGW-w64 has POSIX threads (winpthreads: its own <pthread.h> and library) */
#if !(defined(__MINGW32__) && defined(__GNUC__))   /* 0.37.39.00: MinGW-w64 itself, not MSVC with -D__MINGW32__ */
/* --------------------------------------------------------------- threads */

#ifdef COWKIT_PRELUDE_TEST
static std::atomic<int> cowkit_records{0};
extern "C" int cowkit_test_records() { return cowkit_records.load(); }
#endif

struct cowkit_pthread {
    HANDLE handle = nullptr;       /* null for threads not made by pthread_create */
    void *(*start)(void *) = nullptr;
    void *arg = nullptr;
    void *retval = nullptr;
    // One worker and one join/detach owner. The second side to finish
    // closes the handle and deletes the record. Never access it after publishing.
    enum : unsigned { detached = 1, ended = 2, joining = 4 };
    std::atomic<unsigned> state{0};
    std::vector<std::pair<void (*)(void *), void *>> cleanup;
};

static thread_local cowkit_pthread *t_self = nullptr;

static void cowkit_dispose(cowkit_pthread *t)
{
    CloseHandle(t->handle);
    delete t;
#ifdef COWKIT_PRELUDE_TEST
    --cowkit_records;
#endif
}

static void cowkit_finished(cowkit_pthread *t)
{
    t_self = nullptr;
    if (t->state.fetch_or(cowkit_pthread::ended) & cowkit_pthread::detached)
        cowkit_dispose(t);
}

#ifdef COWKIT_PRELUDE_TEST
extern "C" int cowkit_test_wait_ended(pthread_t t)
{
    return WaitForSingleObject(t->handle, 10000) == WAIT_OBJECT_0;
}
#endif

static void cowkit_run_cleanup(cowkit_pthread *t)
{
    while (!t->cleanup.empty()) {
        std::pair<void (*)(void *), void *> c = t->cleanup.back();
        t->cleanup.pop_back();
        c.first(c.second);
    }
}

static unsigned __stdcall cowkit_thread_entry(void *p)
{
    cowkit_pthread *t = static_cast<cowkit_pthread *>(p);
    t_self = t;
    t->retval = t->start(t->arg);
    cowkit_finished(t);
    return 0;
}

extern "C" int pthread_attr_init(pthread_attr_t *attr)
{
    if (attr == nullptr)
        return EINVAL;
    attr->detached = 0;
    return 0;
}

extern "C" int pthread_attr_destroy(pthread_attr_t *attr)
{
    return attr == nullptr ? EINVAL : 0;
}

extern "C" int pthread_attr_setdetachstate(pthread_attr_t *attr, int state)
{
    if (attr == nullptr)
        return EINVAL;
    if (state != PTHREAD_CREATE_JOINABLE && state != PTHREAD_CREATE_DETACHED) return EINVAL;
    attr->detached = (state == PTHREAD_CREATE_DETACHED);
    return 0;
}

extern "C" int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                              void *(*start)(void *), void *arg)
{
    if (thread == nullptr || start == nullptr)
        return EINVAL;
    cowkit_pthread *t = new (std::nothrow) cowkit_pthread();
    if (t == nullptr)
        return EAGAIN;
    t->start = start;
    t->arg = arg;
    if (attr && attr->detached) t->state.store(cowkit_pthread::detached);
    /* started suspended, so *thread is written before the thread runs */
    const uintptr_t h = _beginthreadex(nullptr, 0, cowkit_thread_entry, t, CREATE_SUSPENDED, nullptr);
    if (h == 0) {
        delete t;
        return EAGAIN;
    }
    t->handle = reinterpret_cast<HANDLE>(h);
#ifdef COWKIT_PRELUDE_TEST
    ++cowkit_records;
#endif
    *thread = t;
    ResumeThread(reinterpret_cast<HANDLE>(h));
    return 0;
}

extern "C" int pthread_join(pthread_t thread, void **retval)
{
    if (!thread || !thread->handle) return EINVAL;
    if (thread == t_self) return EDEADLK;
    unsigned flags = thread->state.load();
    do {
        if (flags & (cowkit_pthread::detached | cowkit_pthread::joining)) return EINVAL;
    } while (!thread->state.compare_exchange_weak(flags, flags | cowkit_pthread::joining));
    if (WaitForSingleObject(thread->handle, INFINITE) != WAIT_OBJECT_0) {
        thread->state.fetch_and(~cowkit_pthread::joining);
        return EINVAL;
    }
    if (retval) *retval = thread->retval;
    cowkit_dispose(thread);
    return 0;
}

extern "C" int pthread_detach(pthread_t thread)
{
    if (!thread || !thread->handle) return EINVAL;
    unsigned flags = thread->state.load();
    do {
        if (flags & (cowkit_pthread::detached | cowkit_pthread::joining)) return EINVAL;
    } while (!thread->state.compare_exchange_weak(flags, flags | cowkit_pthread::detached));
    if (flags & cowkit_pthread::ended) cowkit_dispose(thread);
    return 0;
}

extern "C" pthread_t pthread_self(void)
{
    if (t_self == nullptr)         /* the main thread, or one not made by pthread_create */
        t_self = new (std::nothrow) cowkit_pthread();
    return t_self;
}

extern "C" int pthread_equal(pthread_t a, pthread_t b)
{
    return a == b;
}

extern "C" void pthread_exit(void *retval)
{
    cowkit_pthread *t = pthread_self();
    if (t != nullptr) {
        t->retval = retval;
        cowkit_run_cleanup(t);
        if (t->handle) cowkit_finished(t);
        else { t_self = nullptr; delete t; }
    }
    _endthreadex(0);
}

extern "C" void cowkit_pthread_cleanup_push(void (*routine)(void *), void *arg)
{
    cowkit_pthread *t = pthread_self();
    if (t != nullptr)
        t->cleanup.emplace_back(routine, arg);
}

extern "C" void cowkit_pthread_cleanup_pop(int execute)
{
    cowkit_pthread *t = pthread_self();
    if (t == nullptr || t->cleanup.empty())
        return;
    std::pair<void (*)(void *), void *> c = t->cleanup.back();
    t->cleanup.pop_back();
    if (execute)
        c.first(c.second);
}
#endif   /* not MinGW-w64 */
