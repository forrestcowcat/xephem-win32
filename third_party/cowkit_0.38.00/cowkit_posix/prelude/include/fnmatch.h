/*
 * CowKit posix_compat -- POSIX headers for MSVC builds.
 * [patched] CowKit 0.37.23.05, requested by Forrest Cowcat: found while porting XEphem (its object,
 * site and observing-log searches use fnmatch).
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#ifndef COWKIT_POSIX_FNMATCH_H
#define COWKIT_POSIX_FNMATCH_H
/* fnmatch(3): shell wildcards * ? [...] (with ! or ^, ranges), backslash escapes, and the
   flags below (the values and FNM_CASEFOLD as glibc's).  Code: src/posix_text_compat.cpp, checked against
   glibc's fnmatch by tests/text_compat_test.cpp. */
#define FNM_NOMATCH  1
#define FNM_NOESCAPE 0x02
#define FNM_PATHNAME 0x01
#define FNM_PERIOD   0x04
#define FNM_CASEFOLD 0x10
#ifdef __cplusplus
extern "C" {
#endif
int cowkit_fnmatch(const char *pattern, const char *string, int flags);
#ifdef __cplusplus
}
#endif
#define fnmatch(p, s, f) cowkit_fnmatch((p), (s), (f))
#endif
