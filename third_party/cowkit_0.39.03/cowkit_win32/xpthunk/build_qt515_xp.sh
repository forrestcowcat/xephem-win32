#!/bin/bash
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_win32/xpthunk
#
# build_qt515_xp.sh -- Qt 5.15.2 (qtbase + qtwinextras) for Windows XP,
# cross-built on Linux / WSL (Ubuntu 24.04) with MinGW-w64 i686, every DLL
# and plugin linked with cowkit's xpthunk.o; and libwinpthread-1.dll
# relinked the same way (MinGW's own imports GetTickCount64).
#
#   ./build_qt515_xp.sh [PREFIX]        (default PREFIX: $HOME/qt515-i686-xp)
#
# Afterwards:
#   PREFIX/bin/qmake                 the qmake to build your program with
#   PREFIX/bin/*.dll, PREFIX/plugins the Qt DLLs and plugins to ship
#   PREFIX/cowkit/xpthunk.o          link it into your program too
#   PREFIX/cowkit/libwinpthread-1.dll  ship this one instead of MinGW's
#   PREFIX/cowkit/LICENSE, Qt_LGPLv3.txt  the licenses to ship with them
# Logs: build_qt515_xp/*.log (warnings are not hidden).
set -e
PREFIX=${1:-$HOME/qt515-i686-xp}
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$PWD/build_qt515_xp
mkdir -p "$WORK"
cd "$WORK"

echo "== packages"
sudo apt-get install -y g++-mingw-w64-i686-posix gcc-mingw-w64-i686-posix \
    libz-mingw-w64-dev perl python3 git make

echo "== cowkit xpthunk.o"
make -C "$HERE" ARCH=i686 > xpthunk.log 2>&1
mkdir -p "$PREFIX/cowkit"
cp "$HERE/i686/xpthunk.o" "$HERE/../../LICENSE" "$PREFIX/cowkit/"
XPTHUNK_OBJ=$PREFIX/cowkit/xpthunk.o

echo "== Qt 5.15.2 sources (GitHub)"
[ -d qtbase ] || git clone -q --depth 1 -b v5.15.2 https://github.com/qt/qtbase.git
[ -d qtwinextras ] || git clone -q --depth 1 -b v5.15.2 https://github.com/qt/qtwinextras.git
# gcc 11 and later: qfloat16.h / qendian.h use std::numeric_limits without
# <limits> (Qt fixed it in 5.15.3)
grep -q '#  include <limits>' qtbase/src/corelib/global/qglobal.h ||
    sed -i '/^#  include <utility>$/a #  include <limits>   // gcc 11+ (fixed upstream in 5.15.3)' \
        qtbase/src/corelib/global/qglobal.h
# the mkspec: win32-g++ + xpthunk.o in every link
cp -r "$HERE/qt/win32-g++-xpthunk" qtbase/mkspecs/

cp qtbase/LICENSE.LGPLv3 "$PREFIX/cowkit/Qt_LGPLv3.txt"

echo "== qtbase: configure"
mkdir -p qtbase-build
cd qtbase-build
../qtbase/configure -xplatform win32-g++-xpthunk \
    -device-option CROSS_COMPILE=i686-w64-mingw32- \
    -device-option XPTHUNK_OBJ="$XPTHUNK_OBJ" \
    -prefix "$PREFIX" -opensource -confirm-license -release -shared \
    -nomake examples -nomake tests -no-opengl -no-dbus -no-icu \
    -qt-zlib -qt-libpng -qt-libjpeg -qt-pcre -qt-harfbuzz \
    -no-sql-sqlite -no-sql-odbc -no-openssl > ../configure.log 2>&1
echo "== qtbase: build (an hour or more)"
make -j"$(nproc)" sub-src > ../qtbase.log 2>&1
make install > ../qtbase_install.log 2>&1
cd ..

echo "== qtwinextras"
mkdir -p qtwinextras-build
cd qtwinextras-build
"$PREFIX/bin/qmake" ../qtwinextras/qtwinextras.pro > ../qtwinextras.log 2>&1
make -j"$(nproc)" >> ../qtwinextras.log 2>&1
make install >> ../qtwinextras.log 2>&1
cd ..

echo "== libwinpthread-1.dll with xpthunk.o (same exports as MinGW's)"
ORIG=/usr/i686-w64-mingw32/lib/libwinpthread-1.dll
i686-w64-mingw32-objdump -p "$ORIG" |
    awk '/Ordinal\/Name Pointer\] Table/{f=1;next} f&&/^\t\[/{print $NF;next} f{exit}' > winpthread_exports.txt
( echo "LIBRARY libwinpthread-1.dll"; echo "EXPORTS"; cat winpthread_exports.txt ) > libwinpthread-1.def
i686-w64-mingw32-gcc -shared -o "$PREFIX/cowkit/libwinpthread-1.dll" libwinpthread-1.def "$XPTHUNK_OBJ" \
    -Wl,--whole-archive /usr/i686-w64-mingw32/lib/libwinpthread.a -Wl,--no-whole-archive \
    -static-libgcc -Wl,-s > winpthread.log 2>&1

echo "== done: $PREFIX"
grep -h -E ": (fatal )?error:|\*\*\* " ./*.log || true
