# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_win32/xpthunk
# xpcheck.py XP_EXPORTS IMPORTS [YY_LIST]
# XP_EXPORTS: YY-Thunks' src/YY.Depends.Analyzer/Config/x86/5.1.2600.txt (MIT,
# https://github.com/Chuyu-Team/YY-Thunks): every DLL export of XP RTM.
# IMPORTS: "module dll function" lines from imports.py; YY_LIST from yy_list.py.
# Prints the imports XP (5.1.2600) does not export.
# Marks those YY-Thunks lists as added in an XP service pack ("XP SPn") and
# those YY-Thunks can thunk ("yy").
import sys, re
exp = {}; dll = None
for l in open(sys.argv[1], encoding='utf-8', errors='replace'):
    l = l.strip()
    m = re.match(r'\[(.+)\]$', l)
    if m: dll = m.group(1).lower(); exp.setdefault(dll, set()); continue
    if '=' in l and dll: exp[dll].add(l.split('=', 1)[1])
yy = {}
if len(sys.argv) > 3:
    for l in open(sys.argv[3]):
        p = l.split()
        if len(p) == 3: yy.setdefault(p[1], p[2])
for l in open(sys.argv[2]):
    f, d, n = l.split()
    if d.startswith('lib') or d.startswith('qt5') : continue   # MinGW runtime / Qt itself: checked on their own
    if d not in exp:
        print(f, d, n, 'NO-DLL-ON-XP'); continue
    if n not in exp[d]:
        t = yy.get(n, '')
        tag = 'XP-SP' if t.startswith('__WindowsNT5_1_SP') else ('yy:' + t if t else 'NOT-IN-YY')
        print(f, d, n, tag)
