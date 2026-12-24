#!/usr/bin/env python3
# rc2ui_core.py -- CowKit 0.37.35.03 (requested by Forrest Cowcat: "原版 win32 有 qt 没有的东西 你也要收进猫包"): from
# Nestopia Qt 1.540.94's tools/rc2ui.py (1.540.06 - ), the port's own: converts the DIALOGEX templates of a Windows .rc
# file into Qt Designer .ui files, laid out at run time by cowkit_originals/dialog/DialogUnits_qt (Windows' dialog
# manager's rules: dialog units from the system font). What a program adds to its own dialogs stays in its own script,
# which imports this one (Nestopia's tools/rc2ui.py: the About box lines, the controls taken from Nestopia UE).
#
# Use from a script:
#   import rc2ui_core as rc2ui
#   rc2ui.MODEL_LISTS = {'IDC_MY_BIG_LIST'}           # list views (LVS_REPORT) to be QTreeView (model based), not QTreeWidget
#   rc2ui.read_numbers('language.rc', extra=[...])     # the control numbers: resource.h next to the .rc (+ extra (name, n))
#   dialogs = rc2ui.read_dialogs('language.rc')        # then change them as the program needs
#   rc2ui.write(dialogs, outdir, report, prefix='NstQt')   # the .ui files, <prefix>DialogList.inl, <prefix>DialogUi.hpp
# Alone: python3 rc2ui_core.py <file.rc> <output dir> [report.md] [prefix]
#
# What it does (each rule mirrors what Windows' dialog manager does):
#   * Coordinates stay in dialog units (DLU). Every widget gets a dynamic
#     property "nstDlu" = its rectangle in DLU, relative to the dialog.
#     At run time DialogUnits_qt maps DLU -> pixels from the *system*
#     font's real average character width / height (Windows' own rule:
#     x = MulDiv(dlu, cx, 4), y = MulDiv(dlu, cy, 8)), so the program font
#     follows the system font (requested by Forrest Cowcat).
#   * The <geometry> written into the .ui is only the same mapping done with
#     the reference base units of the original font (MS Shell Dlg 8 = 6 x 13),
#     so the files look right when opened in Qt Designer.
#   * No <font> is written anywhere. The dialog's original font size and kind
#     are kept as properties (nstFontPointSize, nstFontKind) for the scaler.
#   * Win32 group boxes are only drawn frames; controls that lie inside one
#     become children of the QGroupBox, which is what Qt expects.
#   * Radio buttons are grouped the Win32 way (WS_GROUP starts a new group,
#     in template order) and each group becomes a QButtonGroup, because Qt
#     would otherwise group them by parent widget.
#   * Tab order is the template order of the WS_TABSTOP controls.
#   * Each control also gets "nstId" (its number, from resource.h) and "nstIndex" (its place in the template), so a
#     program can put a translated resource DLL's text on it (cowkit_originals/win32res/ResourceDll). Controls a
#     program adds itself: c.port = True (nstIndex -1; nstId -1 too unless c.numbered).
#   * The property names ("nst...") are the ones Nestopia's .ui files have had since 1.540.06; kept.
#
# Anything in the template this script does not know raises an error, so
# nothing is silently dropped.

import os
import re
import sys
import html

# list views (SysListView32, LVS_REPORT) that become a model-based QTreeView instead of a QTreeWidget (a program sets it)
MODEL_LISTS = set()

# ---------------------------------------------------------------------------
# Reading the .rc file
# ---------------------------------------------------------------------------

STATEMENTS = ('CONTROL', 'LTEXT', 'CTEXT', 'RTEXT', 'PUSHBUTTON', 'DEFPUSHBUTTON',
              'GROUPBOX', 'EDITTEXT', 'COMBOBOX', 'LISTBOX', 'ICON', 'RADIOBUTTON',
              'CHECKBOX', 'AUTOCHECKBOX', 'AUTORADIOBUTTON', 'STATE3', 'AUTO3STATE',
              'SCROLLBAR')

# Default styles the resource compiler adds for each statement (MSDN "Resource
# definition statements"). WS_CHILD | WS_VISIBLE are always implied.
DEFAULT_STYLE = {
    'LTEXT':          {'SS_LEFT', 'WS_GROUP'},
    'CTEXT':          {'SS_CENTER', 'WS_GROUP'},
    'RTEXT':          {'SS_RIGHT', 'WS_GROUP'},
    'PUSHBUTTON':     {'BS_PUSHBUTTON', 'WS_TABSTOP'},
    'DEFPUSHBUTTON':  {'BS_DEFPUSHBUTTON', 'WS_TABSTOP'},
    'GROUPBOX':       {'BS_GROUPBOX'},
    'EDITTEXT':       {'ES_LEFT', 'WS_BORDER', 'WS_TABSTOP'},
    'COMBOBOX':       {'CBS_SIMPLE', 'WS_TABSTOP'},
    'LISTBOX':        {'LBS_NOTIFY', 'WS_BORDER'},
    'ICON':           {'SS_ICON'},
    'RADIOBUTTON':    {'BS_RADIOBUTTON', 'WS_TABSTOP'},
    'AUTORADIOBUTTON':{'BS_AUTORADIOBUTTON', 'WS_TABSTOP'},
    'CHECKBOX':       {'BS_CHECKBOX', 'WS_TABSTOP'},
    'AUTOCHECKBOX':   {'BS_AUTOCHECKBOX', 'WS_TABSTOP'},
    'CONTROL':        set(),
}

