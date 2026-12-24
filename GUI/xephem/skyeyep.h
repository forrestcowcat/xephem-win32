#ifndef _SKYEPEP_H
#define _SKYEPEP_H

/* include file to hook skyviewmenu.c and skyeyep.c together.
 */

/* [patched] 33: the struct is SVEyePiece of data/skydraw.h (Sky View draws eyepieces there) */
#include "skydraw.h"
typedef SVEyePiece EyePiece;

/* skyeyep.c */

extern void se_add (int aamode, double azra, double altdec);
extern void se_cursor (Cursor c);
extern int se_getlist (EyePiece **ep);
extern void se_unmanage(void);
extern void se_manage(void);
extern int se_isOneHere (int aamode, double azra, double altdec);
extern void se_del (int aamode, double azra, double altdec);


#endif /* _SKYEPEP_H */
