#!/usr/bin/env python3
# CowKit 0.3.0 (requested by Forrest Cowcat): moves the cowkit_originals files from
# the Consed Qt port (skeleton29_v29.2.5.60) into CowKit.  Run:
#   python3 -I tools/move_from_consed/move.py <consed dir> <cowkit dir>
# Every change is here; nothing is changed by hand afterwards.
# CowKit 0.16.0: writes into the 0.16.0 layout (cowkit_originals/<purpose>/, namespace
# cowkit::originals, COWKIT_ORIGINALS_ macros). The files in CowKit have changed since 0.3.0, so this
# is the record of how they came over, not a way to make them again.
import re, sys, os, shutil

SRC, DST = sys.argv[1], sys.argv[2]
HEADER = open(os.path.join(DST, 'tools/cowkit_originals_header.txt'), encoding='utf-8').read().rstrip('\n')

NOTE = ("// CowKit 0.3.0: moved from the Consed Qt port (29.2.5.60), where it was the\n"
        "// port's own code.  The comments still tell of Consed, where it was first\n"
        "// used: its \"CONSED_...\" variables, \"Consed / QtPort\" settings and\n"
        "// \"consed:\" log lines are UiSettings' (UiSettings_qt.h) with Consed's\n"
        "// configuration; with another program's they carry its names.\n")

HEADERS = ['UiTheme_qt.h', 'win11_qt.h', 'rhiCornerSwitch_qt.h', 'rhiPerfOverlay_qt.h', 'rhiHdr_qt.h']
SOURCES = ['UiTheme_qt.cpp', 'win11_qt.cpp', 'rhiCornerSwitch_qt.cpp', 'rhiPerfOverlay_qt.cpp', 'rhiHdr_qt.cpp']

def once(text, old, new, name):
    n = text.count(old)
    if n != 1:
        sys.exit(f'{name}: expected 1 match, found {n}: {old[:70]!r}')
    return text.replace(old, new)

