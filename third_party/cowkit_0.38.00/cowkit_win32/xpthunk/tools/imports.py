# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_win32/xpthunk
# imports.py FILE...: "dll function" for every PE import (i686-w64-mingw32-objdump -p)
import subprocess, sys, re
for f in sys.argv[1:]:
    out = subprocess.run(['i686-w64-mingw32-objdump', '-p', f], capture_output=True, text=True).stdout
    dll = None; inimp = False
    for l in out.split('\n'):
        m = re.match(r'\s*DLL Name: (\S+)', l)
        if m: dll = m.group(1).lower(); inimp = True; continue
        if inimp:
            m = re.match(r'\s+[0-9a-f]+\s+([0-9a-f]+)\s+(\S+)\s*$', l)
            if m and dll: print(f.split('/')[-1], dll, m.group(2))
            elif l.strip() == '' : pass
