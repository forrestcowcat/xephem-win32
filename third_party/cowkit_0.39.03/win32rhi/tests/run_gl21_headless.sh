#!/bin/sh
# Linux (0.37.35.01): build and run gl21_headless.cpp (needs g++, libEGL, libGL and Mesa; Debian / Ubuntu:
# apt install libegl-dev libgl-dev libgl1-mesa-dri). Writes win32rhi/out/gl21_headless.log.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out="$here/../out"
mkdir -p "$out"
python3 - "$here/../opengl/rhi_opengl.cpp" "$out/shaders.h" <<'PY'
import re, sys
s = open(sys.argv[1], encoding='utf-8').read()
out = []
for n in ('vs21', 'fs21'):
    m = re.search(r'constexpr char ' + n + r'\[\] = (R"\(.*?\)");', s, re.S)
    out.append('static const char %s[] = %s;' % (n, m.group(1)))
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
PY
g++ -std=c++17 -O1 -Wall -Wextra -I"$out" "$here/gl21_headless.cpp" -o "$out/gl21_headless" -lEGL -lGL 2>&1 | tee "$out/gl21_headless_build.log"
"$out/gl21_headless" 2>&1 | tee "$out/gl21_headless.log"