# --- 1. hand changes: the texts the user reads and the Consed-only parts ---
HAND = {
 'UiTheme_qt.cpp': [
  ('#include "UiFontPreference_qt.h"   // [patched] Qt port (29.3.0.13)\n', ''),
  ('#ifdef CONSED_WIN11_QT\n#include "win11_qt.h"', '#ifdef COWKIT_ORIGINALS_WIN11\n#include "win11_qt.h"'),
  ('#ifdef CONSED_WIN11_QT\n   // [patched]', '#ifdef COWKIT_ORIGINALS_WIN11\n   // [patched]'),
  ('   QSettings settings( QStringLiteral( "Consed" ), QStringLiteral( "QtPort" ) );\n   return settings.value',
   '   QSettings& settings = UiSettings::settings();\n   return settings.value'),
  ('   QSettings settings( QStringLiteral( "Consed" ), QStringLiteral( "QtPort" ) );\n   settings.setValue',
   '   QSettings& settings = UiSettings::settings();\n   settings.setValue'),
  ('   UiFontPreference::setFontForThemeClasses();\n#ifdef', '   UiSettings::afterStyleChange();   // CowKit 0.3.0: was UiFontPreference::setFontForThemeClasses()\n#ifdef'),
  ('   UiFontPreference::setFontForThemeClasses();   // [patched] Qt port (29.3.0.13), requested by Forrest Cowcat: (as in apply())',
   '   UiSettings::afterStyleChange();   // [patched] Qt port (29.3.0.13), requested by Forrest Cowcat: (as in apply()); CowKit 0.3.0: was UiFontPreference::setFontForThemeClasses()'),
 ],
 'win11_qt.cpp': [
  ('      "This build of Consed is made for Windows 11 (build %1 or later).\\n"',
   '      "This build of %5 is made for Windows 11 (build %1 or later).\\n"'),
  ('      "(consed_qt6-%3-%4)." )', '      "(%6-%3-%4)." )'),
  ('      .arg( QStringLiteral( CONSED_PORT_VERSION_STRING ) )', '      .arg( UiSettings::config().soVersion )'),
  ('      .arg( QStringLiteral( "win_arm64" ) );\n#else\n      .arg( QStringLiteral( "win_amd64" ) );\n#endif',
   '      .arg( QStringLiteral( "win_arm64" ) )\n#else\n      .arg( QStringLiteral( "win_amd64" ) )\n#endif\n      .arg( UiSettings::productName(), UiSettings::config().soPackagePrefix );'),
  ('   QMessageBox::critical( nullptr, QStringLiteral( "Consed" ), soMessage );',
   '   QMessageBox::critical( nullptr, UiSettings::productName(), soMessage );'),
 ],
 'rhiCornerSwitch_qt.cpp': [
  ('#include "colorDefaults.h"   // [patched] Qt port (29.2.5.37): the read names\' yellow\n#include "guicolortext.h"\n', ''),
  ('   static QSettings settings( QStringLiteral( "Consed" ), QStringLiteral( "QtPort" ) );\n   return settings;',
   '   return UiSettings::settings();'),
  ('   static GuiColorText* pGctReadNames = new GuiColorText(\n      ColorDefaults::pGetColorDefaults()->soColorScale_, "Black" );\n   painter.setPen( pGctReadNames->gcGet().color() );',
   '   // CowKit 0.3.0: the color is UiSettings\' (Consed gives its read names\' yellow)\n   painter.setPen( UiSettings::colorNoticeTitle() );'),
 ],
 'rhiHdr_qt.cpp': [
  ('   soWhat = QStringLiteral( "the HDR check is for Windows (CONSED_RHI_HDR=on tries anyway)" );',
   '   soWhat = QStringLiteral( "the HDR check is for Windows (%1=on tries anyway)" ).arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );'),
  ('      qInfo( "consed: HDR: off (CONSED_RHI_HDR=%s)", qPrintable( soEnv ) );',
   '      qInfo( "%s: HDR: off (%s=%s)", UiSettings::logPrefix(), UiSettings::envName( "RHI_HDR" ).constData(), qPrintable( soEnv ) );'),
  ('      qInfo( "consed: HDR: off, the drawing areas in their own windows all the same (CONSED_RHI_HDR=sdr, testing)" );',
   '      qInfo( "%s: HDR: off, the drawing areas in their own windows all the same (%s=sdr, testing)", UiSettings::logPrefix(), UiSettings::envName( "RHI_HDR" ).constData() );'),
  ('      qInfo( "consed: HDR: tried on every drawing area\'s display (CONSED_RHI_HDR=on)" );',
   '      qInfo( "%s: HDR: tried on every drawing area\'s display (%s=on)", UiSettings::logPrefix(), UiSettings::envName( "RHI_HDR" ).constData() );'),
  ('      qInfo( "consed: HDR: off (automatic HDR is for Direct3D; CONSED_RHI_HDR=on tries anyway)" );',
   '      qInfo( "%s: HDR: off (automatic HDR is for Direct3D; %s=on tries anyway)", UiSettings::logPrefix(), UiSettings::envName( "RHI_HDR" ).constData() );'),
  ('   qInfo( "consed: HDR: %s (%s)", bHdr ? "on where the display is HDR" :\n          "off: no display has HDR on (Windows: Settings > Display > Use HDR, then start consed again)",\n          qPrintable( soWhat ) );',
   '   qInfo( "%s: HDR: %s%s%s (%s)", UiSettings::logPrefix(), bHdr ? "on where the display is HDR" :\n          "off: no display has HDR on (Windows: Settings > Display > Use HDR, then start ",\n          bHdr ? "" : UiSettings::logPrefix(), bHdr ? "" : " again)", qPrintable( soWhat ) );'),
  ('      soText = QStringLiteral( "HDR is turned off for Consed (CONSED_RHI_HDR=off). "\n                               "Start Consed without it to use HDR." );',
   '      soText = QStringLiteral( "HDR is turned off for %1 (%2=off). "\n                               "Start %1 without it to use HDR." ).arg( UiSettings::productName(), QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );'),
  ('      soText = QStringLiteral( "HDR is turned off for testing (CONSED_RHI_HDR=sdr)." );',
   '      soText = QStringLiteral( "HDR is turned off for testing (%1=sdr)." ).arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );'),
  ('      soText = QStringLiteral( "HDR works with Direct3D. Consed is drawing with another graphics API "\n                               "(right-click the performance display\'s triangle: Graphics API)." );',
   '      soText = QStringLiteral( "HDR works with Direct3D. %1 is drawing with another graphics API "\n                               "(right-click the performance display\'s triangle: Graphics API)." ).arg( UiSettings::productName() );'),
  ('      soText = QStringLiteral( "HDR was turned on in Windows after Consed started. "\n                               "Start Consed again to use it." );',
   '      soText = QStringLiteral( "HDR was turned on in Windows after %1 started. "\n                               "Start %1 again to use it." ).arg( UiSettings::productName() );'),
  ('   soText = QStringLiteral( "HDR is not turned on in Windows, so Consed cannot turn it on. "\n                            "Turn on Settings > System > Display > \\"Use HDR\\", then start Consed again." );',
   '   soText = QStringLiteral( "HDR is not turned on in Windows, so %1 cannot turn it on. "\n                            "Turn on Settings > System > Display > \\"Use HDR\\", then start %1 again." ).arg( UiSettings::productName() );'),
  ('   soText = QStringLiteral( "HDR in Consed needs Windows with an HDR display "\n                            "(\\"Use HDR\\" on in Windows\' display settings)." );',
   '   soText = QStringLiteral( "HDR in %1 needs Windows with an HDR display "\n                            "(\\"Use HDR\\" on in Windows\' display settings)." ).arg( UiSettings::productName() );'),
  (':/rhi_qt/drawingArea_qt.vert.qsb', ':/cowkit/rhi_qt/drawingArea_qt.vert.qsb'),
  (':/rhi_qt/rhiHdr_qt.frag.qsb', ':/cowkit/rhi_qt/rhiHdr_qt.frag.qsb'),
 ],
}

