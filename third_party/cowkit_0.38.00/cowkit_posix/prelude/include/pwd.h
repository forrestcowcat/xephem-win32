/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_PWD_H
#define COWKIT_POSIX_PWD_H
/* getpwnam / getpwuid for Windows: one user, the one running the program.
   pw_name from USERNAME, pw_dir from HOME or else USERPROFILE.
   pw_age and pw_comment are there because X11/Xos_r.h copies them. */
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif

struct passwd {
    char  *pw_name;
    char  *pw_passwd;
    uid_t  pw_uid;
    gid_t  pw_gid;
    char  *pw_age;
    char  *pw_comment;
    char  *pw_gecos;
    char  *pw_dir;
    char  *pw_shell;
};

struct passwd *getpwnam(const char *name);
struct passwd *getpwuid(uid_t uid);

#ifdef __cplusplus
}
#endif
#endif
