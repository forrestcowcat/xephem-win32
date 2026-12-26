# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_win32/xpthunk
# yy_list.py THUNKS_DIR: print "dll name min_target" for every YY-Thunks thunk
import re, sys, os, glob
out = []
for f in sorted(glob.glob(os.path.join(sys.argv[1], '*.hpp'))):
    stack = []
    lines = open(f, encoding='utf-8-sig', errors='replace').read().split('\n')
    i = 0
    while i < len(lines):
        l = lines[i].strip()
        if l.startswith('#if'):
            m = re.search(r'YY_Thunks_Target\s*<\s*(__Windows\w+)', l)
            stack.append(m.group(1) if m else None)
        elif l.startswith('#elif') or l.startswith('#else'):
            if stack: stack[-1] = None
        elif l.startswith('#endif'):
            if stack: stack.pop()
        elif l.startswith('__DEFINE_THUNK(') or l.startswith('__DEFINE_THUNK ('):
            blob = ' '.join(x.strip() for x in lines[i:i+8])
            args = [a.strip() for a in blob.split('(', 1)[1].split(',')]
            dll, name = args[0], args[4]
            tgt = [s for s in stack if s]
            out.append((dll.lower(), name, tgt[0] if tgt else '?'))
        i += 1
for d, n, t in out: print(d, n, t)
