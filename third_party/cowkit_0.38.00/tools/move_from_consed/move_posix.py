#!/usr/bin/env python3
# CowKit 0.16.6 (requested by Forrest Cowcat): the new layer cowkit_posix, moved from the Consed
# Qt port (skeleton29_v29.2.5.64), where these were the port's own code.  Run:
#   python3 -I tools/move_from_consed/move_posix.py <consed dir> <cowkit dir>
# Every change is here; nothing is changed by hand afterwards.
#   Consed                                       CowKit
#   third_party/msvc_qt/msvcPosix_qt.h           cowkit_posix/msvc/msvcPosix.h
#   third_party/msvc_qt/unistd.h                 cowkit_posix/msvc/unistd.h
#   third_party/msvc_qt/strings.h                cowkit_posix/msvc/strings.h
#   textLine_qt.h                                cowkit_posix/stdio/textLine.h
#   killListOfProcessesAndDescendants_qt.cpp     cowkit_posix/process/killListOfProcessesAndDescendants.h/.cpp
# Not moved: msvc_qt/dirent.h (Toni Ronkko's), getopt.h / getopt.c (MinGW-w64's), regex.h (four
# lines mapping POSIX names to TRE's, tied to Consed's tre-0.9.0 folder) -- not Forrest Cowcat's
# work, or tied to a library that is not.
# File names: without _qt (none of them needs Qt; CowKit: a file that needs Qt ends in _qt).  The
# msvc headers keep POSIX's names (unistd.h, strings.h): a program puts cowkit_posix/msvc on its
# include path for MSVC and its sources include <unistd.h> unchanged.  They are C headers and
# macros: no namespace (the C files include them too).
import os, re, sys

SRC, DST = sys.argv[1], sys.argv[2]
HEADER = open(os.path.join(DST, 'tools/cowkit_posix_header.txt'), encoding='utf-8').read().rstrip('\n')

def once(t, old, new, name):
    n = t.count(old)
    if n != 1: sys.exit(f'{name}: expected 1 match, found {n}: {old[:80]!r}')
    return t.replace(old, new)

def note(rel, c_comment):
    text = ["CowKit 0.16.6: moved from the Consed Qt port (29.2.5.64, " + rel + "), where it was the",
            "port's own code (Consed's original code has nothing of it).  The comments still tell of",
            "Consed, where it was first used."]
    if c_comment:
        return '/* ' + '\n * '.join(text) + ' */\n'
    return ''.join('// ' + l + '\n' for l in text)

def replace_header(t, rel, c_comment):
    lines = t.split('\n')
    assert lines[0] == '/*' and 'Forrest Cowcat' in lines[1], rel
    end = lines.index(' */')
    return HEADER + '\n' + note(rel, c_comment) + '\n'.join(lines[end + 1:])

def write(rel, t):
    p = os.path.join(DST, rel); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w', encoding='utf-8').write(t if t.endswith('\n') else t + '\n'); print('wrote', rel)

def read(rel):
    return open(os.path.join(SRC, rel), encoding='utf-8').read()

# ---- msvc/msvcPosix.h
t = replace_header(read('third_party/msvc_qt/msvcPosix_qt.h'), 'third_party/msvc_qt/msvcPosix_qt.h', True)
t = once(t, ''' * The POSIX headers MSVC lacks are in this folder too: unistd.h, dirent.h,
 * regex.h, strings.h. */''', ''' * The POSIX headers MSVC lacks are in this folder too: unistd.h, strings.h.
 * (CowKit 0.16.6: Consed's folder also has dirent.h, getopt.h / .c and
 * regex.h; they are not Forrest Cowcat's work, or tie to TRE, and stay in the
 * program.) */''', 'msvcPosix')
t = once(t, '#ifndef MSVCPOSIX_QT_H\n#define MSVCPOSIX_QT_H\n', '#ifndef COWKIT_POSIX_MSVC_MSVCPOSIX_H\n#define COWKIT_POSIX_MSVC_MSVCPOSIX_H\n', 'msvcPosix')
t = once(t, '#endif /* MSVCPOSIX_QT_H */', '#endif /* COWKIT_POSIX_MSVC_MSVCPOSIX_H */', 'msvcPosix')
write('cowkit_posix/msvc/msvcPosix.h', t)

# ---- msvc/unistd.h
t = replace_header(read('third_party/msvc_qt/unistd.h'), 'third_party/msvc_qt/unistd.h', True)
t = once(t, '''/* as MinGW's unistd.h: getopt.h then leaves out getopt_long */
#define __UNISTD_H_SOURCED__ 1
#include "getopt.h"''', '''/* as MinGW's unistd.h: getopt.h then leaves out getopt_long.  CowKit 0.16.6:
   CowKit has no getopt.h (MinGW-w64's is not Forrest Cowcat's work; Consed
   keeps it in third_party/msvc_qt/): the program puts one on its include
   path, or defines COWKIT_POSIX_NO_GETOPT to go without getopt.  (Not
   __has_include: MSVC's C compiler, which compiles the .c files that include
   this, may not know it.) */
#define __UNISTD_H_SOURCED__ 1
#ifndef COWKIT_POSIX_NO_GETOPT
#include "getopt.h"
#endif''', 'unistd')
write('cowkit_posix/msvc/unistd.h', t)

