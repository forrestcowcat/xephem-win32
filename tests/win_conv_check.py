#!/usr/bin/env python3
# 44: list, without MSVC, the conversions MSVC /W3 warns about in our own code (C4244, C4267, C4305,
# C4018): clang aimed at 64-bit Windows (long 32 bits, size_t 64) only parses every file
# (-fsyntax-only) with -Wshorten-64-to-32 -Wfloat-conversion -Wimplicit-float-conversion -Wsign-compare.
# Needs clang and mingw-w64 (g++-mingw-w64-x86-64-posix).  Third-party code is not looked at.
#
#   cmake -S <tree> -B /tmp/bw -G Ninja -DCMAKE_TOOLCHAIN_FILE=<tree>/tests/win64-clang-toolchain.cmake \
#         -DXEPHEM_COWKIT_BACKEND=WIN32 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
#   python3 <tree>/tests/win_conv_check.py <tree> /tmp/bw            (prints the warnings, one per line)
#
# 46: also C4312 (a 32-bit int or enum cast to a pointer, as (XtPointer)MONTH for Xt callbacks), which
# clang does not warn about in C++: found with clang-query when it is installed (clang-query or
# clang-query-18); the casts go through (intptr_t) first.
#
# Not counted: int to float (C4244 does not name it; the few left are in view macros such as
# XCORD), float or double to bool (MSVC has no warning for it), and mingw's own FD_SET macro
# (SOCKET against int; MSVC's FD_SET is written differently).
import json, os, shlex, subprocess, sys, tempfile, concurrent.futures as cf
tree, bdir = os.path.abspath(sys.argv[1]), sys.argv[2]
OWN = ('libastro/', 'libip/', 'liblilxml/', 'data/', 'GUI/', 'tests/')
FLAGS = ['-Wno-everything', '-Wshorten-64-to-32', '-Wfloat-conversion', '-Wimplicit-float-conversion',
         '-Wno-implicit-int-float-conversion', '-Wsign-compare']
shim = tempfile.mkdtemp()
# CowKit's POSIX prelude has a pthread.h for MSVC; mingw's C++ library wants its own winpthreads one
open(os.path.join(shim, 'pthread.h'), 'w').write('#include "/usr/x86_64-w64-mingw32/include/pthread.h"\n')
jobs = []
for e in json.load(open(os.path.join(bdir, 'compile_commands.json'))):
    f = os.path.relpath(e['file'], tree)
    if not f.startswith(OWN): continue
    args = shlex.split(e['command']) if 'command' in e else e['arguments']
    a, skip = [args[0], '-I' + shim], False
    for x in args[1:]:
        if skip: skip = False; continue
        if x == '-o': skip = True; continue
        if x == '-c': continue
        if x == 'stdint.h' and a[-1] != '-include': a += ['-include', 'stdint.h']; continue   # CMake folds the second -include
        a.append(x)
    jobs.append((a + ['-fsyntax-only'] + FLAGS, e['directory']))
def run(j):
    p = subprocess.run(j[0], cwd=j[1], capture_output=True, text=True)
    return p.returncode, p.stderr
seen, fails = set(), 0
with cf.ThreadPoolExecutor(os.cpu_count() or 2) as ex:
    for rc, err in ex.map(run, jobs):
        fails += rc != 0
        for l in err.splitlines():
            if ' warning: ' not in l or "to 'bool'" in l or 'mingw32' in l: continue
            if '[-Wsign-compare]' in l and "'SOCKET'" in l: continue
            seen.add(l.replace(tree + '/', ''))
import re, shutil
cq = shutil.which('clang-query') or shutil.which('clang-query-18')
if cq:
    q = os.path.join(shim, 'q.txt')
    open(q, 'w').write('set output dump\nmatch castExpr(isExpansionInFileMatching("%s/(%s)"), '
                       'hasCastKind("CK_IntegralToPointer"))\n' % (re.escape(tree), '|'.join(o[:-1] for o in OWN)))
    db = os.path.join(shim, 'db'); os.makedirs(db)
    cc = json.load(open(os.path.join(bdir, 'compile_commands.json')))
    for e in cc:
        e['command'] = e['command'].replace(' stdint.h ', ' -include stdint.h ').replace('-include -include', '-include').replace(' ', ' -I' + shim + ' ', 1)
    json.dump(cc, open(os.path.join(db, 'compile_commands.json'), 'w'))
    files = [e['file'] for e in cc if os.path.relpath(e['file'], tree).startswith(OWN)]
    def runq(f):
        return subprocess.run([cq, '-p', db, '-f', q, f], capture_output=True, text=True).stdout
    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as ex:
        for out in ex.map(runq, files):
            L = out.split('\n')
            for i, l in enumerate(L):
                if not l.startswith('Binding') or i + 2 >= len(L): continue
                m = re.match(r"\w+ 0x\w+ <([^:,>]+:\d+:\d+)", L[i+1])
                t = re.findall(r"'([^']*)'", L[i+2])
                if m and m.group(1).startswith(tree + '/') and t and t[0] not in ('intptr_t', 'INT_PTR', 'LONG_PTR', 'UINT_PTR', 'ULONG_PTR', 'WPARAM', 'LPARAM', 'LRESULT', 'long long', 'unsigned long long', 'size_t', 'uintptr_t'):
                    seen.add('%s: warning: %s to pointer (MSVC C4312)' % (m.group(1).replace(tree + '/', ''), t[0]))
else:
    print('no clang-query: C4312 not checked', file=sys.stderr)
for l in sorted(seen): print(l)
print('WIN_CONV_CHECK: %d files, %d failed to parse, %d warnings' % (len(jobs), fails, len(seen)), file=sys.stderr)
