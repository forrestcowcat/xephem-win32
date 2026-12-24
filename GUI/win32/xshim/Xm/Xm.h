/* 48: GUI/xephem/fallbacks.cpp is built into the Windows interface too (its resource defaults);
 * all it needs from Motif is the String type, as _CONST_X_STRING makes it.  Requested by
 * Forrest Cowcat. */
#ifndef XEPHEM_WIN32_XM_SHIM_H
#define XEPHEM_WIN32_XM_SHIM_H
#include <stddef.h>	/* NULL */
typedef const char *String;
#endif
