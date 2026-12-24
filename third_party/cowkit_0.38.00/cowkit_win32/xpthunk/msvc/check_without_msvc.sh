#!/bin/bash
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# check_without_msvc.sh -- cowkit_win32/xpthunk/msvc (cowkit 0.16.16): what can be checked of the MSVC
# form on Linux, without MSVC (how part 6 checked it):
#   1. gen_slots.py --check: the .asm files are what the sources make;
#   2. the C++ in its MSVC form (-DXPTHUNK_MSVC_SLOTS), i686 and x86_64, with -Wall -Wextra: no
#      warning; on i686 every XPTHUNK's argbytes is checked against its stdcall size at compile time;
#   3. the .asm assembled with llvm-ml (MASM syntax; OPTION CASEMAP left out, which llvm-ml does not
#      know and does not need), x86 with /safeseh;
#   4. both tests linked with lld from those objects: no thunked function is still imported;
#   5. (with YY-Thunks' export lists) every import of the i686 tests exists on XP (5.1.2600), every
#      import of the x86_64 tests on Vista x64 (6.0.6000) -- except msvcrt's _wgetenv_s / swprintf_s
#      used by xpthunk_test, which only MinGW's C runtime needs (MSVC brings its own);
#   6. every function in qt612_needs.txt (what Qt 6.12.1 imports and XP / Vista x64 lack) is thunked.
#   check_without_msvc.sh <work dir> [<YY-Thunks dir>]
# Needs: python3, i686- and x86_64-w64-mingw32-g++, clang++, ld.lld, llvm-ml, llvm-readobj.
# Exit code: the number of failed checks.  Not checked here: real cl.exe / ml.exe, running anything.
set -u
HERE=$(cd "$(dirname "$0")" && pwd); XP=$(dirname "$HERE"); W=$(readlink -f "$1"); YY=${2:-}
ML=$(command -v llvm-ml || ls /usr/lib/llvm-*/bin/llvm-ml 2>/dev/null | tail -1)
FAIL=0; ok() { echo "ok   $1"; }; bad() { echo "FAIL $1"; FAIL=$((FAIL + 1)); }
mkdir -p "$W"
python3 "$HERE/gen_slots.py" --check > "$W/gen.log" 2>&1 && ok "gen_slots.py --check ($(cat "$W/gen.log"))" || bad "gen_slots.py --check: $(cat "$W/gen.log")"
LEFT=$(grep -v '^#' "$HERE/qt612_needs.txt" | awk '{print $1}' | grep -vFxf <(grep -v '^#' "$HERE/functions.txt" | awk '{print $1}') | tr '\n' ' ')
[ -z "$LEFT" ] && ok "every function Qt 6.12.1 needs ($(grep -vc '^#' "$HERE/qt612_needs.txt")) is thunked" || bad "Qt 6.12.1 needs, not thunked: $LEFT"
for A in i686 x86_64; do
   O="$W/$A"; rm -rf "$O"; mkdir -p "$O"; : > "$O/build.log"
   for f in "$XP"/src/*.cpp; do
      $A-w64-mingw32-g++ -O2 -std=gnu++11 -Wall -Wextra -fno-exceptions -fno-rtti -DXPTHUNK_MSVC_SLOTS -c "$f" -o "$O/$(basename "$f" .cpp).o" 2>> "$O/build.log"
   done
   for t in xpthunk_test xpthunk_qt6_test xpthunk_qt6_test_win8; do
      $A-w64-mingw32-g++ -O2 -std=gnu++11 -Wall -Wextra -c "$XP/test/$t.cpp" -o "$O/test_$t.o" 2>> "$O/build.log"
   done
   [ -s "$O/build.log" ] && bad "$A: C++ (MSVC form) has warnings or errors: $O/build.log" || ok "$A: C++ (MSVC form) 0 warnings"
   if [ $A = i686 ]; then sed '/^OPTION CASEMAP/d' "$HERE/xpthunk_slots_x86.asm" > "$O/slots.asm"; M="-m32 /safeseh"; else sed '/^OPTION CASEMAP/d' "$HERE/xpthunk_slots_x64.asm" > "$O/slots.asm"; M="-m64"; fi
   "$ML" $M /c /Fo "$O/slots.obj" "$O/slots.asm" > "$O/ml.log" 2>&1 && [ ! -s "$O/ml.log" ] && ok "$A: .asm assembled, no messages" || bad "$A: llvm-ml: $O/ml.log"
   THUNK=$(ls "$O"/xpthunk_*.o | grep -v msvcrt)
   for t in xpthunk_test xpthunk_qt6_test; do
      EXTRA=; [ $t = xpthunk_qt6_test ] && EXTRA="$O/test_xpthunk_qt6_test_win8.o"   # (0.23.7)
      clang++ --target=$A-w64-windows-gnu -fuse-ld=lld -static-libgcc -static-libstdc++ $THUNK "$O/slots.obj" "$O/test_$t.o" $EXTRA -o "$O/$t.exe" \
         -lshell32 -lole32 -liphlpapi -ldwmapi -lpsapi > "$O/link_$t.log" 2>&1 && ok "$A: $t linked" || { bad "$A: $t link: $O/link_$t.log"; continue; }
      llvm-readobj --coff-imports "$O/$t.exe" | awk '/Name: .*\.dll/{d=tolower($2)} /Symbol:/{print d, $2}' > "$O/$t.imports"
      LEFT=$(grep -v '^#' "$HERE/functions.txt" | awk '{print $1}' | grep -Fxf - <(awk '{print $2}' "$O/$t.imports") | tr '\n' ' ')
      [ -z "$LEFT" ] && ok "$A: $t imports none of the $(grep -vc '^#' "$HERE/functions.txt") thunked functions" || bad "$A: $t still imports: $LEFT"
      if [ -n "$YY" ]; then
         if [ $A = i686 ]; then LIST="$YY/src/YY.Depends.Analyzer/Config/x86/5.1.2600.txt"; OS="XP"; else LIST="$YY/src/YY.Depends.Analyzer/Config/x64/6.0.6000.txt"; OS="Vista x64"; fi
         MISSING=$(python3 - "$LIST" "$O/$t.imports" <<'PY'
import sys, collections
ex = collections.defaultdict(set); cur = None
for l in open(sys.argv[1], encoding='utf-8', errors='replace'):
    l = l.strip()
    if l.startswith('['): cur = l[1:-1].lower()
    elif cur and '=' in l: ex[cur].add(l.split('=', 1)[1])
for l in open(sys.argv[2]):
    dll, sym = l.split()
    if sym not in ex.get(dll, ()) and not (dll == 'msvcrt.dll' and sym in ('_wgetenv_s', 'swprintf_s')):
        print(dll + ':' + sym, end=' ')
PY
)
         [ -z "$MISSING" ] && ok "$A: $t loads on $OS (every import is there)" || bad "$A: $t needs what $OS lacks: $MISSING"
      fi
   done
done
echo "$FAIL failed"
exit $FAIL
