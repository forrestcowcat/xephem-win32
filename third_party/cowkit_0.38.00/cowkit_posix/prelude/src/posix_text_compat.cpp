/*
 * CowKit posix_compat -- fnmatch and strptime for MSVC builds, which have neither.
 * [patched] CowKit 0.37.23.05, requested by Forrest Cowcat: found while porting XEphem (fnmatch in
 * its searches; strptime reads the Last-Modified date of the SOHO pictures).
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 *
 * Standard C / C++ only, no Win32 and no prelude macros: the same file builds on Linux, where
 * tests/text_compat_test.cpp checks it against glibc's fnmatch and strptime.
 */
#include <ctype.h>
#include <string.h>
#include <time.h>

#include <initializer_list>

#define FNM_NOMATCH  1
#define FNM_NOESCAPE 0x02
#define FNM_PATHNAME 0x01
#define FNM_PERIOD   0x04
#define FNM_CASEFOLD 0x10

static int fold(int c, int flags)
{
    return (flags & FNM_CASEFOLD) ? tolower((unsigned char)c) : (unsigned char)c;
}

/* a leading period: at the start, or (FNM_PATHNAME) just after a '/' the pattern matched with a
   '/' of its own -- an escaped one does not count, as in glibc */
static bool leadingPeriod(const char *s, const char *start, bool afterSlash, int flags)
{
    return (flags & FNM_PERIOD) && *s == '.' && (s == start || ((flags & FNM_PATHNAME) && afterSlash));
}

/* [:class:] */
static bool inClass(const char *name, size_t len, int c)
{
    struct { const char *n; int (*f)(int); } k[] = { { "alnum", isalnum }, { "alpha", isalpha },
        { "blank", isblank }, { "cntrl", iscntrl }, { "digit", isdigit }, { "graph", isgraph },
        { "lower", islower }, { "print", isprint }, { "punct", ispunct }, { "space", isspace },
        { "upper", isupper }, { "xdigit", isxdigit } };
    for (auto &e : k)
        if (strlen(e.n) == len && strncmp(e.n, name, len) == 0)
            return e.f(c) != 0;
    return false;
}

/* [...] at p (just after '['): 1 matched, 0 not, -1 not a bracket expression (no closing ']':
   then '[' is an ordinary character, as glibc); *end is just after the ']' */
static int bracket(const char *p, int c, int flags, const char **end)
{
    bool neg = false, hit = false;
    if (*p == '!' || *p == '^') {
        neg = true;
        ++p;
    }
    const int fc = (flags & FNM_CASEFOLD) ? tolower(c) : c;
    const char *q = p;
    bool first = true;
    while (*q && (first || *q != ']')) {
        first = false;
        if (*q == '[' && (q[1] == ':' || q[1] == '.' || q[1] == '=')) {
            const char kind = q[1];
            const char *close = q + 2;
            while (*close && !(close[0] == kind && close[1] == ']'))
                ++close;
            if (!*close)
                return -1;   /* "[:" "[." "[=" left open: not a bracket expression */
            if (kind == ':') {
                if (inClass(q + 2, (size_t)(close - (q + 2)), c))
                    hit = true;
                q = close + 2;
                continue;
            }
            /* [.c.] and [=c=]: one character */
            int lo = (unsigned char)q[2];
            if (close - (q + 2) != 1)
                return -1;
            q = close + 2;
            if (((flags & FNM_CASEFOLD) ? tolower(lo) : lo) == fc)
                hit = true;
            continue;
        }
        int lo = (unsigned char)*q;
        if (lo == '\\' && !(flags & FNM_NOESCAPE) && q[1])
            lo = (unsigned char)*++q;
        ++q;
        int hi = lo;
        if (*q == '-' && q[1] && q[1] != ']') {
            hi = (unsigned char)q[1];
            if (hi == '\\' && !(flags & FNM_NOESCAPE) && q[2]) {
                hi = (unsigned char)q[2];
                ++q;
            }
            q += 2;
        }
        if (flags & FNM_CASEFOLD) {   /* as glibc: the character and both ends in lower case */
            lo = tolower(lo);
            hi = tolower(hi);
        }
        if (fc >= lo && fc <= hi)
            hit = true;
    }
    if (*q != ']')
        return -1;
    *end = q + 1;
    return hit != neg ? 1 : 0;
}