# Statements whose first argument is the text
TEXT_FIRST = {'LTEXT', 'CTEXT', 'RTEXT', 'PUSHBUTTON', 'DEFPUSHBUTTON', 'GROUPBOX',
              'ICON', 'RADIOBUTTON', 'AUTORADIOBUTTON', 'CHECKBOX', 'AUTOCHECKBOX'}


def split_args(s):
    """Split on commas that are not inside a quoted string."""
    out, cur, q, i = [], '', False, 0
    while i < len(s):
        c = s[i]
        if c == '"':
            if q and i + 1 < len(s) and s[i + 1] == '"':   # "" inside a string
                cur += '""'
                i += 2
                continue
            q = not q
            cur += c
        elif c == ',' and not q:
            out.append(cur.strip())
            cur = ''
        else:
            cur += c
        i += 1
    if cur.strip():
        out.append(cur.strip())
    return out


def rc_string(tok):
    if not (tok.startswith('"') and tok.endswith('"')):
        raise ValueError('not a string: ' + tok)
    s = tok[1:-1].replace('""', '"')
    # rc escapes
    s = s.replace('\\r\\n', '\n').replace('\\n', '\n').replace('\\t', '\t').replace('\\\\', '\\')
    return s


def parse_style(expr):
    """'A | B | NOT C' -> (set added, set removed)"""
    add, rem = set(), set()
    if not expr:
        return add, rem
    for part in expr.split('|'):
        p = part.strip()
        if not p:
            continue
        if p.startswith('NOT '):
            rem.add(p[4:].strip())
        elif re.fullmatch(r'0x[0-9A-Fa-f]+|\d+', p):
            if int(p, 0) != 0:
                raise ValueError('numeric style not handled: ' + p)
        else:
            add.add(p)
    return add, rem


class Control:
    pass


class Dialog:
    pass


def read_dialogs(path):
    text = open(path, 'rb').read().decode('cp1252').replace('\r', '')
    lines = text.split('\n')
    dialogs = []
    i = 0
    while i < len(lines):
        m = re.match(r'^(\w+)\s+DIALOGEX\s+(\d+),\s*(\d+),\s*(\d+),\s*(\d+)', lines[i])
        if not m:
            i += 1
            continue
        d = Dialog()
        d.name = m.group(1)
        d.w, d.h = int(m.group(4)), int(m.group(5))
        d.style, d.exstyle, d.caption = set(), set(), None
        d.font = None
        d.controls = []
        i += 1
        while lines[i].strip() != 'BEGIN':
            ln = lines[i].strip()
            # a STYLE line may continue on the next line
            while ln.endswith('|'):
                i += 1
                ln += ' ' + lines[i].strip()
            if ln.startswith('STYLE '):
                d.style = parse_style(ln[6:])[0]
            elif ln.startswith('EXSTYLE '):
                d.exstyle = parse_style(ln[8:])[0]
            elif ln.startswith('CAPTION '):
                d.caption = rc_string(ln[8:].strip())
            elif ln.startswith('FONT '):
                a = split_args(ln[5:])
                d.font = (int(a[0]), rc_string(a[1]))
            elif ln:
                raise ValueError('%s: unknown dialog line: %s' % (d.name, ln))
            i += 1
        i += 1
        # body: join continuation lines into statements
        stmts = []
        while lines[i].strip() != 'END':
            ln = lines[i].strip()
            word = ln.split(None, 1)[0] if ln else ''
            if word in STATEMENTS:
                stmts.append(ln)
            elif ln:
                if not stmts:
                    raise ValueError('%s: continuation without statement: %s' % (d.name, ln))
                stmts[-1] += ' ' + ln
            i += 1
        for st in stmts:
            d.controls.append(parse_control(d.name, st))
        dialogs.append(d)
        i += 1
    return dialogs


def parse_control(dname, st):
    kw, rest = st.split(None, 1)
    a = split_args(rest)
    c = Control()
    c.kw = kw
    c.ex = set()
    if kw == 'CONTROL':
        c.text = rc_string(a[0])
        c.id = a[1]
        c.cls = rc_string(a[2])
        add, rem = parse_style(a[3])
        c.x, c.y, c.w, c.h = (int(v) for v in a[4:8])
        if len(a) > 8:
            c.ex = parse_style(a[8])[0]
    else:
        if kw in TEXT_FIRST:
            c.text = rc_string(a[0])
            a = a[1:]
        else:
            c.text = ''
        c.id = a[0]
        c.x, c.y, c.w, c.h = (int(v) for v in a[1:5])
        add, rem = parse_style(a[5] if len(a) > 5 else '')
        if len(a) > 6:
            c.ex = parse_style(a[6])[0]
        c.cls = None
    c.style = (DEFAULT_STYLE[kw] | {'WS_CHILD', 'WS_VISIBLE'} | add) - rem
    c.dialog = dname
    return c

# ---------------------------------------------------------------------------
# Win32 control -> Qt widget
# ---------------------------------------------------------------------------

