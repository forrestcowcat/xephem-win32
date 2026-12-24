/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 */
/* expected_win.h: compare a test's output with the .expected file made on Linux (71, requested by Forrest
 * Cowcat).  Everywhere but on Windows the two must be the same.  On Windows sin(), atan2() and the like
 * differ from glibc's in the last bit, and close pairs put first whichever object has the lower address, so
 * a line may also differ in
 *   a whole number by 1 (a pixel), a decimal by 2 in its last digit or 1e-8 of its value;
 *   the way NaN is written; the order of its words;
 *   a number that is 0 but for the last bits (below 1e-12);
 *   where a search ended that ran away (tools_test: 1000 days off and more);
 *   a hash of exact doubles (the word after "hash" or "inside"): the numbers around it are still compared;
 * and at most 2 lines in 100 may.
 */
#ifndef EXPECTED_WIN_H
#define EXPECTED_WIN_H

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

/* split in numbers and the text between them; words: at blanks only */
static inline std::vector<std::string>
ew_split (const std::string &s, bool words)
{
	std::vector<std::string> v;
	size_t i = 0;

	while (i < s.size()) {
	    size_t j = i;
	    if (words) {
		while (j < s.size() && s[j] != ' ')
		    j++;
		if (j > i)
		    v.push_back (s.substr (i, j - i));
		i = j + 1;
		continue;
	    }
	    auto digit = [&] (size_t k) { return (k < s.size() && s[k] >= '0' && s[k] <= '9'); };
	    if (digit (i) || (s[i] == '-' && digit (i + 1))) {
		for (j = i + 1; digit (j); )
		    j++;
		if (j < s.size() && s[j] == '.')
		    for (j++; digit (j); )
			j++;
		if (j < s.size() && s[j] == 'e' && (digit (j + 1) || digit (j + 2)))
		    for (j += 2; digit (j); )
			j++;
	    } else
		while (j < s.size() && !digit (j) && !(s[j] == '-' && digit (j + 1)))
		    j++;
	    v.push_back (s.substr (i, j - i));
	    i = j;
	}
	return (v);
}

static inline bool
ew_near (const std::string &a, const std::string &b)
{
	const char d = a[a.size() - 1], e = b[b.size() - 1];
	if (d < '0' || d > '9' || e < '0' || e > '9')
	    return (false);
	size_t pa = a.find ('.'), pb = b.find ('.');
	int na = pa == std::string::npos ? 0 : (int)(a.size() - pa - 1), nb = pb == std::string::npos ? 0 : (int)(b.size() - pb - 1);
	double x = atof (a.c_str()), y = atof (b.c_str()), diff = fabs (x - y);
	if (std::max (fabs (x), fabs (y)) < 1e-12)
	    return (true);		/* cos (90 degrees) and the like */
	if (a.find ('e') != std::string::npos || b.find ('e') != std::string::npos)
	    return (diff <= 1e-8*fabs (y));
	if (na == 0 && nb == 0)
	    return (diff <= 1);
	return (diff <= 2.01*pow (10., -std::max (na, nb)) || diff <= 1e-8*fabs (y));
}

static inline bool
ew_line (std::string a, std::string b)
{
	if (a == b)
	    return (true);
	for (std::string *s : {&a, &b}) {
	    size_t p;
	    while ((p = s->find ("-nan(ind)")) != std::string::npos || (p = s->find ("nan(ind)")) != std::string::npos)
		s->replace (p, s->find (')', p) + 1 - p, "nan");
	    while ((p = s->find ("-nan")) != std::string::npos)
		s->erase (p, 1);
	    for (const char *h : {"hash ", "inside "})
		if ((p = s->find (h)) != std::string::npos) {
		    size_t q = p += std::string (h).size();
		    while (q < s->size() && (*s)[q] != ' ')
			q++;
		    s->replace (p, q - p, "*");
		}
	}
	std::vector<std::string> x = ew_split (a, true), y = ew_split (b, true);
	std::sort (x.begin(), x.end());
	std::sort (y.begin(), y.end());
	if (x == y)
	    return (true);
	double t1, t2;
	if (sscanf (a.c_str(), " end n %*d t %lf", &t1) == 1 && sscanf (b.c_str(), " end n %*d t %lf", &t2) == 1 &&
									fabs (t1) > 1000 && fabs (t2) > 1000)
	    return (true);
	x = ew_split (a, false);
	y = ew_split (b, false);
	if (x.size() != y.size())
	    return (false);
	for (size_t i = 0; i < x.size(); i++)
	    if (x[i] != y[i] && !ew_near (x[i], y[i]))
		return (false);
	return (true);
}

/* whether out is as expected; says how many lines differ in the ways above */
static inline bool
ew_same (const std::string &exp, const std::string &out)
{
	if (exp == out)
	    return (true);
#ifdef _WIN32
	size_t i = 0, j = 0;
	int n = 0, ndiff = 0;
	while (i < exp.size() && j < out.size()) {
	    size_t ie = std::min (exp.find ('\n', i), exp.size()), je = std::min (out.find ('\n', j), out.size());
	    std::string e = exp.substr (i, ie - i), o = out.substr (j, je - j);
	    n++;
	    if (e != o) {
		ndiff++;
		if (!ew_line (o, e)) {
		    printf ("line %d\n  expected: %s\n  got:      %s\n", n, e.c_str(), o.c_str());
		    return (false);
		}
	    }
	    i = ie + 1;
	    j = je + 1;
	}
	if (i < exp.size() || j < out.size() || ndiff*50 > n)
	    return (false);
	printf ("%d of %d lines differ from Linux in the last digit or the order only\n", ndiff, n);
	return (true);
#else
	return (false);
#endif
}

#endif /* EXPECTED_WIN_H */
