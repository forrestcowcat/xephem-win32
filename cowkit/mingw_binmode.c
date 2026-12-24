/* mingw_binmode.c: MSVC's binmode.obj for MinGW-w64, whose own binmode.o is empty: files opened with
 * "r" are read as they are, as on Linux.  In text mode ftell counts wrong in files with bare
 * newlines, and the moons' ephemeris (libastro/bdl.cpp) was read from the wrong place.
 * 52, requested by Forrest Cowcat. */
#include <fcntl.h>
#include <stdlib.h>

static void __attribute__((constructor))
binmode (void)
{
	_fmode = _O_BINARY;
}
