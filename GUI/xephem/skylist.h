#ifndef _SKYLIST_H
#define _SKYLIST_H

/* include file to hook skyviewmenu.c and skylist.c together.
 */

/* [patched] 36: the Obj.flags / TSky flags values OBJF_* are in data/skydraw.h (labels are drawn
 * there) */
#include "skydraw.h"

extern void sl_manage(void);
extern void sl_unmanage(void);

#endif /* _SKYLIST_H */