static int match(const char *p, const char *s, const char *start, bool afterSlash, int flags)
{
    for (;;) {
        int pc = (unsigned char)*p;
        if (pc == 0)
            return *s == 0 ? 0 : FNM_NOMATCH;
        if (pc == '?') {
            if (*s == 0 || ((flags & FNM_PATHNAME) && *s == '/') || leadingPeriod(s, start, afterSlash, flags))
                return FNM_NOMATCH;
            ++p;
            ++s;
            afterSlash = false;
            continue;
        }
        if (pc == '*') {
            while (*p == '*')
                ++p;
            if (leadingPeriod(s, start, afterSlash, flags))
                return FNM_NOMATCH;
            if (*p == 0)
                return ((flags & FNM_PATHNAME) && strchr(s, '/')) ? FNM_NOMATCH : 0;
            for (const char *t = s; *t; ++t) {
                if (match(p, t, start, false, flags) == 0)
                    return 0;
                if ((flags & FNM_PATHNAME) && *t == '/')
                    return FNM_NOMATCH;
            }
            return match(p, s + strlen(s), start, false, flags);
        }
        if (pc == '[') {
            const char *end = nullptr;
            if (*s == 0 || ((flags & FNM_PATHNAME) && *s == '/') || leadingPeriod(s, start, afterSlash, flags))
                return FNM_NOMATCH;
            int r = bracket(p + 1, (unsigned char)*s, flags, &end);
            if (r == 1) {
                p = end;
                ++s;
                afterSlash = false;
                continue;
            }
            if (r == 0)
                return FNM_NOMATCH;
            /* not a bracket expression: '[' itself */
        }
        bool escaped = false;
        if (pc == '\\' && !(flags & FNM_NOESCAPE)) {
            escaped = true;
            if (p[1] == 0)
                return FNM_NOMATCH;   /* a lone backslash at the end matches nothing (glibc) */
            ++p;
            pc = (unsigned char)*p;
        }
        if (*s == 0 || fold(pc, flags) != fold(*s, flags))
            return FNM_NOMATCH;
        afterSlash = pc == '/' && !escaped;
        ++p;
        ++s;
    }
}

extern "C" int cowkit_fnmatch(const char *pattern, const char *string, int flags)
{
    if (!pattern || !string)
        return FNM_NOMATCH;
    return match(pattern, string, string, false, flags);
}

/* ---------------------------------------------------------------- strptime */

static const char *const kMonths[12] = { "january", "february", "march", "april", "may", "june",
    "july", "august", "september", "october", "november", "december" };
static const char *const kDays[7] = { "sunday", "monday", "tuesday", "wednesday", "thursday",
    "friday", "saturday" };

static const char *number(const char *s, int maxDigits, int lo, int hi, int *out)
{
    while (isspace((unsigned char)*s))
        ++s;
    int v = 0, n = 0;
    bool neg = false;
    if (*s == '-' || *s == '+') {
        neg = *s == '-';
        ++s;
    }
    while (n < maxDigits && isdigit((unsigned char)*s)) {
        v = v * 10 + (*s - '0');
        ++s;
        ++n;
    }
    if (n == 0)
        return nullptr;
    if (neg)
        v = -v;
    if (v < lo || v > hi)
        return nullptr;
    *out = v;
    return s;
}

/* a full or 3-letter English name, any case */
static const char *name(const char *s, const char *const *names, int count, int *out)
{
    while (isspace((unsigned char)*s))
        ++s;
    for (int i = 0; i < count; ++i) {
        size_t full = strlen(names[i]);
        for (size_t len : { full, (size_t)3 }) {
            size_t k = 0;
            while (k < len && s[k] && tolower((unsigned char)s[k]) == names[i][k])
                ++k;
            if (k == len) {
                *out = i;
                return s + len;
            }
        }
    }
    return nullptr;
}

