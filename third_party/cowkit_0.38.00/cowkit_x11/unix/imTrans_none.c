/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * imTrans_none.c -- CowKit 0.37.42.00, requested by Forrest Cowcat: cowkit_x11 where there is no Windows.  libX11's imTrans.c (the
 * connection to an X input method server) is a Windows-only copy in the libX11 tree cowkit_x11 builds
 * from (VcXsrv's); there is no X server here for such a server to be found through, so opening
 * one says "no", which is what a Unix libX11 does without XMODIFIERS=@im=...
 */
#include <X11/Xlib.h>
#include "Xlibint.h"
#include "Xlcint.h"
#include "Ximint.h"

Bool _XimTransConf(Xim im, char *address)
{
    (void)im;
    (void)address;
    return False;
}
