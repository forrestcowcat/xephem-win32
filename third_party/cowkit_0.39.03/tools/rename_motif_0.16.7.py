#!/usr/bin/env python3
# CowKit 0.16.7 (requested by Forrest Cowcat, 2026-12-01: "原版的名不变  拿纯C++ 实现 qt没有的东西"):
# cowkit_motif keeps Motif's and X's own names -- XmDrawingArea, XmAddWMProtocolCallback,
# XSetFunction, XLoadQueryFont -- without the "Qt" the port put at the end; the namespace
# cowkit::motif keeps them apart from a real Motif's.  Names the port made up (Motif / X have no
# such function) only lose the "Qt" too; bLookUpX11ColorName (no "Qt") stays.  Run once on
# 0.16.6's tree, then tools/move_from_consed/move_fonts.py (bdf2ttf.py's header):
#   python3 -I tools/rename_motif_0.16.7.py <cowkit dir>
# Not renamed: the type vocabulary of Xt/xtTypes_qt.h, X's GC values GXcopy / GXxor, member
# functions, file names (they follow Motif's headers: Xm/DrawingA.h -> Xm/DrawingA_qt.h).  Not
# touched: CHANGES.md / TESTS.md (history), tools/move_from_consed/*.py (records of how each move
# was made, with the names of then), the consed_diff stubs (only their header sentence) and every
# Consed name in the consed_diff programs (Consed's classes, written ::XmDrawingAreaQt there).
import os, re, sys

ROOT = sys.argv[1]
NAMES = [   # old -> new
   ('XmDrawingAreaQt', 'XmDrawingArea'),                      # Motif's widget class
   ('XmScrolledWindowQt', 'XmScrolledWindow'),                # Motif's widget class
   ('XmScrollBarQt', 'XmScrollBar'),                          # Motif's widget class
   ('XmFormQt', 'XmForm'),                                    # Motif's widget class
   ('XmAddWMProtocolCallbackQt', 'XmAddWMProtocolCallback'),  # Motif's function
   ('XSetFunctionQt', 'XSetFunction'),                        # Xlib's function
   ('XLoadQueryFontQt', 'XLoadQueryFont'),                    # Xlib's function
   ('XmMenuHelpWidgetQt', 'XmMenuHelpWidget'),                # the port's (Motif: resource XmNmenuHelpWidget)
   ('XtSetForegroundBackgroundQt', 'XtSetForegroundBackground'),  # the port's (Xt: XtSetValues)
   ('XtGetForegroundBackgroundQt', 'XtGetForegroundBackground'),  # the port's (Xt: XtGetValues)
   ('FitToFontOnChangeQt', 'FitToFontOnChange'),              # the port's
   ('sameWidthQt', 'sameWidth'),                              # the port's
]
OLD_HEADER = (" * Motif or X code is used). Class and type names follow Motif / X so that ported code keeps its\n"
              " * call sites. Needs Qt (Widgets).")
NEW_HEADER = (" * Motif or X code is used). Names are Motif's / X's own (XmDrawingArea, XSetFunction ...),\n"
              " * in namespace cowkit::motif, so that ported code keeps its call sites. Needs Qt (Widgets).")

# comments that tell the history keep the name the class had then (Consed 26's XmDrawingAreaQt)
HISTORY = [
   ("26's XmDrawingArea (xlibOnQt.cpp", "26's XmDrawingAreaQt (xlibOnQt.cpp"),
   ("As in 26 (class XmDrawingArea,", "As in 26 (class XmDrawingAreaQt,"),
]
# the consed_diff stubs keep Consed's names; only their CowKit header sentence changes
STUBS = [os.path.join(ROOT, 'cowkit_motif/tests/consed_diff/stubs/motifutils.h')]
# tools/bdf2ttf.py takes its header from tools/cowkit_motif_header.txt: run
# tools/move_from_consed/move_fonts.py after this script

def files():
   for d in ('cowkit_motif', 'cowkit_originals'):
      for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
         if os.sep + 'stubs' in dp: continue
         for f in fn:
            if f.endswith(('.h', '.cpp', '.txt', '.py')): yield os.path.join(dp, f)
   yield os.path.join(ROOT, 'README.md')
   yield os.path.join(ROOT, 'tools/cowkit_motif_header.txt')

nFiles = 0
for p in files():
   t = open(p, encoding='utf-8').read()
   t0 = t
   t = t.replace(OLD_HEADER, NEW_HEADER)
   for old, new in NAMES:
      t = t.replace('ck::' + old, 'ck::' + new).replace('motif::' + old, 'motif::' + new)
      # elsewhere: not after "::" (Consed's classes in the consed_diff programs are written ::Name)
      t = re.sub(r'(?<!:)\b' + old + r'\b', new, t)
      # constructors / destructors defined out of the class: New::Old( and New::~Old(
      t = re.sub(r'\b' + new + r'::(~?)' + old + r'\b', new + r'::\1' + new, t)
   for done, then in HISTORY:
      t = t.replace(done, then)
   if t != t0:
      open(p, 'w', encoding='utf-8').write(t); nFiles += 1
      print('renamed in', os.path.relpath(p, ROOT))
for p in STUBS:
   t = open(p, encoding='utf-8').read()
   t2 = t.replace(OLD_HEADER, NEW_HEADER)
   if t2 != t:
      open(p, 'w', encoding='utf-8').write(t2); nFiles += 1
      print('header in', os.path.relpath(p, ROOT))
print(nFiles, 'files')
