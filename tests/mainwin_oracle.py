#!/usr/bin/env python3
#
# C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
#
"""mainwin_oracle.py: the Windows interface's main window (GUI/win32/mainmodel.cpp, 50) against the
real Motif program.  Both start from the same resources at the same frozen time and do the same
steps: here with xdotool clicks and typing on the Motif window, there by tests/mainmodel_test.cpp.
tests/mainwin_shim.c (LD_PRELOAD) logs every label, colour and pixmap XtSetValues puts on a widget;
after each step all fields, the status line, Update / Stop, the DST / sun / moon marks, NEW
CIRCUMSTANCES (blinking or not) and the whole calendar are compared.

usage: mainwin_oracle.py --bin <system Motif xephem> --model <mainmodel_test> [--share GUI/xephem] [--only name]
Needs: Xvfb xdotool, cc and the Xt headers for the shim.  Prints MAINWIN_ORACLE RESULT: PASS | FAIL | SKIP.
"""
import argparse, os, re, shutil, subprocess, sys, tempfile, time

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap.add_argument('--bin', required=True)
ap.add_argument('--model', required=True)
ap.add_argument('--share', default=TOP + '/GUI/xephem')
ap.add_argument('--only', default='')
ap.add_argument('--keep', action='store_true', help='show the values too')
opt = ap.parse_args()
opt.bin, opt.model, opt.share = map(os.path.abspath, (opt.bin, opt.model, opt.share))

need = [p for p in ('Xvfb', 'xdotool', 'cc') if not shutil.which(p)]
if need: print('MAINWIN_ORACLE RESULT: SKIP (missing %s)' % ', '.join(need)); sys.exit(0)

# where things are on the Motif main window (303 x 489, no window manager)
FIELD = {'SiteNm': (82, 138), 'Lat': (125, 157), 'Long': (125, 176), 'Elev': (125, 194), 'TempC': (125, 212),
         'Pres': (125, 229), 'Equinox': (125, 247), 'JD': (125, 302), 'UTCDate': (125, 321),
         'UTCTime': (125, 340), 'LST': (125, 357), 'TZName': (125, 375), 'TZone': (125, 393),
         'LDate': (125, 411), 'LTime': (125, 430), 'DeltaT': (125, 448), 'TwiDip': (262, 303),
         'StepSz': (262, 414), 'NSteps': (262, 431), 'Pause': (262, 450)}
BUTTON = {'update': (150, 475), 'back': (181, 397), 'fwd': (196, 397), 'rt': (289, 397)}
CUT_X = (179, 194, 233, 273, 288)
DAY_X, DAY_Y = (180, 197, 215, 233, 251, 269, 288), (170, 185, 200, 215, 231, 246)

SITE = 'XEphem.Sitename:\nXEphem.Lat: %s\nXEphem.Long: %s\nXEphem.TZone: %s\nXEphem.TZName: %s\n'
SYDNEY = SITE % ('-33:52:00', '-151:12:00', '-11', 'AEDT') + \
    'XEphem.StepSize: Dawn\nXEphem.TwilightDip: 6\nXEphem.Equinox: EOD\nXEphem.DeltaT: 70.5\n' \
    'XEphem*Precision.Hi.set: False\nXEphem*Units.English.set: True\nXEphem*TZone.Local.set: False\n' \
    'XEphem*DateFormat.M/D/Y.set: False\nXEphem*DateFormat.Y/M/D.set: True\n' \
    'XEphem.Pressure: 29.83 in\nXEphem.Temp: 14.0 F\nXEphem.Elevation: 30\n'
MCMURDO = SITE % ('-77:51:00', '-166:40:00', '-13', 'NZDT') + \
    'XEphem.StepSize: Sun set\nXEphem.Elevation: 24\nXEphem.Temp: -5\n'
MONDAY = 'XEphem*WeekStart.Sunday.set: False\nXEphem*WeekStart.Monday.set: True\n' \
    'XEphem*DateFormat.M/D/Y.set: False\nXEphem*DateFormat.D/M/Y.set: True\nXEphem.Sitename: Greenwich, E*\n'
SATURDAY = 'XEphem*WeekStart.Sunday.set: False\nXEphem*WeekStart.Saturday.set: True\n' \
    'XEphem.Sitename: Melbourne*\n'

