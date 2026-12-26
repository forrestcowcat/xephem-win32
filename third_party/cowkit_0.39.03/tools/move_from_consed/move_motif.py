#!/usr/bin/env python3
# CowKit 0.16.3 (requested by Forrest Cowcat): moves the Motif / Xt / Xlib pieces of the Consed
# Qt port (skeleton29_v29.2.5.63, where they are the port's own code) into cowkit_motif.  Run:
#   python3 -I tools/move_from_consed/move_motif.py <consed dir> <cowkit dir>
# Every change is here; nothing is changed by hand afterwards.
#   Consed                      CowKit
#   xtTypes_qt.h                cowkit_motif/Xt/xtTypes_qt.h
#   x11ColorNames_qt.h          cowkit_motif/Xlib/x11ColorNames_qt.h + .cpp (table moved into the .cpp)
#   drawingArea_qt.h/.cpp       cowkit_motif/Xm/DrawingA_qt.h/.cpp   (Motif's Xm/DrawingA.h)
#   form_qt.h/.cpp              cowkit_motif/Xm/Form_qt.h/.cpp       (Xm/Form.h)
#   scrollBar_qt.h/.cpp         cowkit_motif/Xm/ScrollBar_qt.h/.cpp  (Xm/ScrollBar.h)
#   scrolledWindow_qt.h/.cpp    cowkit_motif/Xm/ScrolledW_qt.h/.cpp  (Xm/ScrolledW.h)
# Class and type names stay as in Consed (XmDrawingAreaQt, XEvent ...), in namespace cowkit::motif.
import re, sys, os

SRC, DST = sys.argv[1], sys.argv[2]
HEADER = open(os.path.join(DST, 'tools/cowkit_motif_header.txt'), encoding='utf-8').read().rstrip('\n')

def note(consed_name):
    return ("// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, " + consed_name + "), where it was\n"
            "// the port's own code (Consed's original code has nothing of it).  The comments still tell\n"
            "// of Consed, where it was first used.\n")

def once(text, old, new, name):
    n = text.count(old)
    if n != 1:
        sys.exit(f'{name}: expected 1 match, found {n}: {old[:80]!r}')
    return text.replace(old, new)

def replace_header(text, name):
    lines = text.split('\n')
    assert lines[0] == '/*' and 'Forrest Cowcat' in lines[1], name
    end = lines.index(' */')
    return HEADER + '\n' + note(name) + '\n'.join(lines[end + 1:])

def strip_ifdef(text, macro, name):
    """remove every #ifdef MACRO ... (#else ...) #endif block; keep the #else part"""
    out, i, lines = [], 0, text.split('\n')
    n = 0
    while i < len(lines):
        if lines[i].strip() == f'#ifdef {macro}':
            depth, j, else_at = 1, i + 1, None
            while depth:
                s = lines[j].strip()
                if s.startswith('#if'): depth += 1
                elif s.startswith('#endif'): depth -= 1
                elif s.startswith('#else') and depth == 1: else_at = j
                j += 1
            if else_at is not None:
                out.extend(lines[else_at + 1:j - 1])
            i, n = j, n + 1
            continue
        out.append(lines[i]); i += 1
    if n == 0: sys.exit(f'{name}: no #ifdef {macro}')
    return '\n'.join(out)

def forward_decls(text):
    # CowKit rule 6: Qt forward declarations with QT_FORWARD_DECLARE_CLASS
    text = re.sub(r'^class (Q\w+);$', r'QT_FORWARD_DECLARE_CLASS(\1)', text, flags=re.M)
    # in-signature "class QFoo* p" (form_qt.h, scrolledWindow_qt.h)
    found = sorted(set(re.findall(r'\(\s*class (Q\w+)\*', text)))
    text = re.sub(r'\(\s*class (Q\w+)\*', r'( \1*', text)
    return text, found

def namespace_header(text, guard_old, guard_new, extra_fwd, name):
    text = once(text, f'#ifndef {guard_old}\n#define {guard_old}\n', f'#ifndef {guard_new}\n#define {guard_new}\n', name)
    lines = text.split('\n')
    last_inc = max(i for i, l in enumerate(lines) if l.startswith('#include') or l.startswith('QT_FORWARD_DECLARE_CLASS'))
    ins = ['']
    for q in extra_fwd: ins.append(f'QT_FORWARD_DECLARE_CLASS({q})')
    ins += ['', 'namespace cowkit::motif {']
    lines[last_inc + 1:last_inc + 1] = ins
    last_endif = max(i for i, l in enumerate(lines) if l.startswith('#endif'))
    lines[last_endif:last_endif] = ['}   // namespace cowkit::motif', '']
    return '\n'.join(lines)

