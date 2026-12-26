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
# The harness's negative controls (CowKit 0.36.0): each breaks one thing in a copy of the hook; the harness must
# fail. CKB=<CowKit build folder> bash negatives.sh <qt prefix>
HERE=$(cd "$(dirname "$0")" && pwd); M=$HERE/../../cowkit_juce/juce_gui_basics/native/NativeWindowConstrainer_mac.mm
N=$HERE/../../cowkit_juce/juce_gui_basics/native/negative_tmp.mm; caught=0; total=0
neg() {
  total=$((total+1)); cp "$M" "$N"; sed -i "$2" "$N"
  if cmp -s "$M" "$N"; then echo "$1: the change did not apply"; return; fi
  r=$(OUT=/tmp/mac_constrainer_negative bash "$HERE/run.sh" "${QT:-/opt/qt612}" "$N" 2>&1 | grep -v autorelease | grep -E "scenarios|FAIL line" | head -2 | tr '\n' ' ')
  case "$r" in *FAIL*) caught=$((caught+1)); echo "$1 caught: $r";; *) echo "$1 NOT caught: $r";; esac
}
QT=${1:-/opt/qt612}
neg "N1 the bottom edge worked out wrong" 's/state.is_stretching_bottom = pos.y() == original.y()/state.is_stretching_bottom = pos.y() != original.y()/'
neg "N2 the top left not kept" '/frame_rect.origin.y -= proposed_frame_size.height/d'
neg "N3 Qt's own method not called" 's/if (class_respondsToSelector(state->original_class/if (false \&\& class_respondsToSelector(state->original_class/'
neg "N4 no resizeStart" 's/    state->constrainer->resizeStart();/    ;/'
neg "N5 the hook kept after closing" 's/    removeHook(static_cast<NSWindow\*>(\[notification object\]));/    ;/'
neg "N6 no limits" 's/total = total.united(screen->availableGeometry());/total = QRect();/'
rm -f "$N"; echo "negatives: $caught / $total caught"
