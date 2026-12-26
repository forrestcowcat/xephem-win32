/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_SYS_WAIT_H
#define COWKIT_POSIX_SYS_WAIT_H
#include <sys/types.h>
/* Status word as on Unix: exit code in bits 8-15, signal in bits 0-6.
   Windows has only exit codes, so every status reads as WIFEXITED; a
   process ended by kill() exits with 128 + the signal (as a shell reports). */
#define WNOHANG   1
#define WUNTRACED 2
#define WEXITSTATUS(s) (((s) >> 8) & 0xff)
#define WTERMSIG(s)    ((s) & 0x7f)
#define WIFEXITED(s)   (WTERMSIG(s) == 0)
#define WIFSIGNALED(s) (WTERMSIG(s) != 0)
#ifdef __cplusplus
extern "C" {
#endif
/* Any process by id (not only children: Windows keeps no parent link).
   pid -1 (any child) is not supported: returns -1, errno ECHILD.
   Code: src/posix_win32_compat.cpp */
pid_t waitpid(pid_t pid, int *status, int options);
pid_t wait(int *status);
#ifdef __cplusplus
}
#endif
#endif
