#!/bin/sh
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
# Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
# in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
# make_qsb_qt5.sh <qsb of Qt Shader Tools 5.15> -- the .qsb here (QSB format 5,
# which Qt 5.15 reads; Qt 6's qsb writes one it cannot read).  HLSL 30 is for
# Direct3D 9, which has no HDR.  dxbcForQsb_qt5 then adds the bytecode on Windows.
QSB="$1"
[ -x "$QSB" ] || { echo "usage: $0 <qsb from Qt Shader Tools 5.15>"; exit 1; }
cd "$(dirname "$0")" || exit 1
FAILED=0
for s in rhiWidgetBlit_qt5.vert rhiWidgetBlit_qt5.frag rhiHdr_qt5.frag; do
   case "$s" in rhiHdr_*) HLSL="50";; *) HLSL="30,50";; esac
   "$QSB" --glsl "100 es,120,150" --hlsl "$HLSL" --msl 12 -o "$s.qsb" "$s" || FAILED=$((FAILED+1))
done
echo "failed: $FAILED"
exit $FAILED
