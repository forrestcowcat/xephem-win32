/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_PTHREAD_H
#define COWKIT_POSIX_PTHREAD_H
/* [patched] CowKit 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51 "你知道我说的 要补的是 mingw支持吧"): MinGW-w64.
   MinGW-w64 has <pthread.h>: its own header first, then only what it lacks. */
/* [patched] CowKit 0.37.39.00 (found by the XEphem line's 0.37.35.01: "the X builds' -D__MINGW32__ under MSVC"):
   MinGW-w64 is asked for as __MINGW32__ together with __GNUC__.  libX11's and Motif's files are compiled by MSVC
   with -D__MINGW32__ (VcXsrv's defines) and reach these headers; __MINGW32__ alone sent MSVC to #include_next. */
#if (defined(__MINGW32__) && defined(__GNUC__))
#include_next <pthread.h>
/* (nothing to add) */
#else   /* MSVC */
/* The part of pthreads that libxcb uses: mutexes and condition variables.
   Implemented in standard C++ (std::mutex, std::condition_variable) in
   src/pthread_compat.cpp. The objects are created on first use, so the
   static initializers below work.
   pthread_mutex_t and pthread_cond_t are pointers, as in pthreads-win32:
   VcXsrv's libxcb tests "if (!c->ext.lock)" to see whether a mutex was
   ever initialised. */
#ifdef __cplusplus
extern "C" {
#endif

typedef void *pthread_mutex_t;
typedef void *pthread_cond_t;
typedef struct { int unused; } pthread_mutexattr_t;
typedef struct { int unused; } pthread_condattr_t;

#define PTHREAD_MUTEX_INITIALIZER 0
#define PTHREAD_COND_INITIALIZER  0

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_trylock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);

int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr);
int pthread_cond_destroy(pthread_cond_t *cond);
int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex);
int pthread_cond_signal(pthread_cond_t *cond);
int pthread_cond_broadcast(pthread_cond_t *cond);

/* Threads (tier-2 X server: XWin's window-manager, clipboard and message-window
   threads). C runtime threads (_beginthreadex), in src/posix_win32_compat.cpp.
   pthread_exit runs the cleanup handlers pushed by pthread_cleanup_push, as
   POSIX says, then ends the thread. */
typedef struct cowkit_pthread *pthread_t;
typedef struct { int detached; } pthread_attr_t;
#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1
int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_setdetachstate(pthread_attr_t *attr, int state);
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start)(void *), void *arg);
int pthread_join(pthread_t thread, void **retval);
int pthread_detach(pthread_t thread);
pthread_t pthread_self(void);
int pthread_equal(pthread_t a, pthread_t b);
void pthread_exit(void *retval);
void cowkit_pthread_cleanup_push(void (*routine)(void *), void *arg);
void cowkit_pthread_cleanup_pop(int execute);
/* A pair, as in POSIX: push opens a block that pop closes. */
#define pthread_cleanup_push(routine, arg) { cowkit_pthread_cleanup_push((routine), (arg));
#define pthread_cleanup_pop(execute) cowkit_pthread_cleanup_pop(execute); }

#ifdef __cplusplus
}
#endif
#endif   /* MSVC */
#endif