E0 = 1797631200     # 2026-12-18 22:00 UTC
CASES = [   # name, resources, epoch, steps (each followed by a comparison)
    ('default', '', E0, ['update', 'fwd', 'back', 'prompt StepSz 1:00:00', 'update', 'update', 'back',
        'prompt NSteps 7', 'fwd', 'back', 'update', 'update',
        'prompt Pause 0.2', 'prompt NSteps 3', 'update', 'cut 4', 'cut 0', 'update']),
    ('sydney', SYDNEY, E0, ['update', 'update', 'back', 'day 17', 'cut 3', 'cut 2', 'update', 'apply Equinox',
        'apply Equinox', 'apply DeltaT', 'apply Pres', 'prompt TempC 50', 'prompt Elev 500']),
    ('mcmurdo', MCMURDO, E0, ['update', 'fwd', 'stepopt 11', 'update', 'update', 'stepopt 12', 'update', 'back',
        'stepopt 9', 'update', 'stepopt 10', 'update', 'stepopt 13', 'update', 'stepopt 14', 'back']),
    ('greenwich', MONDAY, 1782000000, ['day 0', 'day 41', 'cut 1', 'cut 2', 'stepopt 7', 'update', 'stepopt 8',
        'update', 'stepopt 6', 'update', 'stepopt 5', 'back', 'prompt TwiDip 12', 'update']),
    ('melbourne', SATURDAY, 1743861600, ['cut 0', 'cut 0', 'cut 4', 'stepopt 1', 'update', 'back', 'stepopt 3',
        'update', 'stepopt 4', 'fwd']),
    ('prompts', '', E0, ['prompt Lat 40:30:00', 'prompt Long 74:0:30', 'prompt JD 2461000.25',
        'prompt UTCDate 2/29/2028', 'prompt UTCTime 3:14:15', 'prompt LST 12:00:00', 'prompt TZone -5:30',
        'prompt TZName IST', 'prompt LDate 1/1/2030', 'prompt LTime 23:59:59', 'apply LTime', 'apply UTCTime',
        'prompt DeltaT 65', 'apply DeltaT', 'prompt DeltaT 99.5', 'prompt Equinox 1950', 'prompt StepSz 3d',
        'update', 'prompt StepSz 2s', 'update', 'prompt StepSz 1y', 'back', 'apply NSteps', 'apply NSteps',
        'apply Pause', 'apply Pause', 'apply Pres', 'prompt Pres 900', 'prompt TempC -20', 'prompt Elev 3000',
        'prompt TwiDip 6', 'prompt Lat -10', 'update']),
    ('realtime', '', E0, ['prompt StepSz 24:00:00', 'update', 'rt', 'update', 'update']),
]

# ---- the marks: which bitmap a pixmap was made from (mainmenu.cpp's arrays, 13x13)
src = open(opt.share + '/mainmenu.cpp').read()
BITS = {''.join(re.findall(r'0x(..)', m.group(2))): m.group(1)
        for m in re.finditer(r'static unsigned char (\w+)_bits\[\] = \{(.*?)\}', src, re.S)}
MOONS = ['moonfull', 'moonwang', 'moon3q', 'moonwanc', 'moonnew', 'moonwaxc', 'moon1q', 'moonwaxg']
def light(p): return (p >> 16 & 255) + (p >> 8 & 255) + (p & 255)

