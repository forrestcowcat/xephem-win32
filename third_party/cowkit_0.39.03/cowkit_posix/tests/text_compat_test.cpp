/*
 * text_compat_test -- [patched] CowKit 0.37.23.05, requested by Forrest Cowcat (found while porting
 * XEphem): the prelude's fnmatch and strptime (prelude/src/posix_text_compat.cpp) against the C
 * library's, on Linux (MSVC has neither: that is why the prelude has them).
 *   fnmatch: 300 000 random patterns and names over a small alphabet ('*', '?', '[', ']', '!', '^',
 *   '-', '\\', '/', '.', letters), every flag combination; then XEphem's own kind of searches.
 *   (Two corners where glibc is not POSIX are left out: posixCorner.)
 *   strptime: dates and times in many formats, fields compared.
 * Prints "TEXT_COMPAT_TEST RESULT: PASS".
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
#include <fnmatch.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <random>
#include <string>

extern "C" int cowkit_fnmatch(const char *pattern, const char *string, int flags);
extern "C" char *cowkit_strptime(const char *s, const char *f, struct tm *tm);

static int bad;

/* where glibc and POSIX part ways, the prelude follows POSIX and these are not compared: a '['
   with no ']' after it (POSIX: it matches '[' itself; glibc sometimes matches nothing), and with
   FNM_PATHNAME an escaped slash (glibc does not let it match a '/' after a '*') */
static bool posixCorner(const std::string &p, int flags)
{
    size_t b = p.find('[');
    if (b != std::string::npos && p.find(']', b + 1) == std::string::npos)
        return true;
    return (flags & FNM_PATHNAME) && p.find("\\/") != std::string::npos;
}

static void fn(const std::string &p, const std::string &s, int flags)
{
    if (posixCorner(p, flags))
        return;
    int want = fnmatch(p.c_str(), s.c_str(), flags) == 0;
    int got = cowkit_fnmatch(p.c_str(), s.c_str(), flags) == 0;
    if (want != got && bad++ < 20)
        printf("  fnmatch(\"%s\", \"%s\", %#x): libc %d, cowkit %d\n", p.c_str(), s.c_str(), flags, want, got);
}

static void sp(const char *s, const char *f)
{
    struct tm a, b;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    a.tm_year = b.tm_year = 99;   /* fields not in the format stay as they were */
    char *ra = strptime(s, f, &a);
    char *rb = cowkit_strptime(s, f, &b);
    bool same = (ra == nullptr) == (rb == nullptr)
        && (!ra || (ra - s == rb - s && a.tm_sec == b.tm_sec && a.tm_min == b.tm_min && a.tm_hour == b.tm_hour
                    && a.tm_mday == b.tm_mday && a.tm_mon == b.tm_mon && a.tm_year == b.tm_year
                    && (strstr(f, "%a") == nullptr || a.tm_wday == b.tm_wday)));
    if (!same && bad++ < 40)
        printf("  strptime(\"%s\", \"%s\"): libc %s %d-%d-%d %d:%d:%d, cowkit %s %d-%d-%d %d:%d:%d\n", s, f,
               ra ? "ok" : "fail", a.tm_year, a.tm_mon, a.tm_mday, a.tm_hour, a.tm_min, a.tm_sec,
               rb ? "ok" : "fail", b.tm_year, b.tm_mon, b.tm_mday, b.tm_hour, b.tm_min, b.tm_sec);
}

int main()
{
    std::mt19937 rng(20261219);
    const char pa[] = "ab.*?[]!^-\\/A";
    const char sa[] = "ab.-/A]![\\";
    int flagsets[] = { 0, FNM_NOESCAPE, FNM_PATHNAME, FNM_PERIOD, FNM_PATHNAME | FNM_PERIOD, FNM_CASEFOLD,
                       FNM_CASEFOLD | FNM_PATHNAME | FNM_PERIOD, FNM_NOESCAPE | FNM_PATHNAME };
    for (int i = 0; i < 300000; ++i) {
        std::string p, s;
        int lp = rng() % 7, ls = rng() % 6;
        for (int k = 0; k < lp; ++k) p += pa[rng() % (sizeof pa - 1)];
        for (int k = 0; k < ls; ++k) s += sa[rng() % (sizeof sa - 1)];
        fn(p, s, flagsets[i % 8]);
    }
    /* XEphem's kind: names with wildcards, case folded */
    const char *names[] = { "Jupiter", "M31", "NGC 224", "Hale-Bopp", "C/1995 O1", "Kitt Peak, AZ", "alpha Cen", "" };
    const char *pats[] = { "*", "M*", "m3?", "NGC*2*", "*bopp", "C/19*", "[KS]itt*", "*,*", "alpha*", "[!a-m]*", "*[0-9]" };
    for (const char *p : pats)
        for (const char *s : names)
            for (int f : { 0, FNM_CASEFOLD })
                fn(p, s, f);
    int fnBad = bad;
    printf("fnmatch: %s\n", fnBad ? "DIFFERENT" : "same as the C library (300 000 random + XEphem's kind)");

    sp("18 Dec 2026 21:47:05 GMT", "%d %b %Y %H:%M:%S %Z");   /* XEphem's (sunmenu.cpp) */
    sp("Fri, 18 Dec 2026 21:47:05 GMT", "%a, %d %b %Y %H:%M:%S %Z");
    sp("2026-12-19", "%Y-%m-%d");
    sp("12/19/26", "%D");
    sp("12/19/68", "%m/%d/%y");
    sp("12/19/69", "%m/%d/%y");
    sp("9:05:07 PM", "%I:%M:%S %p");
    sp("12:00:00 am", "%r");
    sp("23:59", "%R");
    sp("23:59:60", "%T");
    sp("Saturday December 19 2026", "%A %B %d %Y");
    sp("sept 3 2026", "%b %d %Y");
    sp("Sep 3 2026", "%h %e %Y");
    sp("100%", "%Y%%");
    sp("2026 352", "%Y %j");
    sp("20 26", "%C %y");
    sp("32 Dec 2026", "%d %b %Y");
    sp("18 Foo 2026", "%d %b %Y");
    sp("  18   Dec  2026", "%d %b %Y");
    sp("18Dec2026", "%d%b%Y");
    printf("strptime: %s\n", bad > fnBad ? "DIFFERENT" : "same as the C library");
    printf("TEXT_COMPAT_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
    return bad ? 1 : 0;
}
