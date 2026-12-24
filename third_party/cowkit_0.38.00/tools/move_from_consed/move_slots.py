#!/usr/bin/env python3
# CowKit 0.16.4 (requested by Forrest Cowcat): moves Forrest Cowcat's own ad slots and music
# player from the Consed Qt port (skeleton29_v29.2.5.64, where they are the port's own code)
# into cowkit_originals/slots/ (user, 2026-12-01: they go into cowkit_originals; CowKit's
# outward documents do not say what they are for).  Run:
#   python3 -I tools/move_from_consed/move_slots.py <consed dir> <cowkit dir>
# Every change is here; nothing is changed by hand afterwards.
#   Consed                  CowKit
#   adAndMusic_qt.h/.cpp    cowkit_originals/slots/adAndMusic_qt.h/.cpp
#   AdFetcher.cpp           cowkit_originals/slots/AdFetcher_qt.cpp
#   AdSlotWidget.h/.cpp     cowkit_originals/slots/AdSlotWidget_qt.h/.cpp
#   MusicSlotWidget.h/.cpp  cowkit_originals/slots/MusicSlotWidget_qt.h/.cpp
# Class names stay as in Consed, in namespace cowkit::originals.  File names get _qt (CowKit:
# a file that needs Qt ends in _qt).
import re, sys, os

SRC, DST = sys.argv[1], sys.argv[2]
HEADER = open(os.path.join(DST, 'tools/cowkit_originals_header.txt'), encoding='utf-8').read().rstrip('\n')
FILES = {'adAndMusic_qt': 'adAndMusic_qt', 'AdFetcher': 'AdFetcher_qt',
         'AdSlotWidget': 'AdSlotWidget_qt', 'MusicSlotWidget': 'MusicSlotWidget_qt'}

def note(n):
    return ("// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, " + n + "), where it was the\n"
            "// port's own code (Consed's original code has nothing of it).  The comments still tell of\n"
            "// Consed, where it was first used.\n")

def once(t, old, new, name):
    n = t.count(old)
    if n != 1: sys.exit(f'{name}: expected 1 match, found {n}: {old[:80]!r}')
    return t.replace(old, new)

def replace_header(t, name):
    lines = t.split('\n')
    assert lines[0] == '/*' and 'Forrest Cowcat' in lines[1], name
    end = lines.index(' */')
    return HEADER + '\n' + note(name) + '\n'.join(lines[end + 1:])

def includes(t):
    for c, k in FILES.items():
        t = t.replace(f'#include "{c}.h"', f'#include <cowkit_originals/slots/{k}.h>')
        t = re.sub(r'#include(\s+)"' + re.escape(c) + r'\.h"', r'#include\1<cowkit_originals/slots/' + k + '.h>', t)
    return t

def header_file(c, k, guard_old):
    t = replace_header(open(os.path.join(SRC, c + '.h'), encoding='utf-8').read(), c + '.h')
    t = includes(t)
    t = re.sub(r'^class (Q\w+);$', r'QT_FORWARD_DECLARE_CLASS(\1)', t, flags=re.M)
    gnew = 'COWKIT_ORIGINALS_SLOTS_' + k.upper() + '_H'
    t = once(t, f'#ifndef {guard_old}\n#define {guard_old}\n', f'#ifndef {gnew}\n#define {gnew}\n', c)
    if 'QT_FORWARD_DECLARE_CLASS' in t and '#include <QtGlobal>' not in t:
        t = t.replace(f'#define {gnew}\n', f'#define {gnew}\n\n#include <QtGlobal>   // QT_FORWARD_DECLARE_CLASS\n', 1)
    lines = t.split('\n')
    # the namespace opens before the first of this file's own declarations (after the Qt ones,
    # and after any #if / #endif around them)
    first = next(i for i, l in enumerate(lines)
                 if re.match(r'^(class \w+;|class \w+ *[:{]|class \w+$|void \w+\()', l) and not l.startswith('class Q'))
    # a comment block right above it stays with it
    while first > 0 and lines[first - 1].startswith('//'): first -= 1
    lines[first:first] = ['namespace cowkit::originals {', '']
    last_endif = max(i for i, l in enumerate(lines) if l.startswith('#endif'))
    lines[last_endif:last_endif] = ['}   // namespace cowkit::originals', '']
    return '\n'.join(lines)

def source_file(c, k):
    t = replace_header(open(os.path.join(SRC, c + '.cpp'), encoding='utf-8').read(), c + '.cpp')
    t = includes(t)
    lines = t.split('\n')
    i = max(n for n, l in enumerate(lines) if l.startswith('#include'))
    while i + 1 < len(lines) and lines[i + 1].startswith('#'): i += 1   # an #endif around the last includes
    lines[i + 1:i + 1] = ['', 'namespace cowkit::originals {']
    while lines and lines[-1] == '': lines.pop()
    lines += ['', '}   // namespace cowkit::originals', '']
    return '\n'.join(lines)

def write(rel, t):
    p = os.path.join(DST, rel); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w', encoding='utf-8').write(t if t.endswith('\n') else t + '\n'); print('wrote', rel)

GUARDS = {'adAndMusic_qt': 'adAndMusic_qt_included', 'AdSlotWidget': 'ADSLOTWIDGET_H', 'MusicSlotWidget': 'MUSIC_SLOT_WIDGET_H'}
for c, k in FILES.items():
    if c in GUARDS:
        write(f'cowkit_originals/slots/{k}.h', header_file(c, k, GUARDS[c]))
    t = source_file(c, k)
    if c == 'AdSlotWidget':
        # a style sheet's type selector names the class with its namespace ("::" written "--")
        t = t.replace('"AdSlotWidget {', '"cowkit--originals--AdSlotWidget {')
        assert t.count('cowkit--originals--AdSlotWidget {') == 3, 'AdSlotWidget selectors'
    write(f'cowkit_originals/slots/{k}.cpp', t)
