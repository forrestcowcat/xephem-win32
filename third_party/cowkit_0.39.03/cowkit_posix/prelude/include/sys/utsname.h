/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_SYS_UTSNAME_H
#define COWKIT_POSIX_SYS_UTSNAME_H
/* uname(): sysname "Windows_NT" (as in the OS environment variable),
   release "10.0" style from RtlGetVersion, machine "x86" / "x86_64" / "arm64".
   Code: src/posix_win32_compat.cpp */
#define COWKIT_UTSNAME_LENGTH 65
struct utsname {
    char sysname[COWKIT_UTSNAME_LENGTH];
    char nodename[COWKIT_UTSNAME_LENGTH];
    char release[COWKIT_UTSNAME_LENGTH];
    char version[COWKIT_UTSNAME_LENGTH];
    char machine[COWKIT_UTSNAME_LENGTH];
};
#ifdef __cplusplus
extern "C" {
#endif
int uname(struct utsname *name);
#ifdef __cplusplus
}
#endif
#endif
