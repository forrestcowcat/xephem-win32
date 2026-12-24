#!/bin/sh
# start the freshly built xephem with the data in this tree
# [patched] 13: the data folder through TELHOME (XEphem looks at $TELHOME/xephem before the ShareDir
# resource), so each unpacked version uses its own data and ~/.xephem/XEphem is left alone
here=$(cd "$(dirname "$0")" && pwd)
TELHOME="$here/GUI" exec "$here/build/xephem" "$@"