# ---- msvc/strings.h
t = replace_header(read('third_party/msvc_qt/strings.h'), 'third_party/msvc_qt/strings.h', True)
t = once(t, 'strcasecmp / strncasecmp are in\n * msvcPosix_qt.h. */', 'strcasecmp / strncasecmp are in\n * msvcPosix.h (CowKit 0.16.6: was msvcPosix_qt.h). */', 'strings')
write('cowkit_posix/msvc/strings.h', t)

# ---- stdio/textLine.h
t = replace_header(read('textLine_qt.h'), 'textLine_qt.h', False)
t = once(t, '#ifndef TEXTLINE_QT_H\n#define TEXTLINE_QT_H\n', '#ifndef COWKIT_POSIX_STDIO_TEXTLINE_H\n#define COWKIT_POSIX_STDIO_TEXTLINE_H\n', 'textLine')
t = once(t, '''// this header reads its lines with fgetsWithoutCarriageReturn_qt (through
// "#define fgets ..." after its includes)''', '''// this header reads its lines with fgetsWithoutCarriageReturn_qt (through
// "#define fgets ..." after its includes; CowKit 0.16.6:
// "#define fgets cowkit::posix::fgetsWithoutCarriageReturn")''', 'textLine')
t = once(t, 'inline char* fgetsWithoutCarriageReturn_qt( char* szLine, int nSize, FILE* pFile )',
         'namespace cowkit::posix {\n\n// (CowKit 0.16.6: was fgetsWithoutCarriageReturn_qt; it needs no Qt)\ninline char* fgetsWithoutCarriageReturn( char* szLine, int nSize, FILE* pFile )', 'textLine')
t = once(t, '   return szResult;\n}\n\n#endif', '   return szResult;\n}\n\n}   // namespace cowkit::posix\n\n#endif', 'textLine')
write('cowkit_posix/stdio/textLine.h', t)

# ---- process/killListOfProcessesAndDescendants.h / .cpp
t = replace_header(read('killListOfProcessesAndDescendants_qt.cpp'), 'killListOfProcessesAndDescendants_qt.cpp', False)
t = once(t, '#include    "killListOfProcessesAndDescendants.h"', '#include    <cowkit_posix/process/killListOfProcessesAndDescendants.h>', 'kill')
t = once(t, '#include    <iostream>\nusing namespace std;\n', '#include    <iostream>\n#include    <vector>\nusing namespace std;\n\nnamespace cowkit::posix {\n', 'kill')
t = re.sub(r'RWTValOrderedVector<int>', 'std::vector<int>', t)
t = t.replace('aPids.insert(', 'aPids.push_back(').replace('aPPids.insert(', 'aPPids.push_back(')
t = t.replace('nIndex < aPPids.length()', 'nIndex < (int) aPPids.size()').replace('n < aPidsToKill.length()', 'n < (int) aPidsToKill.size()')
assert 'RWT' not in t and '.length()' not in t and '.insert(' not in t
# the last #endif (of #ifdef _WIN32) closes the namespace first
assert t.rstrip('\n').endswith('\n#endif'), 'kill: the last #endif'
t = t.rstrip('\n')[:-len('#endif')] + '}   // namespace cowkit::posix\n\n#endif\n'
t = once(t, '''// original.  bamView::quitBamView() uses it for the consed's it started.''',
         '''// original.  bamView::quitBamView() uses it for the consed's it started.
// CowKit 0.16.6: a std::vector<int> (Consed: RWTValOrderedVector<int>, its Rogue Wave
// container); on the other systems kill() and the process tree are the program's own.''', 'kill')
write('cowkit_posix/process/killListOfProcessesAndDescendants.cpp', t)
h = HEADER + '\n' + '''// killListOfProcessesAndDescendants.h -- CowKit 0.16.6 (requested by Forrest Cowcat): Windows
// has no kill() and no ps: ends each process in the list and all its descendants, children first
// (a Toolhelp snapshot of the process tree, TerminateProcess), as Consed's original does on Unix
// with "ps -al" and kill( SIGKILL ).  First written for the Consed Qt port (v447,
// killListOfProcessesAndDescendants_qt.cpp).  Windows only: on the other systems there is nothing
// to build (the function is not there).
#ifndef COWKIT_POSIX_PROCESS_KILLLISTOFPROCESSESANDDESCENDANTS_H
#define COWKIT_POSIX_PROCESS_KILLLISTOFPROCESSESANDDESCENDANTS_H

#ifdef _WIN32

#include <vector>

namespace cowkit::posix {

// a process that cannot be opened or ended: a line on stderr, and on with the next
void killListOfProcessesAndDescendants( const std::vector<int>& aPidsToKill );

}   // namespace cowkit::posix

#endif

#endif
'''
write('cowkit_posix/process/killListOfProcessesAndDescendants.h', h)