/* strptime(3), the conversions of C99 / POSIX in the C locale: %a %A %b %B %h %c %C %d %e %D %H %I %j
   %m %M %n %t %p %r %R %S %T %y %Y %% and %Z (a zone name is skipped, as glibc), with the E / O
   modifiers ignored.  Fields not in the format are left as they were (as glibc). */
extern "C" char *cowkit_strptime(const char *s, const char *f, struct tm *tm)
{
    int v = 0, century = -1, yy = -1, pm = -1;
    bool haveYday = false, haveMon = false, haveMday = false;
    while (s && *f) {
        if (isspace((unsigned char)*f)) {
            while (isspace((unsigned char)*s))
                ++s;
            ++f;
            continue;
        }
        if (*f != '%') {
            if (*s != *f)
                return nullptr;
            ++s;
            ++f;
            continue;
        }
        ++f;
        if (*f == 'E' || *f == 'O')
            ++f;
        switch (*f) {
        case '%': if (*s != '%') return nullptr; ++s; break;
        case 'a': case 'A': s = name(s, kDays, 7, &v); if (s) tm->tm_wday = v; break;
        case 'b': case 'B': case 'h': s = name(s, kMonths, 12, &v); if (s) { tm->tm_mon = v; haveMon = true; } break;
        case 'c': s = cowkit_strptime(s, "%a %b %e %H:%M:%S %Y", tm); break;
        case 'C': s = number(s, 2, 0, 99, &century); break;
        case 'd': case 'e': s = number(s, 2, 1, 31, &v); if (s) { tm->tm_mday = v; haveMday = true; } break;
        case 'D': s = cowkit_strptime(s, "%m/%d/%y", tm); break;
        case 'H': s = number(s, 2, 0, 23, &v); if (s) { tm->tm_hour = v; pm = -1; } break;
        case 'I': s = number(s, 2, 1, 12, &v); if (s) tm->tm_hour = v % 12; break;
        case 'j': s = number(s, 3, 1, 366, &v); if (s) { tm->tm_yday = v - 1; haveYday = true; } break;
        case 'm': s = number(s, 2, 1, 12, &v); if (s) { tm->tm_mon = v - 1; haveMon = true; } break;
        case 'M': s = number(s, 2, 0, 59, &v); if (s) tm->tm_min = v; break;
        case 'n': case 't': while (isspace((unsigned char)*s)) ++s; break;
        case 'p':
            while (isspace((unsigned char)*s)) ++s;
            if ((s[0] == 'A' || s[0] == 'a') && (s[1] == 'M' || s[1] == 'm')) pm = 0;
            else if ((s[0] == 'P' || s[0] == 'p') && (s[1] == 'M' || s[1] == 'm')) pm = 1;
            else return nullptr;
            s += 2;
            break;
        case 'r': s = cowkit_strptime(s, "%I:%M:%S %p", tm); break;
        case 'R': s = cowkit_strptime(s, "%H:%M", tm); break;
        case 'S': s = number(s, 2, 0, 61, &v); if (s) tm->tm_sec = v; break;
        case 'T': s = cowkit_strptime(s, "%H:%M:%S", tm); break;
        case 'y': s = number(s, 2, 0, 99, &yy); break;
        case 'Y': s = number(s, 4, 0, 9999, &v); if (s) tm->tm_year = v - 1900; break;
        case 'Z': while (isalpha((unsigned char)*s)) ++s; break;
        default: return nullptr;
        }
        if (*f)
            ++f;
    }
    if (!s)
        return nullptr;
    if (yy >= 0)
        tm->tm_year = century >= 0 ? century * 100 + yy - 1900 : (yy < 69 ? yy + 100 : yy);
    else if (century >= 0)
        tm->tm_year = century * 100 - 1900;
    if (pm == 1)
        tm->tm_hour += 12;
    if (haveYday && !haveMon && !haveMday) {   /* as glibc: the date from the day of the year */
        static const int len[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        const int y = tm->tm_year + 1900;
        const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        int d = tm->tm_yday, m = 0;
        while (m < 11 && d >= len[m] + (m == 1 && leap)) {
            d -= len[m] + (m == 1 && leap);
            ++m;
        }
        tm->tm_mon = m;
        tm->tm_mday = d + 1;
    }
    return const_cast<char *>(s);
}
