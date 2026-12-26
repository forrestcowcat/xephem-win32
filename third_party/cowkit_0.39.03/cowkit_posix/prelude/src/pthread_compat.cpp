/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#include <pthread.h>

/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (MinGW-w64): MinGW-w64 has POSIX threads (winpthreads): nothing of this file is compiled there */
#if !(defined(__MINGW32__) && defined(__GNUC__))   /* 0.37.39.00: MinGW-w64 itself, not MSVC with -D__MINGW32__ */

/* [patched] 0.37.23.07, requested by Forrest Cowcat (found while porting XEphem): CowKit is C++17;
   this file used C++20's std::atomic_ref.  The Win32 Interlocked calls (full barriers; x86 and x64,
   XP too) do the same on the pointer slot. */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cerrno>
#include <condition_variable>
#include <mutex>
#include <new>

namespace {

// Creates the C++ object behind a PTHREAD_*_INITIALIZER object on first use.
// Two threads may race here; the loser deletes its copy.
template <typename T>
T *cowkitLazyObject(void **slot)
{
    void *current = InterlockedCompareExchangePointer(slot, nullptr, nullptr);   // read, with a barrier
    if (current)
        return static_cast<T *>(current);
    T *fresh = new (std::nothrow) T;
    if (!fresh)
        return nullptr;
    void *expected = InterlockedCompareExchangePointer(slot, fresh, nullptr);
    if (expected == nullptr)
        return fresh;
    delete fresh;
    return static_cast<T *>(expected);
}

template <typename T>
void cowkitDestroyObject(void **slot)
{
    delete static_cast<T *>(InterlockedExchangePointer(slot, nullptr));
}

} // namespace

extern "C" {

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *)
{
    *mutex = nullptr;
    return cowkitLazyObject<std::mutex>(mutex) ? 0 : ENOMEM;
}

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    cowkitDestroyObject<std::mutex>(mutex);
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    std::mutex *m = cowkitLazyObject<std::mutex>(mutex);
    if (!m)
        return ENOMEM;
    m->lock();
    return 0;
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
    std::mutex *m = cowkitLazyObject<std::mutex>(mutex);
    if (!m)
        return ENOMEM;
    return m->try_lock() ? 0 : EBUSY;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    std::mutex *m = cowkitLazyObject<std::mutex>(mutex);
    if (!m)
        return EINVAL;
    m->unlock();
    return 0;
}

int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *)
{
    *cond = nullptr;
    return cowkitLazyObject<std::condition_variable>(cond) ? 0 : ENOMEM;
}

int pthread_cond_destroy(pthread_cond_t *cond)
{
    cowkitDestroyObject<std::condition_variable>(cond);
    return 0;
}

int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
    std::condition_variable *c = cowkitLazyObject<std::condition_variable>(cond);
    std::mutex *m = cowkitLazyObject<std::mutex>(mutex);
    if (!c || !m)
        return ENOMEM;
    // The caller already holds the mutex, as pthreads requires.
    std::unique_lock<std::mutex> lock(*m, std::adopt_lock);
    c->wait(lock);
    lock.release(); // still locked; the caller unlocks it
    return 0;
}

int pthread_cond_signal(pthread_cond_t *cond)
{
    std::condition_variable *c = cowkitLazyObject<std::condition_variable>(cond);
    if (!c)
        return ENOMEM;
    c->notify_one();
    return 0;
}

int pthread_cond_broadcast(pthread_cond_t *cond)
{
    std::condition_variable *c = cowkitLazyObject<std::condition_variable>(cond);
    if (!c)
        return ENOMEM;
    c->notify_all();
    return 0;
}

} // extern "C"
#endif   /* not MinGW-w64 */