def namespace_source(text, name):
    lines = text.split('\n')
    last_inc = max(i for i, l in enumerate(lines) if l.startswith('#include'))
    lines[last_inc + 1:last_inc + 1] = ['', 'namespace cowkit::motif {']
    while lines and lines[-1] == '': lines.pop()
    lines += ['', '}   // namespace cowkit::motif', '']
    return '\n'.join(lines)

def read(n): return open(os.path.join(SRC, n), encoding='utf-8').read()
def write(rel, text):
    p = os.path.join(DST, rel); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w', encoding='utf-8').write(text if text.endswith('\n') else text + '\n')
    print('wrote', rel)

# ---------------------------------------------------------------- xtTypes_qt.h
# (in Consed this file has no header block: CowKit's is put in front)
t = read('xtTypes_qt.h')
t = once(t, '#ifndef XTTYPES_QT_H\n#define XTTYPES_QT_H\n', '', 'xtTypes_qt.h')
t = HEADER + '\n' + note('xtTypes_qt.h') + '#ifndef COWKIT_MOTIF_XT_XTTYPES_QT_H\n#define COWKIT_MOTIF_XT_XTTYPES_QT_H\n' + t
t = once(t, '#include <stdint.h>\nclass QWidget;\n',
         '#include <stdint.h>\n#include <QtGlobal>\nQT_FORWARD_DECLARE_CLASS(QWidget)\n\n'
         '// CowKit 0.16.3: in namespace cowkit::motif.  The event types and masks are enums here; X11\'s\n'
         '// own <X11/X.h> makes them macros (KeyPress, Button1 ...), so a file must not include both.\n'
         'namespace cowkit::motif {\n\n', 'xtTypes_qt.h')
lines = t.rstrip('\n').split('\n')
assert lines[-1].startswith('#endif'), lines[-1]
lines[-1:-1] = ['}   // namespace cowkit::motif', '']
write('cowkit_motif/Xt/xtTypes_qt.h', '\n'.join(lines))

# ---------------------------------------------------------------- x11ColorNames_qt
t = replace_header(read('x11ColorNames_qt.h'), 'x11ColorNames_qt.h')
a = t.index('static const x11NamedColor ax11NamedColors[] = {')
b = t.index('};', a) + 2
table = t[a:b]
c = t.index('inline bool bLookUpX11ColorName(')
d = t.index('\n}\n', c) + 3
func = t[c:d]
comment_start = t.rindex('\n\n', 0, c) + 2
func_comment = t[comment_start:c]
hdr = t[:a] + ("// the table (in x11ColorNames_qt.cpp; CowKit 0.16.3: was static in this header), ended by\n"
               "// an entry whose name is 0\n"
               "extern const x11NamedColor ax11NamedColors[];\n\n") + func_comment + \
      "bool bLookUpX11ColorName( const char* szColorName, QColor& color );\n" + t[d:]
hdr = hdr.replace(t[b:comment_start], '\n\n') if False else hdr
hdr = re.sub(r'\n{3,}', '\n\n', hdr)
hdr = once(hdr, '#include <ctype.h>\n#include <string.h>\n', '', 'x11ColorNames_qt.h')
hdr = namespace_header(hdr, 'X11COLORNAMES_QT_INCLUDED', 'COWKIT_MOTIF_XLIB_X11COLORNAMES_QT_H', [], 'x11ColorNames_qt.h')
write('cowkit_motif/Xlib/x11ColorNames_qt.h', hdr)
src = HEADER + '\n' + note('x11ColorNames_qt.h') + \
      '// x11ColorNames_qt.cpp -- see x11ColorNames_qt.h\n' \
      '#include <cowkit_motif/Xlib/x11ColorNames_qt.h>\n#include <ctype.h>\n#include <string.h>\n' + \
      '\n' + table.replace('static const x11NamedColor ax11NamedColors[]', 'const x11NamedColor ax11NamedColors[]') + \
      '\n\n\n' + func.replace('inline bool bLookUpX11ColorName(', 'bool bLookUpX11ColorName(')
write('cowkit_motif/Xlib/x11ColorNames_qt.cpp', namespace_source(src, 'x11ColorNames_qt.cpp'))

