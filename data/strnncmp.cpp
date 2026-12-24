/* strnncmp.cpp: moved out of objmenu.cpp, nothing in it needs a GUI. */

#include <ctype.h>
#include <string.h>

#include "xedata.h"

/* like strcmp() but ignores case and blanks and takes care to compare numerics
 * by value.
 */
int
strnncmp (char *s1, char *s2)
{
	int d;
	int p;
	int q = 0;

	do {
	    p = *s1;
	    if (p == ' ') {
		s1++;
		d = 0;
		continue;
	    }
	    q = *s2++;
	    if (q == ' ') {
		d = 0;
		continue;
	    }
	    s1++;
	    if (p <= '9' && isdigit(p) && isdigit(q)) {
		int np = 0, nq = 0;
		do {
		    np = np*10 + p - '0';
		    p = *s1;
		} while (isdigit(p) && s1++);
		do {
		    nq = nq*10 + q - '0';
		    q = *s2;
		} while (isdigit(q) && s2++);
		d = np - nq;
	    } else {
	        if (p >= 'a')
		    p -= ('a' - 'A');
	        if (q >= 'a')
		    q -= ('a' - 'A');
		d = p - q;
	    }
	} while (!d && (p || q));

	return (d);
}
