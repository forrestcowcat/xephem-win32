#!/bin/bash
#
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
# follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
# The harness for the macOS window size hook (not part of the build): GNUstep or AppKit, Qt 6.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# Permission is hereby granted, free of charge, to any person obtaining a copy of this software
# and associated documentation files, to deal in the software without restriction, subject to
# the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
#
# CowKit 0.36.0 harness for the macOS window size hook. Linux with GNUstep (libgnustep-gui-dev, gnustep-back,
# clang), Qt 6 and a CowKit build: CKB=<CowKit build folder> bash run.sh <qt prefix> [the .mm to test]; a display (Xvfb) is needed for GNUstep's windows.
set -e
QT=${1:-/opt/qt612}; HERE=$(cd "$(dirname "$0")" && pwd); CK=$(cd "$HERE/../.." && pwd)
MM=${2:-$CK/cowkit_juce/juce_gui_basics/native/NativeWindowConstrainer_mac.mm}
QI="-I$QT/include/qt6 -I$QT/include/qt6/QtCore -I$QT/include/qt6/QtGui -I$QT/include/qt6/QtWidgets"
[ -d "$QT/include/qt6" ] || QI="-I$QT/include -I$QT/include/QtCore -I$QT/include/QtGui -I$QT/include/QtWidgets"
OBJ=$(gnustep-config --objc-flags | sed 's/-MMD -MP//; s/-Wall//')
GCCOBJC=$(dirname "$(dirname "$(find /usr/lib/gcc -name objc.h -path '*include/objc/*' | head -1)")")
FLAGS="-DCOWKIT_MAC_CONSTRAINER_HARNESS -std=c++17 -x objective-c++ -fobjc-runtime=gcc $OBJ -I$GCCOBJC -I$CK $QI -fPIC -include $HERE/gnustep_compat.h"
CKB=${CKB:?CKB: a CowKit build folder (libcowkit_juce_qt.a)}
OUT=${OUT:-/tmp/mac_constrainer_harness}; mkdir -p "$OUT"
clang++ $FLAGS -c "$MM" -o "$OUT/hook.o"
clang++ $FLAGS -c "$HERE/harness.mm" -o "$OUT/harness.o"
clang++ "$OUT/hook.o" "$OUT/harness.o" -o "$OUT/harness" "$CKB/libcowkit_juce_qt.a" "$CKB/libcowkit_juce.a" \
  $(gnustep-config --gui-libs)   -L$QT/lib -Wl,-rpath,$QT/lib -lQt6Widgets -lQt6Gui -lQt6Core
QT_QPA_PLATFORM=offscreen "$OUT/harness"
