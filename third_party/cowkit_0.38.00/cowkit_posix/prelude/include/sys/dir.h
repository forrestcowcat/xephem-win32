/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * Written from scratch for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_SYS_DIR_H
#define COWKIT_POSIX_SYS_DIR_H
/* Old BSD name. The X headers (Xos_r.h, with X_NOT_POSIX) include this and
   then map "dirent" to "direct"; map it back to our struct dirent. */
#include <dirent.h>
#ifndef direct
#define direct dirent
#endif
#endif