# Every style that occurs must be listed here, either handled or with the
# reason it needs nothing. Unknown styles stop the script.
HANDLED_ELSEWHERE = {
    'WS_CHILD':       'every control is a child widget',
    'WS_VISIBLE':     'visible is the default; NOT WS_VISIBLE -> visible=false',
    'WS_GROUP':       'radio-button grouping (QButtonGroup)',
    'WS_TABSTOP':     'tab order (<tabstops>); without it -> focusPolicy ClickFocus',
    'WS_BORDER':      'frame of edits and lists',
    'WS_VSCROLL':     'vertical scroll bar policy',
    'WS_HSCROLL':     'horizontal scroll bar policy',
    'BS_PUSHBUTTON':  'QPushButton',
    'BS_DEFPUSHBUTTON': 'QPushButton default=true',
    'BS_GROUPBOX':    'QGroupBox',
    'BS_AUTOCHECKBOX':'QCheckBox',
    'BS_CHECKBOX':    'QCheckBox (the dialog code toggles it, as in the original)',
    'BS_AUTORADIOBUTTON': 'QRadioButton',
    'BS_RADIOBUTTON': 'QRadioButton (the dialog code checks it, as in the original)',
    'BS_LEFT':        'only used on group boxes here: QGroupBox title is left-aligned by default',
    'SS_LEFT':        'QLabel AlignLeft | AlignTop',
    'SS_CENTER':      'QLabel AlignHCenter | AlignTop',
    'SS_RIGHT':       'QLabel AlignRight | AlignTop',
    'SS_ICON':        'QLabel; the dialog code sets the icon pixmap',
    'SS_SUNKEN':      'QLabel frameShape Panel, frameShadow Sunken',
    'SS_NOTIFY':      'property nstNotify=true; the dialog code reacts to clicks (About links)',
    'ES_LEFT':        'QLineEdit default alignment',
    'ES_CENTER':      'QLineEdit alignment AlignHCenter',
    'ES_AUTOHSCROLL': 'QLineEdit always scrolls; for multiline: no word wrap',
    'ES_READONLY':    'readOnly=true',
    'ES_NUMBER':      'property nstNumber=true; DialogUnits_qt installs a digits-only validator',
    'ES_UPPERCASE':   'property nstUpperCase=true; DialogUnits_qt upper-cases typed text',
    'ES_MULTILINE':   'QPlainTextEdit (fast with large text such as the log file)',
    'ES_WANTRETURN':  'QPlainTextEdit always takes the Return key',
    'CBS_DROPDOWNLIST': 'QComboBox, not editable',
    'CBS_SIMPLE':     'never left in effect here (all combo boxes are drop-down lists)',
    'LBS_NOTIFY':     'QListWidget signals',
    'LBS_HASSTRINGS': 'QListWidget items are strings',
    'LBS_NOINTEGRALHEIGHT': 'Qt list widgets never snap their height to whole rows',
    'LBS_NOSEL':      'selectionMode NoSelection',
    'LBS_SORT':       'sortingEnabled=true',
    'LVS_REPORT':     'QTreeWidget without root decoration (QTreeView for the launcher list)',
    'LVS_LIST':       'QListWidget, top-to-bottom wrapping flow',
    'LVS_SINGLESEL':  'selectionMode SingleSelection',
    'LVS_SHOWSELALWAYS': 'Qt item views always show the selection',
    'LVS_ALIGNLEFT':  'items start at the left (Qt default)',
    'LVS_SORTASCENDING': 'sortingEnabled=true',
    'TVS_DISABLEDRAGDROP': 'drag is off by default',
    'TVS_SHOWSELALWAYS': 'Qt item views always show the selection',
    'TVS_NOSCROLL':   'scroll bars AlwaysOff',
    'TVS_FULLROWSELECT': 'selectionBehavior SelectRows',
    'TBS_BOTH':       'tickPosition TicksBothSides (unless TBS_NOTICKS)',
    'TBS_NOTICKS':    'tickPosition NoTicks',
    'TBS_VERT':       'orientation Vertical, inverted so the minimum is at the top as in Win32',
    'TBS_TOP':        'tickPosition TicksAbove',
    'TBS_AUTOTICKS':  'tickInterval 1 (a tick per step)',
}
HANDLED_EX = {
    'WS_EX_CLIENTEDGE': 'item views keep their sunken frame',
    'WS_EX_STATICEDGE': 'thin frame: list views keep their frame; sliders and edits ignore it (the native style draws them)',
    'WS_EX_ACCEPTFILES': 'acceptDrops=true',
    'WS_EX_TOOLWINDOW': 'property nstToolWindow=true -> Qt::Tool',
}
DIALOG_STYLE = {
    'DS_SETFONT':     'font handled by DialogUnits_qt (system font)',
    'DS_FIXEDSYS':    'no effect when DS_SETFONT is given',
    'DS_MODALFRAME':  'fixed-size dialog frame',
    'DS_SETFOREGROUND': 'activateWindow() when shown',
    'WS_POPUP':       'top-level QDialog',
    'WS_CAPTION':     'title bar',
    'WS_SYSMENU':     'close button (nstSysMenu)',
    'WS_VISIBLE':     'shown on creation (modeless dialogs)',
    'WS_THICKFRAME':  'resizable (nstResizable)',
    'WS_MINIMIZEBOX': 'minimize button (nstMinimizeBox)',
    'WS_MAXIMIZEBOX': 'maximize button (nstMaximizeBox)',
}

