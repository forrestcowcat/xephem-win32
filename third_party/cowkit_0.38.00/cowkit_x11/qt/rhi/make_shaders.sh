#!/bin/sh
# make_shaders.sh -- CowKit 0.37.7 (requested by Forrest Cowcat): bakes cowkit_x11's QRhi presenter
# shaders into .qsb files (kept in the tree, so a build needs no Qt Shader Tools).  Run from this
# folder with Qt's qsb (Qt Shader Tools; or PySide6's: pip install PySide6-Addons, .../PySide6/qsb):
#     sh make_shaders.sh /path/to/qsb
# --qt6 = GLSL 100 es / 120 / 150, HLSL 5.0 (D3D11 / D3D12), MSL 1.2; --qsbversion 65: the file
# format of Qt 6.5 (qsb offers 64, 65 or the newest), which every Qt 6.6+ reads (QRhi public).
set -e
QSB=${1:-qsb}
for f in present.vert present.frag shape.vert shape.frag sprite.frag; do   # 0.37.35.17: + shape, sprite
    "$QSB" --qsbversion 65 --qt6 -o "$f.qsb" "$f"
done