# ---------------------------------------------------------------- drawingArea_qt
h = replace_header(read('drawingArea_qt.h'), 'drawingArea_qt.h')
h = strip_ifdef(h, 'CONSED_RHI_QT', 'drawingArea_qt.h')
# the performance display (Consed's RHI) is not part of the Motif drawing area
a = h.index('   // [patched] Qt port (29.2.5.06): the game-style performance display')
b = h.index('protected:')
h = h[:a] + h[b:]
h = once(h, '   void moveEvent( QMoveEvent* pEvent ) override;   // [patched] Qt port (29.2.5.09)\n', '', 'drawingArea_qt.h')
h = once(h, '#include "xtTypes_qt.h"', '#include <cowkit_motif/Xt/xtTypes_qt.h>', 'drawingArea_qt.h')
h = once(h, '// [patched] Qt port (29.2.5.00): with Qt 6.7+ and a usable GPU, pixmap_ is shown\n'
            '// by a RhiDrawingAreaQt child (rhiDrawingArea_qt.h) instead of\n'
            '// paintEvent(); the drawing code is unchanged.\n',
         '// (In Consed, from 29.2.5.00, a GPU child shows pixmap_ when it can; that part stays in\n'
         '// Consed.  CowKit 0.16.3: here pixmap_ is always shown by paintEvent().)\n', 'drawingArea_qt.h')
h, fw = forward_decls(h)
h = namespace_header(h, 'DRAWINGAREA_QT_H', 'COWKIT_MOTIF_XM_DRAWINGA_QT_H', fw, 'drawingArea_qt.h')
write('cowkit_motif/Xm/DrawingA_qt.h', h)

c = replace_header(read('drawingArea_qt.cpp'), 'drawingArea_qt.cpp')
c = strip_ifdef(c, 'CONSED_RHI_QT', 'drawingArea_qt.cpp')
c = once(c, '#include "drawingArea_qt.h"', '#include <cowkit_motif/Xm/DrawingA_qt.h>\n#include <cowkit_motif/Xlib/x11ColorNames_qt.h>', 'drawingArea_qt.cpp')
c = once(c, '#include "motifutils.h"\n', '', 'drawingArea_qt.cpp')
c = once(c, '#include "xtTypes_qt.h"\n', '', 'drawingArea_qt.cpp') if '#include "xtTypes_qt.h"\n' in c else c
c = once(c, '   hashBackgroundResources()[ QString::fromLatin1( szName ) ] =\n'
            '      QColor( (QRgb) ulGetXColorForColorName( (char*) szColor ) );\n',
         '   // CowKit 0.16.3: (Consed: ulGetXColorForColorName, motifutils.cpp, which asserts that the\n'
         '   // name is known) the X11 color name\'s color; an unknown name puts in nothing\n'
         '   QColor color;\n'
         '   if ( !bLookUpX11ColorName( szColor, color ) ) return;\n'
         '   hashBackgroundResources()[ QString::fromLatin1( szName ) ] = color;\n', 'drawingArea_qt.cpp')
# the performance display functions and moveEvent (only Consed's RHI used them)
a = c.index('// [patched] Qt port (29.2.5.06)\nvoid XmDrawingAreaQt :: setPerformanceOverlay_qt')
c = c[:a].rstrip('\n') + '\n'
c = namespace_source(c, 'drawingArea_qt.cpp')
for bad in ('RHI', 'Rhi', 'PerfOverlay', 'motifutils', 'ulGetX'):
    for ln in c.split('\n'):
        if bad in ln and not ln.lstrip().startswith('//'):
            sys.exit(f'drawingArea_qt.cpp: still has {bad}: {ln}')
write('cowkit_motif/Xm/DrawingA_qt.cpp', c)

# ---------------------------------------------------------------- form, scroll bar, scrolled window
for (cn, dn, guard) in (('form_qt', 'Form_qt', 'FORM_QT_H'), ('scrollBar_qt', 'ScrollBar_qt', 'SCROLLBAR_QT_H'),
                        ('scrolledWindow_qt', 'ScrolledW_qt', 'SCROLLEDWINDOW_QT_H')):
    h = replace_header(read(cn + '.h'), cn + '.h')
    h, fw = forward_decls(h)
    h = namespace_header(h, guard, f'COWKIT_MOTIF_XM_{dn.upper()}_H', fw, cn + '.h')
    write(f'cowkit_motif/Xm/{dn}.h', h)
    c = replace_header(read(cn + '.cpp'), cn + '.cpp')
    c = once(c, f'#include "{cn}.h"', f'#include <cowkit_motif/Xm/{dn}.h>', cn + '.cpp')
    write(f'cowkit_motif/Xm/{dn}.cpp', namespace_source(c, cn + '.cpp'))
