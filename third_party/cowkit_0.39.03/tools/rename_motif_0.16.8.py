#!/usr/bin/env python3
# CowKit 0.16.8 (requested by Forrest Cowcat, 2026-12-01, answering part 4: X11's colour-name lookup
# gets no name of its own -- "不另起"): bLookUpX11ColorName (the Consed port's name) becomes
# XParseColor, the Xlib function that turns an X11 colour name (or "#rrggbb") into a colour.  The
# arguments stay CowKit's (const char*, QColor&; no Display / Colormap / XColor).  Run once on
# 0.16.7's tree:
#   python3 -I tools/rename_motif_0.16.8.py <cowkit dir>
# Same rules as rename_motif_0.16.7.py: not after "::" (Consed's ::bLookUpX11ColorName in the
# consed_diff programs stays), not in CHANGES.md / TESTS.md / tools/move_from_consed / the stubs.
import os, re, sys

ROOT = sys.argv[1]
OLD, NEW = 'bLookUpX11ColorName', 'XParseColor'

def files():
   for d in ('cowkit_motif', 'cowkit_originals'):
      for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
         if os.sep + 'stubs' in dp: continue
         for f in fn:
            if f.endswith(('.h', '.cpp', '.txt', '.py')): yield os.path.join(dp, f)
   yield os.path.join(ROOT, 'README.md')

nFiles = 0
for p in files():
   t = open(p, encoding='utf-8').read()
   t0 = t
   t = t.replace('ck::' + OLD, 'ck::' + NEW).replace('motif::' + OLD, 'motif::' + NEW)
   t = re.sub(r'(?<!:)\b' + OLD + r'\b', NEW, t)
   if p.endswith('x11ColorNames_qt.h') and "was the Consed port's ::bLookUpX11ColorName" not in t:
      old = '// resort.  Returns false for an unknown name, as XAllocNamedColor did.\nbool XParseColor('
      assert t.count(old) == 1
      t = t.replace(old, '// resort.  Returns false for an unknown name, as XAllocNamedColor did.\n'
                         '// (CowKit 0.16.8: named after Xlib\'s XParseColor, which also turns a colour name\n'
                         '// into a colour; was the Consed port\'s ::bLookUpX11ColorName.  The arguments are\n'
                         '// CowKit\'s: no Display, Colormap or XColor.)\nbool XParseColor(')
   if t != t0:
      open(p, 'w', encoding='utf-8').write(t); nFiles += 1
      print('renamed in', os.path.relpath(p, ROOT))
print(nFiles, 'files')
