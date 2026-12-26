#!/usr/bin/env python3
# CowKit 0.16.4: Consed's own versions of the cowkit_motif helpers of 0.16.4, taken word for word
# out of the Consed files they live in (files with the original's names, which cannot be built
# here) into one header for motif_consed_diff.cpp.  Run by CMake:
#   python3 extract_helpers.py <consed dir> <out header>
import os, re, sys

SRC, OUT = sys.argv[1], sys.argv[2]

def lines(name):
    return open(os.path.join(SRC, name), encoding='utf-8', errors='strict').read().split('\n')

def block(name, start, end):
    # from the line matching start to the first line that is exactly end
    ls = lines(name)
    i = [n for n, l in enumerate(ls) if re.match(start, l)]
    if len(i) != 1: sys.exit(f'{name}: {len(i)} lines match {start!r}')
    j = next(n for n in range(i[0], len(ls)) if ls[n] == end)
    return f'// ---- {name}, lines {i[0] + 1}-{j + 1}\n' + '\n'.join(ls[i[0]:j + 1]) + '\n'

out = ['// made by extract_helpers.py from the Consed tree; not part of CowKit',
       '#include "xtTypes_qt.h"',
       '#include <QApplication>', '#include <QCloseEvent>', '#include <QMenu>', '#include <QMenuBar>',
       '#include <QPainter>', '#include <QPalette>', '#include <QFont>', '#include <QFontDatabase>', '#include <QFontInfo>', '#include <QTimer>', '#include <QWidget>',
       '#include <functional>', '#include <initializer_list>', '']
out.append(block('guiTopWindow.cpp', r'static void sameWidth_qt\(', '}'))
out.append(block('guiTopWindow.cpp', r'class fitToFontOnChange_qt ', '};'))
out.append(block('guiEditResources.cpp', r'static void setForegroundAndBackground_qt\(', '}'))
out.append(block('guiEditResources.cpp', r'static void getForegroundAndBackground_qt\(', '}'))
out.append(block('handleWindowManagerDelete2.cpp', r'class handleWindowManagerDelete2Filter ', '};'))
out.append(block('handleWindowManagerDelete2.cpp', r'void handleWindowManagerDelete2\(', '}'))
# the Help menu: the three lines in assemblyView.cpp after "Motif puts the Help menu ... at the right"
ls = lines('assemblyView.cpp')
i = [n for n, l in enumerate(ls) if l.strip() == '// Motif puts the Help menu (XmNmenuHelpWidget) at the right']
if len(i) != 1: sys.exit('assemblyView.cpp: the Help menu comment')
body = [l.strip() for l in ls[i[0] + 1:i[0] + 4]]
assert body == ['QMenuBar* pRight = new QMenuBar( pMenuBar );', 'QMenu* pHelp = pRight->addMenu( "Help" );',
                'pMenuBar->setCornerWidget( pRight, Qt::TopRightCorner );'], body
out.append(f'// ---- assemblyView.cpp, lines {i[0] + 2}-{i[0] + 4}, in a function\n'
           'static QMenu* consedHelpMenu( QMenuBar* pMenuBar ) {\n   ' + '\n   '.join(body) + '\n   return pHelp;\n}\n')
# GXxor: assemblyView.cpp's
ls = [l.strip() for l in lines('assemblyView.cpp')]
n = [k for k in range(len(ls) - 1) if ls[k] == 'if ( ( pGctContigs_ )->bXorAdditional_ )   // GXxor'
     and ls[k + 1] == 'painter.setCompositionMode( QPainter::RasterOp_SourceXorDestination );']
if len(n) != 1: sys.exit('assemblyView.cpp: the GXxor lines')
out.append(f'// ---- assemblyView.cpp, lines {n[0] + 1}-{n[0] + 2}, in a function\n'
           'static void consedSetXor( QPainter& painter, bool bXorAdditional ) {\n'
           '   if ( bXorAdditional )\n      painter.setCompositionMode( QPainter::RasterOp_SourceXorDestination );\n}\n')
# 0.16.5: the X fonts' QFont: guiapp.cpp (9x15, the drawing font) and UiFontPreference_qt.cpp
# (7x13B, Use Modern UI Font off), each in a function
ls = lines('guiapp.cpp')
i = [n for n, l in enumerate(ls) if l == '   pXfsDrawFont_ = new QFont( QStringLiteral( "Consed 9x15" ) );']
if len(i) != 1: sys.exit('guiapp.cpp: the 9x15 font')
j = next(n for n in range(i[0], len(ls)) if ls[n] == '   }')
out.append(f'// ---- guiapp.cpp, lines {i[0] + 1}-{j + 1}, in a function\n'
           'static QFont consedDrawFont() {\n   QFont* pXfsDrawFont_ = nullptr;\n' + '\n'.join(ls[i[0]:j + 1]) +
           '\n   const QFont font = *pXfsDrawFont_;\n   delete pXfsDrawFont_;\n   return font;\n}\n')
ls = lines('UiFontPreference_qt.cpp')
i = [n for n, l in enumerate(ls) if l.strip() == 'QFont fontOriginal( QStringLiteral( "Consed 7x13B" ) );']
if len(i) != 1: sys.exit('UiFontPreference_qt.cpp: the 7x13B font')
j = next(n for n in range(i[0], len(ls)) if ls[n].strip() == 'return fontOriginal;')
out.append(f'// ---- UiFontPreference_qt.cpp, lines {i[0] + 1}-{j + 1}, in a function (a default QFont: the file did not load)\n'
           'static QFont consedUiFont() {\n' + '\n'.join(ls[i[0]:j + 1]) + '\n   return QFont();\n}\n')
open(OUT, 'w', encoding='utf-8').write('\n'.join(out))