# what each .cpp includes of CowKit's own (UiSettings for all but win11 has it too)
DIRS = {'UiTheme_qt': 'theme', 'win11_qt': 'window', 'rhiCornerSwitch_qt': 'rhi',
        'rhiPerfOverlay_qt': 'rhi', 'rhiHdr_qt': 'rhi'}   # CowKit 0.16.0: each file's folder
INCLUDE_RE = re.compile(r'#include "((?:UiTheme|win11|rhiCornerSwitch|rhiPerfOverlay|rhiHdr)_qt\.h)"')

def replace_header(text, name):
    lines = text.split('\n')
    end = lines.index(' */')
    assert lines[0] == '/*' and 'Forrest Cowcat' in lines[1], name
    return HEADER + '\n' + NOTE + '\n'.join(lines[end + 1:])

def env_and_logs(text, name):
    # environment variables: qEnvironmentVariable( "CONSED_X" ), qgetenv( "CONSED_X" )
    text = re.sub(r'(qEnvironmentVariable|qgetenv)\( "CONSED_(\w+)" \)',
                  r'\1( UiSettings::envName( "\2" ).constData() )', text)
    # log lines: q...( "consed: ..." <args> ) -> q...( "%s: ..." , prefix <args> )
    out, pos = [], 0
    pat = re.compile(r'(q(?:Info|Warning|Debug|Critical)\(\s*)"consed: ')
    for m in pat.finditer(text):
        out.append(text[pos:m.start()]); out.append(m.group(1) + '"%s: ')
        i = m.end()
        while True:   # to the end of this literal, then any adjacent literals
            while text[i] != '"':
                i += 2 if text[i] == '\\' else 1
            i += 1
            j = i
            while text[j] in ' \t\n': j += 1
            if text[j] == '"': i = j + 1; continue
            break
        out.append(text[m.end():i] + ', UiSettings::logPrefix()')
        pos = i
    out.append(text[pos:])
    text = ''.join(out)
    for bad in ('"consed', 'CONSED_', 'QStringLiteral( "Consed"', 'GuiColorText', 'ColorDefaults', 'UiFontPreference::'):
        for ln in text.split('\n'):
            if bad in ln and not ln.lstrip().startswith('//') and '//' not in ln.split(bad)[0]:
                sys.exit(f'{name}: still Consed\'s: {ln.strip()}')
    return text

def open_namespace_cpp(text, name):
    lines = text.split('\n')
    start = next(i for i, l in enumerate(lines) if l.startswith('// CowKit 0.3.0: moved')) + 5
    first_code = next(i for i in range(start, len(lines))
                      if lines[i].strip() and not lines[i].startswith('#') and not lines[i].startswith('//'))
    last_pp = max(i for i in range(start, first_code) if lines[i].startswith('#'))
    lines.insert(last_pp + 1, '\nnamespace cowkit::originals {')
    while lines and lines[-1] == '': lines.pop()
    lines += ['', '}   // namespace cowkit::originals', '']
    return '\n'.join(lines)

