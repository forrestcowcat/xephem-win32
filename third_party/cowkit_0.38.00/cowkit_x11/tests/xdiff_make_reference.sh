#!/bin/sh
# xdiff_make_reference.sh -- (re)draw cowkit_x11/tests/xdiff_ref, xdifftest's reference pictures, with a real X
# server (tier 3b M4.5, requested by Forrest Cowcat). Linux (or WSL) with Xvfb and libX11's headers:
#   sudo apt install xvfb libx11-dev gcc xfonts-utils
#   sh cowkit_x11/tests/xdiff_make_reference.sh     (from CowKit's folder; moved from the Consed
#   tree's tools/ in CowKit 0.37.4, requested by Forrest Cowcat)
# The pictures are the X server's answers; commit them with the test. cowkit_x11 never writes them
# (xdifftest refuses --make-reference on it).
# [patched] CowKit 0.37.17 (tier 3a-M6), requested by Forrest Cowcat: the X server gets X.Org's misc-fixed
# fonts on its font path -- the same ISO 8859-1 BDFs cowkit_x11 compiles in (cowkit_x11/fonts), made into
# PCF by X.Org's bdftopcf -- and xfonttest's references (tests/xfont_ref) are written too.  "fixed" stays
# the server's own built-in font (built-ins first on the path).
set -e
gcc -O0 -Wall -Wextra -o /tmp/xdifftest_real cowkit_x11/tests/xdifftest.c -lX11
gcc -O0 -Wall -Wextra -o /tmp/xfonttest_real cowkit_x11/tests/xfonttest.c -lX11
FD=$(mktemp -d /tmp/xdiff_fonts.XXXXXX)
for f in cowkit_x11/fonts/*.bdf; do   # 0.37.23.04: + the B&H / Adobe ones (symb10 is FontSpecific)
  bdftopcf "$f" -o "$FD/$(basename "$f" .bdf).pcf"
done
mkfontdir "$FD"
Xvfb :77 -screen 0 640x480x24 -nolisten tcp -fp "built-ins,$FD/" >/tmp/xdiff_xvfb.log 2>&1 &
XVFB=$!
sleep 1
DISPLAY=:77 /tmp/xdifftest_real --make-reference cowkit_x11/tests/xdiff_ref
DISPLAY=:77 /tmp/xfonttest_real --make-reference cowkit_x11/tests/xfont_ref
kill $XVFB
