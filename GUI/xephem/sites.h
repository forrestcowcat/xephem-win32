#ifndef _SITES_H
#define _SITES_H

/* interface to e_read_sites(). */

/* this is to form a list of sites: Site, in data/sitesfile.h since 40 */
#include "sitesfile.h"

extern void mm_setsite (Site *sp, int update);
extern void mm_sitename (const char *name);
extern char *mm_getsite (void);

extern int sites_get_list (Site **sipp);
extern int sites_search (const char *str);
extern void sites_manage (void);
extern void sites_abbrev (char *full, char ab[], int maxn);



#endif /* _SITES_H */