# Reference dialog base units used only for the <geometry> Designer shows.
# MS Shell Dlg 8 at 96 dpi = 6 x 13; other sizes scale with the point size;
# Fixedsys = 8 x 15.
def ref_base(d):
    pt, face = d.font
    if face.lower() == 'fixedsys':
        return 8, 15
    return round(6 * pt / 8), round(13 * pt / 8)


def muldiv(a, b, c):
    # Win32 MulDiv: rounds half away from zero
    v = a * b
    q, r = divmod(abs(v), c)
    if 2 * r >= c:
        q += 1
    return q if v >= 0 else -q


def qt_class(c):
    kw, s = c.kw, c.style
    if kw in ('LTEXT', 'CTEXT', 'RTEXT', 'ICON'):
        return 'QLabel'
    if kw in ('PUSHBUTTON', 'DEFPUSHBUTTON'):
        return 'QPushButton'
    if kw == 'GROUPBOX':
        return 'QGroupBox'
    if kw == 'EDITTEXT':
        return 'QPlainTextEdit' if 'ES_MULTILINE' in s else 'QLineEdit'
    if kw == 'COMBOBOX':
        return 'QComboBox'
    if kw == 'LISTBOX':
        return 'QListWidget'
    if kw in ('RADIOBUTTON', 'AUTORADIOBUTTON'):
        return 'QRadioButton'
    if kw in ('CHECKBOX', 'AUTOCHECKBOX'):
        return 'QCheckBox'
    if kw == 'CONTROL':
        cls = c.cls
        if cls == 'Button':
            if s & {'BS_AUTOCHECKBOX', 'BS_CHECKBOX', 'BS_AUTO3STATE', 'BS_3STATE'}:
                return 'QCheckBox'
            if s & {'BS_AUTORADIOBUTTON', 'BS_RADIOBUTTON'}:
                return 'QRadioButton'
            if 'BS_GROUPBOX' in s:
                return 'QGroupBox'
            return 'QPushButton'
        if cls == 'msctls_trackbar32':
            return 'QSlider'
        if cls == 'SysListView32':
            if 'LVS_REPORT' in s:
                # The launcher's file list can hold every ROM on the disk: the
                # original fills it on demand (LVN_GETDISPINFO), so here it is
                # a model-based QTreeView decided up front, not an item widget.
                return 'QTreeView' if c.id in MODEL_LISTS else 'QTreeWidget'
            return 'QListWidget'
        if cls == 'SysTreeView32':
            return 'QTreeWidget'
        if cls == 'Static':
            return 'QLabel'
        if cls == 'Edit':
            return 'QPlainTextEdit' if 'ES_MULTILINE' in s else 'QLineEdit'
    raise ValueError('%s: no Qt mapping for %s %s %s' % (c.dialog, kw, c.cls, c.id))


def check_styles(d):
    for st in d.style:
        if st not in DIALOG_STYLE:
            raise ValueError('%s: unknown dialog style %s' % (d.name, st))
    for st in d.exstyle:
        if st not in HANDLED_EX:
            raise ValueError('%s: unknown dialog exstyle %s' % (d.name, st))
    for c in d.controls:
        for st in c.style:
            if st not in HANDLED_ELSEWHERE:
                raise ValueError('%s %s: unknown style %s' % (d.name, c.id, st))
        for st in c.ex:
            if st not in HANDLED_EX:
                raise ValueError('%s %s: unknown exstyle %s' % (d.name, c.id, st))

# ---------------------------------------------------------------------------
# Writing the .ui
# ---------------------------------------------------------------------------

def esc(s):
    return html.escape(s, quote=False)


def prop(name, kind, value, ind):
    return '%s<property name="%s">\n%s <%s>%s</%s>\n%s</property>\n' % (
        ind, name, ind, kind, value, kind, ind)


def prop_rect(name, x, y, w, h, ind):
    return ('%s<property name="%s">\n%s <rect>\n%s  <x>%d</x>\n%s  <y>%d</y>\n'
            '%s  <width>%d</width>\n%s  <height>%d</height>\n%s </rect>\n%s</property>\n') % (
        ind, name, ind, ind, x, ind, y, ind, w, ind, h, ind, ind)


def dyn_rect(name, x, y, w, h, ind):
    return ('%s<property name="%s" stdset="0">\n%s <rect>\n%s  <x>%d</x>\n%s  <y>%d</y>\n'
            '%s  <width>%d</width>\n%s  <height>%d</height>\n%s </rect>\n%s</property>\n') % (
        ind, name, ind, ind, x, ind, y, ind, w, ind, h, ind, ind)


def dyn(name, kind, value, ind):
    # 1.540.14: string properties of our own (nstFontKind, nstFontFace) are settings, not text to
    # translate: notr="true" keeps uic from passing them through QCoreApplication::translate
    opening = 'string notr="true"' if kind == 'string' else kind
    return '%s<property name="%s" stdset="0">\n%s <%s>%s</%s>\n%s</property>\n' % (
        ind, name, ind, opening, value, kind, ind)


def label_text(t):
    # A Win32 static shows '&x' as underlined x and '&&' as '&'. A QLabel
    # without a buddy shows '&' literally, so resolve it here.
    return re.sub(r'&(&?)', lambda m: '&' if m.group(1) else '', t)


def contains(g, c):
    return g.x <= c.x and g.y <= c.y and c.x + c.w <= g.x + g.w and c.y + c.h <= g.y + g.h


