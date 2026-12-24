#!/usr/bin/env python3
# CowKit 0.16.8 (requested by Forrest Cowcat): WslRunner into cowkit_originals, moved from the Consed
# Qt port (skeleton29_v29.2.5.64), where it was the port's own code.  Run:
#   python3 -I tools/move_from_consed/move_wsl.py <consed dir> <cowkit dir>
# Every change is here; nothing is changed by hand afterwards.
#   Consed                    CowKit
#   WslRunner.h / .cpp        cowkit_originals/process/WslRunner_qt.h / .cpp
# The class keeps its name and its functions (cowkit::originals::WslRunner).  File names end in _qt
# (CowKit: a file that needs Qt).  One addition: the folder under the WSL home that every command
# finds on its PATH was fixed at "~/tools" (Consed's); it is now setToolsFolder() / soToolsFolder(),
# "/tools" unless the program sets another, so Consed's behaviour is the default.
import os, sys

SRC, DST = sys.argv[1], sys.argv[2]
HEADER = open(os.path.join(DST, 'tools/cowkit_originals_header.txt'), encoding='utf-8').read().rstrip('\n')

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

# ---- WslRunner_qt.h
t = replace_header(read('WslRunner.h'), 'WslRunner.h')
t = once(t, '#ifndef WSLRUNNER_H\n#define WSLRUNNER_H\n', '#ifndef COWKIT_ORIGINALS_PROCESS_WSLRUNNER_QT_H\n#define COWKIT_ORIGINALS_PROCESS_WSLRUNNER_QT_H\n', 'h')
t = once(t, '#include <QString>\n\nclass WslRunner {\npublic:\n',
         '#include <QString>\n#include <QStringList>\n\nnamespace cowkit::originals {\n\nclass WslRunner {\npublic:\n'
         '   // CowKit 0.16.8: the folder under the WSL home ($HOME) that every command below finds\n'
         '   // on its PATH (after the PATH it already has): "/tools" (Consed\'s ~/tools) unless the\n'
         '   // program sets another, e.g. setToolsFolder( "/myapp/bin" ).  Not thread-safe: set it\n'
         '   // once at start.\n'
         '   static void setToolsFolder( const QString& soFolderUnderHome );\n'
         '   static QString soToolsFolder();\n\n', 'h')
t = once(t, '                             const QString& soDisplay, QString& soErr );\n};\n\n#endif',
         '                             const QString& soDisplay, QString& soErr );\n};\n\n}   // namespace cowkit::originals\n\n#endif', 'h')
write('cowkit_originals/process/WslRunner_qt.h', t)

# ---- WslRunner_qt.cpp
t = replace_header(read('WslRunner.cpp'), 'WslRunner.cpp')
t = once(t, '#include "WslRunner.h"\n', '#include <cowkit_originals/process/WslRunner_qt.h>\n', 'cpp')
t = once(t, '#include <QStringList>\n\nnamespace {\n', '#include <QStringList>\n\nnamespace cowkit::originals {\n\nnamespace {\n', 'cpp')
t = once(t, '   const char* WSL_TOOLS_DIR_SUFFIX = "/tools";\n}\n',
         '   // (CowKit 0.16.8: was const char* WSL_TOOLS_DIR_SUFFIX = "/tools"; now set by setToolsFolder)\n'
         '   QString WSL_TOOLS_DIR_SUFFIX = QStringLiteral( "/tools" );\n}\n\n'
         'void WslRunner :: setToolsFolder( const QString& soFolderUnderHome )\n{\n'
         '   WSL_TOOLS_DIR_SUFFIX = soFolderUnderHome;\n}\n\n'
         'QString WslRunner :: soToolsFolder()\n{\n   return WSL_TOOLS_DIR_SUFFIX;\n}\n', 'cpp')
# the folder is the program's now: one .arg( a, b ), so that a "%2" in it is not taken for the display
t = once(t, '      .arg( WSL_TOOLS_DIR_SUFFIX ).arg( soDisplay ) + soCommand;',
         '      .arg( WSL_TOOLS_DIR_SUFFIX, soDisplay ) + soCommand;   // (CowKit 0.16.8: one .arg)', 'cpp')
# Qt 6's indexOf gives a qsizetype (clang -Wshorten-64-to-32 warned on the int); same values
t = once(t, '         const int nNextSlash = soAfterPrefix.indexOf( \'/\' );',
         '         const qsizetype nNextSlash = soAfterPrefix.indexOf( \'/\' );   // (CowKit 0.16.8: was int)', 'cpp')
t = t.rstrip('\n') + '\n\n}   // namespace cowkit::originals\n'
write('cowkit_originals/process/WslRunner_qt.cpp', t)