def screen(path):
    """what the Motif main window shows now, from the shim's log, named as mainmodel_test does"""
    val, pm, turn = {}, {}, 0
    for l in open(path, encoding='latin-1'):
        f = l.rstrip('\n').split('\t')
        if f[0] == '!pixmap':
            if f[5] in BITS and f[2] == '13':
                pm[f[1]] = BITS[f[5]]
                if light(int(f[3])) > light(int(f[4])): turn = 4    # light on dark: half a phase on
        elif len(f) == 3: val[f[0], f[1]] = f[2]
    out = {}
    for (w, r), v in val.items():
        if r == 'label' and (w in ('MainRC/Status', 'MainRC/MainUpdate', 'CalForm/Calendar', 'MB/MonthCB',
                                   'MB/YearCB') or w.startswith(('CalRC/XX', 'YearPD/')) or
                             w.startswith('MF/') and w[3:] in NAMES): out[w] = v
        if r == 'labelPixmap' and w in ('MF/DST', 'MF/SunUp', 'MF/MoonUp'):
            n = pm.get(v, '?' + v)
            out[w] = 'moon%d' % ((MOONS.index(n) + turn) % 8) if n in MOONS else n
    fg = [val.get(('CalRC/CD#%d' % i, 'foreground')) for i in range(42)]
    bg = [val.get(('CalRC/CD#%d' % i, 'background')) for i in range(42)]
    mbg = max(set(bg), key=bg.count)
    cur = [f for f, b in zip(fg, bg) if b == mbg]
    mfg = max(set(cur), key=cur.count)
    for i in range(42):
        w = 'CalRC/CD#%d' % i
        out[w] = '%s %s %s' % (val.get((w, 'label')), val.get((w, 'userData')),
                               'today' if bg[i] != mbg else 'month' if fg[i] == mfg else 'other')
    return out
NAMES = list(FIELD) + ['MagDec', 'DawnT', 'DuskT', 'NightLen', 'LSTMN']

tmp = tempfile.mkdtemp(prefix='mainwin_oracle_')
r = subprocess.run(['cc', '-shared', '-fPIC', '-O2', '-w', '-o', tmp + '/shim.so', TOP + '/tests/mainwin_shim.c', '-ldl'],
                   capture_output=True, text=True)