COMBO_EDIT_DLU = 14     # height of the closed combo box (selection field), in DLU


def convert(d):
    check_styles(d)
    bx, by = ref_base(d)

    # unique objectNames: IDC_STATIC (and other repeats) get a running number
    seen = {}
    for c in d.controls:
        c.qt = qt_class(c)
        n = c.id
        if n == '-1':
            # 1.540.14: one control in the original writes the static id as a plain -1
            # (IDD_VIDEO_FILTER_2XSAI's group box); it is IDC_STATIC (= -1) like the others.
            # Before, it became objectName "-1" (uic member "_1").
            n = c.id = 'IDC_STATIC'
        if n == 'IDC_STATIC' or n in seen:
            seen[n] = seen.get(n, 0) + 1
            c.name = '%s_%d' % (n, seen[n])
        else:
            seen[n] = 0
            c.name = n
        # combo boxes: the rc height includes the drop-down list
        c.vh = c.h
        if c.qt == 'QComboBox':
            c.vh = min(c.h, COMBO_EDIT_DLU)
        c.parent = None
        c.children = []
        c.alone = False
        c.bgroup = None

    # 1.540.17: template order, counting only the original's controls
    index = 0
    for c in d.controls:
        if getattr(c, 'port', False):
            c.index = -1
        else:
            c.index = index
            index += 1

    # group boxes become parents of what lies inside them (smallest box wins)
    boxes = [c for c in d.controls if c.qt == 'QGroupBox']
    for c in d.controls:
        best = None
        for g in boxes:
            if g is c:
                continue
            probe = Control()
            probe.x, probe.y, probe.w, probe.h = c.x, c.y, c.w, c.vh
            if contains(g, probe) and (best is None or g.w * g.h < best.w * best.h):
                best = g
        c.parent = best
        if best:
            best.children.append(c)

    # radio groups, the Win32 way
    groups, gid, cur = {}, 0, []
    for c in d.controls:
        if 'WS_GROUP' in c.style:
            gid += 1
        c.gid = gid
        if c.qt == 'QRadioButton':
            groups.setdefault(gid, []).append(c)
    bgroups = []
    for g, members in groups.items():
        if len(members) == 1:
            # A radio button alone in its Win32 group is not exclusive with
            # anything; the dialog code checks/unchecks it (e.g. "Auto" in the
            # ScaleX/HqX filter dialogs). Qt must not tie it to its siblings.
            members[0].alone = True
            continue
        name = 'BG_' + members[0].name
        for c in members:
            c.bgroup = name
        bgroups.append(name)

    out = []
    w = out.append
    w('<?xml version="1.0" encoding="UTF-8"?>\n')
    w('<!-- Generated by tools/rc2ui.py from the original language.rc (%s). -->\n' % d.name)
    w('<!-- Geometry is in reference pixels; nstDlu holds the original dialog units. -->\n')
    w('<ui version="4.0">\n')
    w(' <class>%s</class>\n' % d.name)
    w(' <widget class="QDialog" name="%s">\n' % d.name)
    ind = '  '
    w(prop_rect('geometry', 0, 0, muldiv(d.w, bx, 4), muldiv(d.h, by, 8), ind))
    if d.caption is not None:
        w(prop('windowTitle', 'string', esc(d.caption), ind))
    if 'WS_EX_ACCEPTFILES' in d.exstyle:
        w(prop('acceptDrops', 'bool', 'true', ind))
    w(dyn_rect('nstDlu', 0, 0, d.w, d.h, ind))
    w(dyn('nstFontPointSize', 'number', d.font[0], ind))
    w(dyn('nstFontKind', 'string', 'fixed' if d.font[1].lower() == 'fixedsys' else 'ui', ind))
    w(dyn('nstFontFace', 'string', esc(d.font[1]), ind))
    w(dyn('nstResizable', 'bool', 'true' if 'WS_THICKFRAME' in d.style else 'false', ind))
    w(dyn('nstSysMenu', 'bool', 'true' if 'WS_SYSMENU' in d.style else 'false', ind))
    w(dyn('nstMinimizeBox', 'bool', 'true' if 'WS_MINIMIZEBOX' in d.style else 'false', ind))
    w(dyn('nstMaximizeBox', 'bool', 'true' if 'WS_MAXIMIZEBOX' in d.style else 'false', ind))
    w(dyn('nstToolWindow', 'bool', 'true' if 'WS_EX_TOOLWINDOW' in d.exstyle else 'false', ind))
    w(dyn('nstSetForeground', 'bool', 'true' if 'DS_SETFOREGROUND' in d.style else 'false', ind))

    def emit(c, ind):
        s = c.style
        w('%s<widget class="%s" name="%s">\n' % (ind, c.qt, c.name))
        i2 = ind + ' '
        px = muldiv(c.x, bx, 4)
        py = muldiv(c.y, by, 8)
        pw = muldiv(c.w, bx, 4)
        ph = muldiv(c.vh, by, 8)
        if c.parent:
            px -= muldiv(c.parent.x, bx, 4)
            py -= muldiv(c.parent.y, by, 8)
        w(prop_rect('geometry', px, py, pw, ph, i2))
        if 'WS_VISIBLE' not in s:
            w(prop('visible', 'bool', 'false', i2))
        if 'WS_DISABLED' in s:
            w(prop('enabled', 'bool', 'false', i2))
        focusable = c.qt not in ('QLabel', 'QGroupBox')
        if focusable and 'WS_TABSTOP' not in s:
            w(prop('focusPolicy', 'enum', 'Qt::ClickFocus', i2))
        t = c.qt
        if t == 'QLabel':
            if c.kw == 'ICON' or 'SS_ICON' in s:
                w(prop('alignment', 'set', 'Qt::AlignLeft|Qt::AlignTop', i2))
                w(dyn('nstIcon', 'bool', 'true', i2))
            else:
                w(prop('text', 'string', esc(label_text(c.text)), i2))
                h = 'Qt::AlignLeft'
                if 'SS_CENTER' in s:
                    h = 'Qt::AlignHCenter'
                elif 'SS_RIGHT' in s:
                    h = 'Qt::AlignRight'
                w(prop('alignment', 'set', h + '|Qt::AlignTop', i2))
                # Win32 statics wrap at word breaks. Only labels with room for two or more
                # lines (16+ DLU) wrap here; a one-line label that wrapped would lose its
                # second line, so it stays one line and DialogUnits_qt widens it instead.
                if c.h >= 16:
                    w(prop('wordWrap', 'bool', 'true', i2))
                w(prop('textFormat', 'enum', 'Qt::PlainText', i2))
            if 'SS_SUNKEN' in s:
                w(prop('frameShape', 'enum', 'QFrame::Panel', i2))
                w(prop('frameShadow', 'enum', 'QFrame::Sunken', i2))
            if 'SS_NOTIFY' in s:
                w(dyn('nstNotify', 'bool', 'true', i2))
        elif t == 'QPushButton':
            w(prop('text', 'string', esc(c.text), i2))
            if c.kw == 'DEFPUSHBUTTON' or 'BS_DEFPUSHBUTTON' in s:
                w(prop('default', 'bool', 'true', i2))
        elif t == 'QGroupBox':
            w(prop('title', 'string', esc(c.text), i2))
        elif t in ('QCheckBox', 'QRadioButton'):
            w(prop('text', 'string', esc(c.text), i2))
            if getattr(c, 'alone', False):
                w(prop('autoExclusive', 'bool', 'false', i2))
        elif t == 'QLineEdit':
            if 'ES_CENTER' in s:
                w(prop('alignment', 'set', 'Qt::AlignHCenter|Qt::AlignVCenter', i2))
            if 'ES_READONLY' in s:
                w(prop('readOnly', 'bool', 'true', i2))
            if 'WS_BORDER' not in s and not c.ex & {'WS_EX_CLIENTEDGE', 'WS_EX_STATICEDGE'}:
                w(prop('frame', 'bool', 'false', i2))
            if 'ES_NUMBER' in s:
                w(dyn('nstNumber', 'bool', 'true', i2))
            if 'ES_UPPERCASE' in s:
                w(dyn('nstUpperCase', 'bool', 'true', i2))
        elif t == 'QPlainTextEdit':
            if 'ES_READONLY' in s:
                w(prop('readOnly', 'bool', 'true', i2))
            nowrap = bool(s & {'ES_AUTOHSCROLL', 'WS_HSCROLL'})
            w(prop('lineWrapMode', 'enum',
                   'QPlainTextEdit::NoWrap' if nowrap else 'QPlainTextEdit::WidgetWidth', i2))
            w(prop('verticalScrollBarPolicy', 'enum',
                   'Qt::ScrollBarAlwaysOn' if 'WS_VSCROLL' in s else 'Qt::ScrollBarAlwaysOff', i2))
            w(prop('horizontalScrollBarPolicy', 'enum',
                   'Qt::ScrollBarAlwaysOn' if 'WS_HSCROLL' in s else 'Qt::ScrollBarAlwaysOff', i2))
            if 'WS_BORDER' not in s and not c.ex & {'WS_EX_CLIENTEDGE', 'WS_EX_STATICEDGE'}:
                w(prop('frameShape', 'enum', 'QFrame::NoFrame', i2))
        elif t == 'QComboBox':
            if 'CBS_DROPDOWNLIST' not in s:
                raise ValueError('%s %s: only drop-down lists are handled' % (d.name, c.id))
            # Common Controls 6 (the original's manifest) shows at least 30 rows
            w(prop('maxVisibleItems', 'number', '30', i2))
            w(dyn('nstDluListHeight', 'number', c.h, i2))
        elif t == 'QListWidget':
            if c.cls == 'SysListView32':   # LVS_LIST
                w(prop('flow', 'enum', 'QListView::TopToBottom', i2))
                w(dyn('isWrapping', 'bool', 'true', i2))   # uic would call setIsWrapping(); the setter is setWrapping()
                w(prop('resizeMode', 'enum', 'QListView::Adjust', i2))
                w(prop('horizontalScrollBarPolicy', 'enum', 'Qt::ScrollBarAsNeeded', i2))
                w(prop('verticalScrollBarPolicy', 'enum', 'Qt::ScrollBarAlwaysOff', i2))
                if 'LVS_SINGLESEL' in s:
                    w(prop('selectionMode', 'enum', 'QAbstractItemView::SingleSelection', i2))
                else:
                    w(prop('selectionMode', 'enum', 'QAbstractItemView::ExtendedSelection', i2))
                if 'LVS_SORTASCENDING' in s:
                    w(prop('sortingEnabled', 'bool', 'true', i2))
            else:                           # LISTBOX
                w(prop('verticalScrollBarPolicy', 'enum',
                       'Qt::ScrollBarAsNeeded' if 'WS_VSCROLL' in s else 'Qt::ScrollBarAlwaysOff', i2))
                w(prop('horizontalScrollBarPolicy', 'enum',
                       'Qt::ScrollBarAsNeeded' if 'WS_HSCROLL' in s else 'Qt::ScrollBarAlwaysOff', i2))
                w(prop('selectionMode', 'enum',
                       'QAbstractItemView::NoSelection' if 'LBS_NOSEL' in s
                       else 'QAbstractItemView::SingleSelection', i2))
                if 'LBS_SORT' in s:
                    w(prop('sortingEnabled', 'bool', 'true', i2))
            if 'WS_BORDER' not in s and not c.ex & {'WS_EX_CLIENTEDGE', 'WS_EX_STATICEDGE'}:
                w(prop('frameShape', 'enum', 'QFrame::NoFrame', i2))
        elif t in ('QTreeWidget', 'QTreeView'):
            if c.cls == 'SysListView32':    # LVS_REPORT
                w(prop('rootIsDecorated', 'bool', 'false', i2))
                w(prop('uniformRowHeights', 'bool', 'true', i2))
                w(prop('itemsExpandable', 'bool', 'false', i2))
                w(prop('allColumnsShowFocus', 'bool', 'true', i2))
                w(prop('selectionBehavior', 'enum', 'QAbstractItemView::SelectRows', i2))
                w(prop('selectionMode', 'enum',
                       'QAbstractItemView::SingleSelection' if 'LVS_SINGLESEL' in s
                       else 'QAbstractItemView::ExtendedSelection', i2))
            else:                           # SysTreeView32
                w(prop('headerHidden', 'bool', 'true', i2))
                w(prop('rootIsDecorated', 'bool',
                       'true' if s & {'TVS_HASBUTTONS', 'TVS_LINESATROOT'} else 'false', i2))
                if 'TVS_FULLROWSELECT' in s:
                    w(prop('selectionBehavior', 'enum', 'QAbstractItemView::SelectRows', i2))
                if 'TVS_NOSCROLL' in s:
                    w(prop('verticalScrollBarPolicy', 'enum', 'Qt::ScrollBarAlwaysOff', i2))
                    w(prop('horizontalScrollBarPolicy', 'enum', 'Qt::ScrollBarAlwaysOff', i2))
            if 'WS_BORDER' not in s and not c.ex & {'WS_EX_CLIENTEDGE', 'WS_EX_STATICEDGE'}:
                w(prop('frameShape', 'enum', 'QFrame::NoFrame', i2))
            if t == 'QTreeWidget':
                # uic needs at least one column; the dialog code sets the real ones
                pass
        elif t == 'QSlider':
            vert = 'TBS_VERT' in s
            w(prop('orientation', 'enum', 'Qt::Vertical' if vert else 'Qt::Horizontal', i2))
            if vert:
                # Win32 vertical trackbars have the minimum at the top
                w(prop('invertedAppearance', 'bool', 'true', i2))
                w(prop('invertedControls', 'bool', 'true', i2))
            if 'TBS_NOTICKS' in s:
                tp = 'QSlider::NoTicks'
            elif 'TBS_BOTH' in s:
                tp = 'QSlider::TicksBothSides'
            elif 'TBS_TOP' in s or 'TBS_LEFT' in s:
                tp = 'QSlider::TicksAbove'
            else:
                tp = 'QSlider::TicksBelow'
            w(prop('tickPosition', 'enum', tp, i2))
            if 'TBS_AUTOTICKS' in s:
                w(prop('tickInterval', 'number', '1', i2))
        if getattr(c, 'bgroup', None):
            w('%s<attribute name="buttonGroup">\n%s <string notr="true">%s</string>\n%s</attribute>\n'
              % (i2, i2, c.bgroup, i2))
        w(dyn_rect('nstDlu', c.x, c.y, c.w, c.vh, i2))
        # 1.540.17: the control's number and its place in the template, so the dialog can take the
        # text and layout of an original .nlg language pack (which has numbers, not names); the
        # port's own lines (About box) are not in any pack: index -1
        # 1.540.64: the controls taken over from Nestopia UE keep their numbers (the code finds them by it)
        w(dyn('nstId', 'number', -1 if getattr(c, 'port', False) and not getattr(c, 'numbered', False) else control_number(c.id), i2))
        w(dyn('nstIndex', 'number', -1 if getattr(c, 'port', False) else c.index, i2))
        for ch in c.children:
            emit(ch, i2)
        w('%s</widget>\n' % ind)

    for c in d.controls:
        if c.parent is None:
            emit(c, ind)
    w(' </widget>\n')

    tabs = [c for c in d.controls if c.qt not in ('QLabel', 'QGroupBox') and 'WS_TABSTOP' in c.style]
    if len(tabs) > 1:
        w(' <tabstops>\n')
        for c in tabs:
            w('  <tabstop>%s</tabstop>\n' % c.name)
        w(' </tabstops>\n')
    w(' <resources/>\n')
    w(' <connections/>\n')
    if bgroups:
        w(' <buttongroups>\n')
        for g in bgroups:
            w('  <buttongroup name="%s"/>\n' % g)
        w(' </buttongroups>\n')
    w('</ui>\n')
    return ''.join(out)



