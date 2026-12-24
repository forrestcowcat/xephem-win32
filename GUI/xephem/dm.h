#ifndef _DM_H
#define _DM_H

/* used by funcs who want to print like datamenu */

#include "datatable.h"	/* [patched] 19: DMCol moved to data/datatable.h */

extern int dm_colHeader (DMCol c, char str[]);
extern int dm_colFormat (Now *np, Obj *op, RiseSet *rp, DMCol c, char *str);


#endif /* _DM_H */