if r.returncode: print(r.stderr); print('MAINWIN_ORACLE RESULT: SKIP (no Xt headers?)'); sys.exit(0)
env = dict(os.environ); env.pop('WAYLAND_DISPLAY', None)
rfd, wfd = os.pipe()
xvfb = subprocess.Popen(['Xvfb', '-displayfd', str(wfd), '-screen', '0', '1400x1000x24', '-nolisten', 'tcp'],
                        pass_fds=[wfd], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
os.close(wfd); env['DISPLAY'] = ':' + os.read(rfd, 16).decode().strip()
def xdo(*a): return subprocess.run(('xdotool',) + a, env=env, capture_output=True, text=True).stdout
def click(x, y): xdo('mousemove', str(x), str(y)); time.sleep(.1); xdo('click', '1')
def find(title, t=30, gone=False):
    end = time.time() + t
    while time.time() < end:
        ids = xdo('search', '--onlyvisible', '--name', title).split()
        if bool(ids) != gone: return ids[-1] if ids else True
        time.sleep(.1)
    return None
def lines(log, blink=False):
    return sum(1 for l in open(log, encoding='latin-1') if l.startswith('MainRC/NewCir\t') == blink)
def settle(log):
    """until nothing but the blinking has changed for a while"""
    n, since = lines(log), time.time()
    while time.time() - since < .7:
        time.sleep(.1); m = lines(log)
        if m != n: n, since = m, time.time()

def prompt(log, name, text):
    """open the field's prompt; type text and Return, or (None) press its middle Apply button"""
    x, y = FIELD[name]
    if x == 125 and y < 250 and not screen(log)['MF/SiteNm'].strip(): y -= 12   # an empty site name's button is thin
    click(x, y); d = find('Main menu Prompt', 10)
    if not d: raise RuntimeError('no prompt for ' + name)
    xdo('windowmove', d, '400', '0'); time.sleep(.4)
    g = dict(l.split('=') for l in xdo('getwindowgeometry', '--shell', d).split() if '=' in l)
    w, h = int(g['WIDTH']), int(g['HEIGHT'])
    if callable(text): text(w, h)
    elif text is None: click(400 + w // 2, h - 26)
    else:
        # the text field is above the separator and the buttons
        click(400 + w // 2, h - 71); time.sleep(.2); xdo('key', 'End')
        xdo('key', '--delay', '2', *(['BackSpace'] * 40 + ['Delete'] * 40)); xdo('type', '--delay', '5', '--', text); xdo('key', 'Return')
    if not find('Main menu Prompt', 5, gone=True): raise RuntimeError('the prompt for %s stays' % name)

def clear():
    """press OK in an alert (xe_msg): it covers the fields"""
    for i in xdo('search', '--onlyvisible', '--name', 'Alert').split():
        xdo('windowmove', i, '700', '500'); time.sleep(.3)
        g = dict(l.split('=') for l in xdo('getwindowgeometry', '--shell', i).split() if '=' in l)
        click(700 + int(g['WIDTH']) // 2, 500 + int(g['HEIGHT']) - 16); time.sleep(.5)

def act(log, step):
    clear()
    f = step.split(None, 2)
    if f[0] in BUTTON: click(*BUTTON[f[0]])
    elif f[0] == 'cut': click(CUT_X[int(f[1])], 264)
    elif f[0] == 'day': click(DAY_X[int(f[1]) % 7], DAY_Y[int(f[1]) // 7])
    elif f[0] == 'prompt': prompt(log, f[1], f[2])
    elif f[0] == 'apply': prompt(log, f[1], None)
    elif f[0] == 'stepopt':
        i = int(f[1]); prompt(log, 'StepSz', lambda w, h: click(400 + 45 + 100 * (i // 5), 19 + 37 * (i % 5) // 2))

nbad = ncmp = 0
try:
    for name, res, epoch, steps in CASES:
        if opt.only and opt.only not in name: continue
        home = tempfile.mkdtemp(dir=tmp); os.makedirs(home + '/.xephem'); log = home + '/field.log'
        rf = home + '/.xephem/XEphem'
        open(rf, 'w').write('XEphem.ShareDir: %s\n%s' % (opt.share, res))
        open(home + '/.xephem/nosplash', 'w').close()
        e = dict(env, HOME=home, TZ='UTC', LD_PRELOAD=tmp + '/shim.so', VIEW_SHOTS_EPOCH=str(epoch), FIELDLOG=log)
        p = subprocess.Popen([opt.bin], env=e, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=tmp)
        shots, err = [], ''
        def snap():
            settle(log); n = lines(log, True); time.sleep(.6)
            s = screen(log); s['NewCir'] = 'blinking' if lines(log, True) > n else 'off'; shots.append(s)
        try:
            w = find('^XEphem .*$')
            if not w: raise RuntimeError('did not start')
            xdo('windowmove', w, '0', '0'); time.sleep(1); snap()
            for s in steps: act(log, s); snap()
        except RuntimeError as x: err = str(x)
        p.kill(); p.wait()
        script = home + '/script'
        with open(script, 'w') as f:
            f.write('snap\n')
            # 'rt' goes on ticking (every 10 s); any other run is waited for
            for i, s in enumerate(steps): f.write('%s\n%ssnap\n' % (s, '' if s == 'rt' else 'idle\n'))
        r = subprocess.run([opt.model, rf, script], env=e, capture_output=True, encoding='latin-1', cwd=tmp)
        mine = []
        for l in r.stdout.split('\n'):
            if l.startswith('== snap'): mine.append({})
            elif mine and '\t' in l and not l.startswith(('apply ', 'label ')):
                k, v = l.split('\t', 1); mine[-1][k] = v
        bad = 0
        if err or len(mine) != len(steps) + 1: print('  %s: %s (%d of %d) %s' % (name, err, len(shots), len(mine), r.stderr)); bad += 1
        for i, (a, b) in enumerate(zip(shots, mine)):
            for k in sorted(set(a) | set(b)):
                ncmp += 1
                if a.get(k) != b.get(k):
                    bad += 1
                    if bad <= 25: print('  %s, after "%s": %s Motif %r, Windows %r' % (name, steps[i-1] if i else 'start', k, a.get(k), b.get(k)))
            if opt.keep:
                print('  %s, after "%s":' % (name, steps[i-1] if i else 'start'),
                      ' '.join('%s=%s' % (k[3:], a[k].strip()) for k in sorted(a) if k.startswith('MF/')), a['MainRC/Status'], a['NewCir'])
        print('%-10s %2d steps, %s' % (name, len(steps), 'same' if not bad else '%d differences' % bad)); nbad += bad
finally:
    xvfb.kill(); xvfb.wait()
    if not opt.keep: shutil.rmtree(tmp, ignore_errors=True)
print('%d values compared' % ncmp)
print('MAINWIN_ORACLE RESULT: %s' % ('PASS' if ncmp and not nbad else 'FAIL'))
sys.exit(1 if nbad or not ncmp else 0)