# ---------------------------------------------------------------------------
# Control numbers
# ---------------------------------------------------------------------------

# 1.540.17: control numbers, from the resource.h next to the .rc, plus the Win32 standard
# button ids (winuser.h) the dialogs use; IDC_STATIC is -1
CONTROL_NUMBERS = {'IDOK': 1, 'IDCANCEL': 2, 'IDABORT': 3, 'IDRETRY': 4, 'IDIGNORE': 5,
                   'IDYES': 6, 'IDNO': 7, 'IDCLOSE': 8, 'IDHELP': 9, 'IDC_STATIC': -1}


def read_numbers(rc, extra=()):
    with open(os.path.join(os.path.dirname(os.path.abspath(rc)), 'resource.h'), encoding='latin-1') as f:
        for line in f:
            m = re.match(r'#define\s+(\w+)\s+(-?\d+)\s*$', line.strip())
            if m and m.group(1) not in CONTROL_NUMBERS:
                CONTROL_NUMBERS[m.group(1)] = int(m.group(2))
    # numbers a program adds for its own controls (Nestopia 1.540.64: what it takes over from Nestopia UE)
    for name, v in extra:
        assert name not in CONTROL_NUMBERS, name
        CONTROL_NUMBERS[name] = v


def control_number(name):
    if name not in CONTROL_NUMBERS:
        raise ValueError('%s: not in resource.h' % name)
    return CONTROL_NUMBERS[name]


