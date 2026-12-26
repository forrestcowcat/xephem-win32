#!/usr/bin/env python3
# CowKit 0.16.8 (requested by Forrest Cowcat): the new layer cowkit_win32, first piece moved from the
# Consed Qt port (skeleton29_v29.2.5.64), where it was the port's own code.  Run:
#   python3 -I tools/move_from_consed/move_win32.py <consed dir> <cowkit dir>
# Every change is here; nothing is changed by hand afterwards.
#   Consed                                       CowKit
#   askUserForAceFile_qt.h / .cpp                cowkit_win32/shlobj_qt.h / .cpp
# The file is named after the Windows SDK header the API comes from (SHBrowseForFolderW: shlobj.h);
# the function keeps the port's name (soClassicBrowseForFolder: Windows has no function of that
# name), in namespace cowkit::win32.  Windows only, as in Consed.
import os, sys

SRC, DST = sys.argv[1], sys.argv[2]
HEADER = open(os.path.join(DST, 'tools/cowkit_win32_header.txt'), encoding='utf-8').read().rstrip('\n')

def once(t, old, new, name):
    n = t.count(old)
    if n != 1: sys.exit(f'{name}: expected 1 match, found {n}: {old[:80]!r}')
    return t.replace(old, new)

def replace_header(t, rel):
    lines = t.split('\n')
    assert lines[0] == '/*' and 'Forrest Cowcat' in lines[1], rel
    end = lines.index(' */')
    note = ["CowKit 0.16.8: moved from the Consed Qt port (29.2.5.64, " + rel + "), where it was the",
            "port's own code (Consed's original code has nothing of it).  The comments still tell of",
            "Consed, where it was first used."]
    return HEADER + '\n' + ''.join('// ' + l + '\n' for l in note) + '\n'.join(lines[end + 1:])

def write(rel, t):
    p = os.path.join(DST, rel); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w', encoding='utf-8').write(t if t.endswith('\n') else t + '\n'); print('wrote', rel)

def read(rel):
    return open(os.path.join(SRC, rel), encoding='utf-8').read()

# ---- shlobj_qt.h
t = replace_header(read('askUserForAceFile_qt.h'), 'askUserForAceFile_qt.h')
t = once(t, '// askUserForAceFile_qt.h -- Qt port only (see askUserForAceFile_qt.cpp)\n'
            '#ifndef askUserForAceFile_qt_included\n#define askUserForAceFile_qt_included\n',
         '// shlobj_qt.h -- the classic Windows folder browser (shlobj.h\'s SHBrowseForFolderW) for a Qt\n'
         '// program (see shlobj_qt.cpp).  Windows only: on the other systems the header is empty.\n'
         '#ifndef COWKIT_WIN32_SHLOBJ_QT_H\n#define COWKIT_WIN32_SHLOBJ_QT_H\n', 'h')
t = once(t, '#include <QString>\n\nclass QWidget;\n',
         '#include <QString>\n\n// (CowKit: QT_FORWARD_DECLARE_CLASS, so that a Qt built with a namespace works)\nQT_FORWARD_DECLARE_CLASS(QWidget)\n', 'h')
t = once(t, '#ifdef _WIN32\n', '#ifdef _WIN32\n\nnamespace cowkit::win32 {\n\n', 'h')
t = once(t, '// user cancelled (filePopupAndGetAceFilename.cpp)\n',
         '// user cancelled (Consed: filePopupAndGetAceFilename.cpp).  pParent (may be null) owns the\n'
         '// window; soTitle is the line above the folder tree.\n', 'h')
t = once(t, '                                  const QString& soStartDir );\n#endif\n',
         '                                  const QString& soStartDir );\n\n}   // namespace cowkit::win32\n\n#endif\n', 'h')
write('cowkit_win32/shlobj_qt.h', t)

# ---- shlobj_qt.cpp
t = replace_header(read('askUserForAceFile_qt.cpp'), 'askUserForAceFile_qt.cpp')
t = once(t, '// askUserForAceFile_qt.cpp -- Qt port only.  Since v472 the ace file\n',
         '// shlobj_qt.cpp (Consed: askUserForAceFile_qt.cpp -- Qt port only.)  Since v472 the ace file\n', 'cpp')
t = once(t, '#include "askUserForAceFile_qt.h"\n', '#include <cowkit_win32/shlobj_qt.h>\n', 'cpp')
t = once(t, '#ifdef _WIN32\n// The classic Windows folder browser',
         '#ifdef _WIN32\nnamespace cowkit::win32 {\n\n// The classic Windows folder browser', 'cpp')
assert t.rstrip('\n').endswith('\n#endif'), 'cpp: the last #endif'
t = t.rstrip('\n')[:-len('#endif')] + '\n}   // namespace cowkit::win32\n#endif\n'
write('cowkit_win32/shlobj_qt.cpp', t)
