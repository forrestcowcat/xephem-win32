/* [patched] CowKit 0.37.15: stands in for the X server's dix-config.h (see mi_shim.h) */
#include "mi_shim.h"
/* [patched] 0.37.16: as the server's own configuration says on every system cowkit_x11 builds on (C99 /
   MSVC 2013 and later have cbrt), so miarc.c uses the C library's cbrt instead of defining its own */
#ifndef HAVE_CBRT
#define HAVE_CBRT 1
#endif