# ---------------------------------------------------------------------------
# Writing
# ---------------------------------------------------------------------------

def write(dialogs, outdir, report=None, prefix='', tool='rc2ui'):
    """The .ui files, <prefix>DialogList.inl (one NST_DIALOG(name) per dialog) and <prefix>DialogUi.hpp (every
    ui_<name>.h); report: a Markdown summary. tool: the name the generated files say made them."""
    rows = []
    for d in dialogs:
        ui = convert(d)
        with open('%s/%s.ui' % (outdir, d.name), 'w', encoding='utf-8', newline='\n') as f:
            f.write(ui)
        kinds = {}
        for c in d.controls:
            kinds[c.qt] = kinds.get(c.qt, 0) + 1
        nb = sum(1 for c in d.controls if getattr(c, 'bgroup', None))
        rows.append((d.name, d.w, d.h, d.font, len(d.controls), kinds, nb))
    # List for code that needs every dialog (the preview tool, the uic check)
    with open('%s/%sDialogList.inl' % (outdir, prefix), 'w', encoding='utf-8', newline='\n') as f:
        f.write('// Generated by %s: one NST_DIALOG(name) per .ui file, in language.rc order.\n' % tool)
        for d in dialogs:
            f.write('NST_DIALOG(%s)\n' % d.name)
    # One header that pulls in every uic-generated class
    guard = re.sub(r'(?<!^)(?=[A-Z])', '_', prefix).upper().replace('__', '_')
    guard = (guard + '_' if guard else '') + 'DIALOGUI_H'
    with open('%s/%sDialogUi.hpp' % (outdir, prefix), 'w', encoding='utf-8', newline='\n') as f:
        f.write('// Generated by %s: includes the uic output of every dialog .ui file.\n' % tool)
        f.write('#ifndef %s\n#define %s\n#pragma once\n' % (guard, guard))
        for d in dialogs:
            f.write('#include "ui_%s.h"\n' % d.name)
        f.write('#endif\n')
    print('%d dialogs, %d controls' % (len(dialogs), sum(r[4] for r in rows)))
    if report:
        with open(report, 'w', encoding='utf-8', newline='\n') as f:
            f.write('# rc2ui report (generated by %s)\n\n' % tool)
            f.write('%d dialogs, %d controls.\n\n' % (len(dialogs), sum(r[4] for r in rows)))
            f.write('| Dialog | Size (DLU) | Original font | Controls | Qt widgets |\n|---|---|---|---|---|\n')
            for name, dw, dh, font, n, kinds, nb in rows:
                k = ', '.join('%s %d' % (q, kinds[q]) for q in sorted(kinds))
                f.write('| %s | %d x %d | %s %d | %d | %s |\n' % (name, dw, dh, font[1], font[0], n, k))
            f.write('\n## How each Win32 style is handled\n\n| Style | Qt |\n|---|---|\n')
            for k in sorted(DIALOG_STYLE):
                f.write('| %s | %s |\n' % (k, DIALOG_STYLE[k]))
            for k in sorted(HANDLED_ELSEWHERE):
                f.write('| %s | %s |\n' % (k, HANDLED_ELSEWHERE[k]))
            for k in sorted(HANDLED_EX):
                f.write('| %s | %s |\n' % (k, HANDLED_EX[k]))


def main():
    if len(sys.argv) < 3:
        print('usage: rc2ui_core.py file.rc outdir [report.md] [prefix]')
        return 2
    rc, outdir = sys.argv[1], sys.argv[2]
    read_numbers(rc)
    write(read_dialogs(rc), outdir, sys.argv[3] if len(sys.argv) > 3 else None, sys.argv[4] if len(sys.argv) > 4 else '',
          'rc2ui_core.py')
    return 0


if __name__ == '__main__':
    sys.exit(main())