def rename_guard(text, name):
    # Consed's own copies keep their guards: CowKit's get their own, so that a
    # program can include both (Consed, while it moves over)
    m = re.search(r'^#ifndef (\w+)\n#define \1\n', text, re.M)
    if not m: sys.exit(f'{name}: no include guard')
    guard = 'COWKIT_ORIGINALS_' + re.sub(r'([a-z0-9])([A-Z])', r'\1_\2', name[:-2]).upper() + '_H'
    return text[:m.start()] + f'#ifndef {guard}\n#define {guard}   // CowKit 0.3.0: was {m.group(1)}\n' + text[m.end():]

def forward_declarations(text, name):
    # CowKit 0.4.0: Qt classes declared with QT_FORWARD_DECLARE_CLASS, so the headers also work
    # with a Qt built in a namespace (-qtnamespace, as the Vital VST3 build's VitalQt)
    text = re.sub(r'^class (Q\w+);$', r'QT_FORWARD_DECLARE_CLASS(\1)', text, flags=re.M)
    if 'QT_FORWARD_DECLARE_CLASS' in text and not re.search(r'^#include <Q', text, re.M):
        i = text.index('QT_FORWARD_DECLARE_CLASS')
        text = text[:i] + '#include <QtGlobal>   // CowKit 0.4.0: QT_FORWARD_DECLARE_CLASS\n\n' + text[i:]
    return text

def open_namespace_h(text, name):
    text = rename_guard(text, name)
    text = forward_declarations(text, name)
    lines = text.split('\n')
    defn = re.compile(r'^(class|struct) \w+( |$|\{)(?!.*;\s*$)|^[A-Za-z][\w:<>&\* ]*\s\w+\s*\(')
    i = next(k for k, l in enumerate(lines) if defn.match(l) and not l.startswith('#'))
    while i > 0 and lines[i - 1].startswith('//'): i -= 1
    lines.insert(i, 'namespace cowkit::originals {\n')
    last_endif = max(k for k, l in enumerate(lines) if l.startswith('#endif'))
    lines.insert(last_endif, '}   // namespace cowkit::originals\n')
    return '\n'.join(lines)

for name in HEADERS + SOURCES:
    text = open(os.path.join(SRC, name), encoding='utf-8').read()
    for old, new in HAND.get(name, []):
        text = once(text, old, new, name)
    text = replace_header(text, name)
    text = env_and_logs(text, name)
    text = INCLUDE_RE.sub(lambda m: f'#include <cowkit_originals/{DIRS[m.group(1)[:-2]]}/{m.group(1)}>', text)
    if name.endswith('.cpp'):
        # UiSettings after the file's own header include
        own = f'#include <cowkit_originals/{DIRS[name[:-4]]}/{name[:-4]}.h>'
        text = once(text, own, own + '\n#include <cowkit_originals/settings/UiSettings_qt.h>   // CowKit 0.3.0', name)
        text = open_namespace_cpp(text, name)
        dst = os.path.join(DST, 'cowkit_originals', DIRS[name[:-4]], name)
    else:
        text = open_namespace_h(text, name)
        dst = os.path.join(DST, 'cowkit_originals', DIRS[name[:-2]], name)
    open(dst, 'w', encoding='utf-8', newline='\n').write(text)
    print('moved', name)

# the HDR window's shaders: the sources get the header; the .qsb are copied as they are
for name in ['drawingArea_qt.vert', 'rhiHdr_qt.frag']:
    text = open(os.path.join(SRC, 'rhi_qt', name), encoding='utf-8').read()
    lines = text.split('\n')
    assert lines[0].startswith('#version')
    end = next(i for i in range(1, len(lines)) if lines[i].startswith('// ') and '_qt.' in lines[i] and '--' in lines[i])
    hdr = ['// ' + l[3:] if l.startswith(' * ') else ('//' if l == ' *' else None) for l in HEADER.split('\n')]
    hdr = [h for h in hdr if h is not None]
    new = [lines[0]] + hdr + [l.rstrip() for l in NOTE.rstrip('\n').split('\n')] + ['//'] + lines[end:]
    open(os.path.join(DST, 'cowkit_originals/rhi/rhi_qt', name), 'w', encoding='utf-8', newline='\n').write('\n'.join(new))
    shutil.copyfile(os.path.join(SRC, 'rhi_qt', name + '.qsb'), os.path.join(DST, 'cowkit_originals/rhi/rhi_qt', name + '.qsb'))
    print('moved', name, '+ .qsb')
