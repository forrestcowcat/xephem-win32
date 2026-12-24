#!/usr/bin/env python3
#
# C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
#
"""Screenshots of xephem's views at a fixed moment, to check a split window pixel by pixel.
requested by Forrest Cowcat (each split window ships with pixel-identical screenshots).

  python3 tests/view_shots.py --bin OLD/build/xephem --out shots_old
  python3 tests/view_shots.py --bin NEW/build/xephem --out shots_new
  python3 tests/view_shots.py --compare shots_old shots_new      (exit 0 = all identical)

The moon views are also printed to PostScript (Control, Print..., Save to file), compared byte for
byte: the planet views draw with the XPS calls, which write the PostScript as they draw (14).

The clock is frozen with a tiny LD_PRELOAD shim over time() (XEphem takes "now" from it; Xt's
timers use gettimeofday and keep running), TZ=UTC, a fresh HOME, Xvfb 1400x1000x24.
Needs: Xvfb xdotool x11-utils imagemagick, and cc for the shim.
"""
import argparse, os, re, shutil, subprocess, sys, tempfile, time

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap.add_argument('--bin', default=TOP + '/build/xephem')
ap.add_argument('--out', default=TOP + '/view_shots_out')
ap.add_argument('--share', default=TOP + '/GUI/xephem')
ap.add_argument('--epoch', type=int, default=1797631200, help='the frozen time() (default 2026-12-19 22:00 UTC)')
ap.add_argument('--only', default='')
ap.add_argument('--compare', nargs=2, metavar=('DIR_A', 'DIR_B'))
opt = ap.parse_args()

if opt.compare:
    a, b = opt.compare; bad = 0
    names = sorted(n for n in os.listdir(a) if n.endswith('.png'))
    if not names: sys.exit('no screenshots in ' + a)
    for n in names:
        if not os.path.exists(os.path.join(b, n)): print('%-28s missing in %s' % (n, b)); bad += 1; continue
        r = subprocess.run(['compare', '-metric', 'AE', os.path.join(a, n), os.path.join(b, n), 'null:'],
                           capture_output=True, text=True)
        d = r.stderr.strip().split()[0] if r.stderr.strip() else '?'
        print('%-28s %s pixels differ' % (n, d))
        if d != '0': bad += 1
    for n in sorted(n for n in os.listdir(a) if n.endswith(('.ps', '.res', '.bak'))):
        pb = os.path.join(b, n)
        same = os.path.exists(pb) and open(os.path.join(a, n), 'rb').read() == open(pb, 'rb').read()
        print('%-28s %s' % (n, 'same' if same else 'DIFFERENT' if os.path.exists(pb) else 'missing in ' + b))
        if not same: bad += 1
    print('VIEW_SHOTS COMPARE: %s' % ('PASS' if bad == 0 else 'FAIL (%d)' % bad))
    sys.exit(1 if bad else 0)

VIEWS = [('MarsViewUp', 'xephem Mars view'), ('MarsMoons', 'xephem Mars moon view'),
         ('JupViewUp', 'xephem Jupiter view'), ('SatViewUp', 'xephem Saturn view'),
         ('UranusViewUp', 'xephem Uranus view'), ('MoonViewUp', 'xephem Moon view'),
         ('EarthViewUp', 'xephem Earth view'), ('SkyViewUp', 'xephem Sky View'),
         ('SolSysViewUp', 'xephem Solar System view'), ('DataViewUp', 'xephem Data Table'),
         ('NaaGViewUp', 'xephem Night at a Glance'), ('SunViewUp', 'xephem Sun')]   # the last two: 63
# the moon views: resource prefix, and the titles of their "More info..." and "Top view" windows
MOONS = {'MarsMoons': ('MarsMoons', 'xephem Mars Moon info', 'xephem Mars Moons top view'),
         'JupViewUp': ('Jupiter', 'xephem Jupiter info', 'xephem Jupiter top view'),
         'SatViewUp': ('Saturn', 'xephem Saturn info', 'xephem Saturn top view'),
         'UranusViewUp': ('Uranus', 'xephem Uranus info', 'xephem Uranus top view')}
# the Mars view (15): its "_alt" turns the grid off, flips, labels four kinds of features and blurs
# by 2" of seeing; both are printed too
MARS_ALT = ''.join('XEphem*Mars*%s\n' % r for r in ('Grid.set: False', 'FlipLR.set: True', 'FlipTB.set: True',
            'Seeing.value: 20')) + \
           ''.join('XEphem*MarsFeatures*%s.set: True\n' % t for t in ('Albedo', 'Crater', 'Mons', 'Landing'))
# "_alt": the other branches of the drawing code -- largest scale, both flips, sky background
# with field objects, bright moons, a bigger window
def alt_res(prefix):
    return ''.join('XEphem*%s*%s\n' % (prefix, r) for r in ('Scale.value: 100', 'FlipLR.set: True',
            'FlipTB.set: True', 'SkyBkg.set: True', 'BrightMoons.set: True')) + \
           'XEphem*%s.width: 600\nXEphem*%s.height: 600\n' % (prefix, prefix)
# the Solar System view (18): "_alt" draws made-up minor planets and comets (tests/solsys_test.edb,
# more than two batches of 50) with legs, a tilted and turned eye, trails (Control, Create Trails...,
# Ok) and the stereo window (Control, Stereo pair); "_alt2" the same objects as dots without legs or
# names, seen from below the ecliptic.  Both are printed too.
SS_DB = 'XEphem.DBinitialFiles: Messier.edb SKY2k65.edb solsys_test.edb\n'
SS_ALT = {'_alt': SS_DB + ''.join('XEphem*SolarSystem*%s\n' % r for r in ('DBToo.set: True',
              'HLatScale.value: 30', 'HLongScale.value: 45', 'DistScale.value: 40')),
          '_alt2': SS_DB + ''.join('XEphem*SolarSystem*%s\n' % r for r in ('DBToo.set: True',
              'Legs.set: False', 'Labels.set: False', 'HLatScale.value: -40', 'DistScale.value: 70'))}
# the Data Table (19): "_alt".."_alt4" use the objects of tests/datatable_test.fav (stars, a galaxy,
# comets, satellites) and show every column, half in each: "_alt"/"_alt2" in Hi precision, metric,
# local time, topocentric, rise/set to the center over a 2.5 degree horizon (_alt) or to the limb
# with separation from the Sun (_alt2); "_alt3"/"_alt4" in Low precision, English units, UTC,
# geocentric, separation from the Moon, pressure and temperature given in English units.
DT_COLS = (('Cns RA HA GHA Dec Az Alt Zenith PA JD HJD Air VMag PMRA PMDec Size Phase Elong Spect HeLat').split(),
           ('HeLong GLat GLong EcLat EcLong EaDst EaLght SnDst SnLght Uranom Uran2k MillSA RisTm RisAz TrnTm '
            'TrnAlt TrnAz SetTm SetAz HrsUp Sep').split())
def dt_res(half, low, limb, extra=''):
    on = DT_COLS[half]
    r = ''.join('XEphem*DataSetup*%s.set: %s\n' % (c, c in on) for c in DT_COLS[0] + DT_COLS[1])
    r += 'XEphem*DataSetup*Limb.set: %s\n' % limb
    if low:
        r += ('XEphem*Precision.Hi.set: False\nXEphem*Units.English.set: True\nXEphem*TZone.Local.set: False\n'
              'XEphem*Equatorial.Topocentric.set: False\nXEphem*DataSetup*SepPartner.labelString: Moon\n'
              # the main window reads these in the units of the preference (BUGFIXES 24)
              'XEphem.Pressure: 29.83 in\nXEphem.Temp: 50.0 F\n')
    return r + extra
DT_ALT = {'_alt': dt_res(0, False, False, 'XEphem*DataSetup*Horizon.value: 2.5\n'), '_alt2': dt_res(1, False, True),
          '_alt3': dt_res(0, True, True), '_alt4': dt_res(1, True, True)}
# the Plot tool (20): no resource opens it, so Tools > Plot values..., then "Show plot file" lists
# auxil/analemma.plt and tests/plot_test1..4.plt (copied into HOME/.xephem) at these heights; each
# graph is printed too.  "_alt": three functions, both flips, no grid, 500x400, and a second shot with
# the pointer's coordinates; "_alt2"/"_alt3": Julian dates on x as dates (months, days; flipped);
# "_alt4": years as dates, a small window.
PLOT_DA = 'XEphem*PlotDisplay*%s\n'
PLOTS = {'': ('analemma.plt', 19, ''),
         '_alt': ('plot_test1.plt', 35, ''.join(PLOT_DA % r for r in ('FlipX.set: True', 'FlipY.set: True',
                  'Grid.set: False')) + 'XEphem*PlotMap.width: 500\nXEphem*PlotMap.height: 400\n'),
         '_alt2': ('plot_test2.plt', 51, PLOT_DA % 'XJDAsDate.set: True'),
         '_alt3': ('plot_test3.plt', 67, PLOT_DA % 'XJDAsDate.set: True' + PLOT_DA % 'FlipX.set: True'),
         '_alt4': ('plot_test4.plt', 83, PLOT_DA % 'XYrAsDate.set: True' +
                   'XEphem*PlotMap.width: 260\nXEphem*PlotMap.height: 300\n')}
# the main window (21): "_alt" Sydney in English units, UTC, Low precision, Y/M/D dates, apparent
# of date, 6 degree twilight, steps to dawn ("_alt_step": after pressing Update once); "_alt2" McMurdo
# (midnight sun: "_alt2_step" finds no sunset within two days and says so in the System log).
MAIN_SITE = 'XEphem.Sitename:\nXEphem.Lat: %s\nXEphem.Long: %s\nXEphem.TZone: %s\nXEphem.TZName: %s\n'
MAIN_ALT = {'_alt': MAIN_SITE % ('-33:52:00', '-151:12:00', '-11', 'AEDT') +
                    'XEphem.StepSize: Dawn\nXEphem.TwilightDip: 6\nXEphem.Equinox: EOD\nXEphem.DeltaT: 70.5\n'
                    'XEphem*Precision.Hi.set: False\nXEphem*Units.English.set: True\nXEphem*TZone.Local.set: False\n'
                    'XEphem*DateFormat.M/D/Y.set: False\nXEphem*DateFormat.Y/M/D.set: True\n'
                    'XEphem.Pressure: 29.83 in\nXEphem.Temp: 14.0 F\nXEphem.Elevation: 30\n',
            '_alt2': MAIN_SITE % ('-77:51:00', '-166:40:00', '-13', 'NZDT') +
                    'XEphem.StepSize: Sun set\nXEphem.Elevation: 24\nXEphem.Temp: -5\n',
            # (43) Preferences > Use Cowcat Blue kept from an earlier run: the dark blue chrome
            '_blue': 'XEphem.CowcatBlue: True\n'}
# the Moon view (23): "_alt" full size (Scale 6X, the image as read), both flips, grid, sky
# background and {pen}umbra; "_alt2" the smallest (Scale 1X), grid, no labels; "_alt3" Scale 2X
# flipped top to bottom only.  Each is printed too.
MOON_RES = 'XEphem*Moon*%s\n'
MOON_SCALE = lambda x: ''.join(MOON_RES % ('Scale%dX.set: %s' % (i, 'True' if i == x else 'False'))
                               for i in (1, 2, 3, 6))
MOON_ALT = {'_alt': MOON_SCALE(6) + ''.join(MOON_RES % r for r in ('FlipLR.set: True', 'FlipTB.set: True',
                'Grid.set: True', 'SkyBkg.set: True', 'Umbra.set: True')),
            '_alt2': MOON_SCALE(1) + ''.join(MOON_RES % r for r in ('Grid.set: True', 'Labels.set: False')),
            '_alt3': MOON_SCALE(2) + MOON_RES % 'FlipTB.set: True'}
# (24) "_eclipse": as "_alt" but at the total lunar eclipse of 2025-03-14 06:58 UTC, so the umbra
# (solid) and penumbra (dashed) circles are drawn
MOON_ALT['_eclipse'] = MOON_ALT['_alt']
EPOCH = {('MoonViewUp', '_eclipse'): 1741935480, ('SkyViewUp', '_eclipse'): 1741935480,
         ('SkyViewUp', '_eyep'): 1797681600, ('SkyViewUp', '_trail'): 1741935480}
# (29) the Save window (Preferences, Save...): the old resource file below is in HOME; Main -- Basics
# opened, five of its resources tagged, Save now.  The file it writes (and its .bak) is kept as
# SaveWindow*.res / .bak, with the out and share paths replaced, and compared byte for byte.
# "_fix" ends the old file without a final newline: XEphem up to 28 dropped that last line
# (BUGFIXES 27), so it is expected to differ from 28.
SAVE_OLD = ('! old settings, kept\n\nXEphem.Lat:  10\nOther.Class.x: 1\n  XEphem.Long: 99\n'
            'XEphem.Comment: first \\\n   second\nXEphem.Esc: one\\ntwo\\tthree\nXEphem.Lat: 11\n'
            'XEphem.Unknown: kept as it is\n')
SAVE_ALT = {'': SAVE_OLD, '_fix': SAVE_OLD + 'XEphem.LastLine: no newline'}
# (31) the Sky View: "_alt" RA/Dec cylindrical, flipped left/right, grid with labels, equator,
# constellation boundaries, names and abbreviations, 90 degrees; "_alt2" Alt/Az with an Alt/Az grid,
# horizon map, objects below it clipped, flipped top/bottom, symbols, 30 degrees; "_alt3" RA/Dec
# spherical, 5 degrees, no field stars (no catalogs here).  Each is printed too.
SKY_RES = 'XEphem*SkyOps*%s\n'
SKY_ALT = {'_alt': ''.join(SKY_RES % r for r in ('AltAzMode.set: False', 'CylProj.set: True', 'FlipLR.set: True',
                   'Grid*Grid.set: True', 'Grid*Labels.set: True', 'Equator.set: True', 'CnsBoundaries.set: True',
                   'CnsNames.set: True', 'CnsAbbr.set: True')) + 'XEphem*SkyView*FOVScale.value: 1080\n' +
                   'XEphem*SkyView*AltDecScale.value: 540\n',
           '_alt2': ''.join(SKY_RES % r for r in ('AltAzMode.set: True', 'Grid*Grid.set: True', 'Grid*AltAz.set: True',
                    'HznMap.set: True', 'ClipObjects.set: True', 'FlipTB.set: True', 'JustDots.set: False')) +
                    'XEphem*SkyView*FOVScale.value: 360\n',
           '_alt3': ''.join(SKY_RES % r for r in ('AltAzMode.set: False', 'FieldStars.set: False', 'JustDots.set: False',
                    'Grid*Grid.set: True')) + 'XEphem*SkyView*FOVScale.value: 60\n',
           # (32) the Moon in the lunar eclipse of 2025-03-14 (umbra, penumbra, anti-solar point), 10 degrees
           '_eclipse': ''.join(SKY_RES % r for r in ('AltAzMode.set: False', 'FieldStars.set: False', 'Equator.set: True')) +
                       'XEphem*SkyView*FOVScale.value: 120\nXEphem*SkyView*AzRAScale.value: 2088\n'
                       'XEphem*SkyView*AltDecScale.value: 36\n',
           # (33) eyepieces: tests/sky_test.epp as HOME/.xephem/eyepieces.epp, which the Eyepiece Setup
           # dialog (Control, Eyepieces...) loads when it opens: round solid, round outline,
           # rectangular solid and outline; with an Alt/Az grid with labels on the RA/Dec cylindrical
           # view and the horizon map filled, 90 degrees, 14 hours later (the horizon crosses the view)
           '_eyep': ''.join(SKY_RES % r for r in ('AltAzMode.set: False', 'CylProj.set: True', 'FieldStars.set: False',
                    'Eyepieces.set: True', 'Grid*Grid.set: True', 'Grid*AltAz.set: True', 'Grid*Labels.set: True',
                    'HznMap.set: True', 'ClipObjects.set: True')) +
                    'XEphem*SkyView*FOVScale.value: 1080\nXEphem*SkyView*AzRAScale.value: 2088\n'
                    'XEphem*SkyView*AltDecScale.value: 36\n',
           # (39) a trail: the Moon of "_eclipse" at 60 degrees; right click on it, Create Trail...,
           # 1 Hour, Ok (the dialog's other defaults: 10 ticks after, First+Last labeled, as Date)
           '_trail': ''.join(SKY_RES % r for r in ('AltAzMode.set: False', 'FieldStars.set: False', 'Equator.set: True')) +
                     'XEphem*SkyView*FOVScale.value: 720\nXEphem*SkyView*AzRAScale.value: 2088\n'
                     'XEphem*SkyView*AltDecScale.value: 36\n',
           # (41) a FITS image: fits/horsehead.fts copied into HOME/.xephem, Images, Load and save...,
           # double click it; Images, Analysis tools..., then Duller 4 times and Brighter (the
           # histogram, contrast steps, gamma scale and colormap of data/imtools.cpp).  The tools
           # window is grabbed too (_tools)
           '_fits': '',
           # (43) Cowcat Blue: the Sky View's chrome dark blue, the sky as always
           '_blue': 'XEphem.CowcatBlue: True\n'}
SAVE_TAGS = (210, 242, 258, 274, 306, 338)	# Elevation, Lat, Long, Pressure, TZName, Temp (Main -- Basics opened)
# the Earth view (25): the default is the spherical image; "_alt" cylindrical graphic with sites;
# "_alt2" cylindrical image, no grid; "_alt3" spherical graphic zoomed in, sites, no night
# lights.  Each is printed too.  (The weather map needs the network.)
EARTH_RES = 'XEphem*Earth*%s\n'
EARTH_PROJ = lambda x: ''.join(EARTH_RES % ('%s.set: %s' % (p, 'True' if p == x else 'False'))
                               for p in ('cylGraphic', 'cylImage', 'sphGraphic', 'sphImage', 'wxmap'))
EARTH_ALT = {'_alt': EARTH_PROJ('cylGraphic') + EARTH_RES % 'sites.set: True',
             '_alt2': EARTH_PROJ('cylImage') + EARTH_RES % 'grid.set: False',
             '_alt3': EARTH_PROJ('sphGraphic') + ''.join(EARTH_RES % r for r in ('ZoomScale.value: 85',
                      'sites.set: True', 'nightlights.set: False'))}
# (28) "_objs": tests/earth_test.fav (Sun, Moon and a made-up ISS) as favorites; Control, Objects...;
# Show for the ISS and the Sun (Label, Foot print and Orbit are on by default), then the ISS's Trail
# (the trail dialog's defaults, Ok): cylindrical graphic.  "_objs2": the same on the spherical graphic,
# zoomed out so the orbit goes behind the Earth.  Both are printed.
EARTH_OBJS = {'_objs': EARTH_PROJ('cylGraphic'),
              '_objs2': EARTH_PROJ('sphGraphic') + EARTH_RES % 'ZoomScale.value: 45'}
EARTH_ALT.update(EARTH_OBJS)
# (67) "_wx": the weather map: tests/wx_test.gif (made up), which the program reads as /tmp/latest_cmoll.gif
EARTH_ALT['_wx'] = EARTH_PROJ('wxmap')
def wx_file():
    if not os.path.exists('/tmp/latest_cmoll.gif'):
        shutil.copy(os.path.join(TOP, 'tests', 'wx_test.gif'), '/tmp/latest_cmoll.gif')
        import atexit; atexit.register(os.remove, '/tmp/latest_cmoll.gif')
# (68) "_ano": the user annotation: tests/annot_test.ano as HOME/.xephem/annotation.ano, which the
# program reads when Control, User annotation... opens its window; that entry's place in the menu:
ANO = {'JupViewUp': 43, 'MarsViewUp': 43, 'MoonViewUp': 43, 'EarthViewUp': 59, 'SolSysViewUp': 59, 'SkyViewUp': 171}
# the Mars moons view has no resource of its own: it is opened from the Mars view's View menu
# (View, then "Moon view...")

# {end of settings}: tests/view_w_compare.py reads the file down to here
need = [p for p in ('Xvfb', 'xdotool', 'xwininfo', 'import', 'cc') if not shutil.which(p)]
if need: sys.exit('missing: ' + ', '.join(need))
opt.bin = os.path.abspath(opt.bin); os.makedirs(opt.out, exist_ok=True)

tmp = tempfile.mkdtemp(prefix='view_shots_')
open(tmp + '/shim.c', 'w').write('''#include <time.h>
#include <stdlib.h>
time_t time(time_t *t) { static time_t v = -1; if (v < 0) v = (time_t)atoll(getenv("VIEW_SHOTS_EPOCH")); if (t) *t = v; return v; }
''')
subprocess.run(['cc', '-shared', '-fPIC', '-O2', '-o', tmp + '/shim.so', tmp + '/shim.c'], check=True)

env = dict(os.environ); env.pop('WAYLAND_DISPLAY', None)
r, w = os.pipe()
xvfb = subprocess.Popen(['Xvfb', '-displayfd', str(w), '-screen', '0', '1400x1000x24', '-nolisten', 'tcp'],
                        pass_fds=[w], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
os.close(w); num = os.read(r, 16).decode().strip(); env['DISPLAY'] = ':' + num
def sh(*a): return subprocess.run(a, env=env, capture_output=True, text=True).stdout

def find(title, t=30):
    end = time.time() + t
    while time.time() < end:
        ids = sh('xdotool', 'search', '--onlyvisible', '--name', '^' + title + '$').split()
        if ids: return ids[-1]
        time.sleep(.3)
    return None

MOON_Y = 380   # moon views sit this far down: their top view keeps itself just above them
def menu_pick(y, title):
    """View menu (all moon views have it at the same place), entry at y; return the new window"""
    sh('xdotool', 'mousemove', '67', str(MOON_Y + 10), 'click', '1'); time.sleep(1)
    sh('xdotool', 'mousemove', '95', str(MOON_Y + y), 'click', '1')
    return find(title, 15)

def print_ps(name, y0=MOON_Y, item=27):
    """Control, Print... (item: its y in the Control menu), Save to file (the file name is a resource), Ok"""
    out = os.path.join(opt.out, name + '.ps')
    if os.path.exists(out): os.remove(out)
    sh('xdotool', 'mousemove', '20', str(y0 + 10), 'click', '1'); time.sleep(1)
    sh('xdotool', 'mousemove', '30', str(y0 + item), 'click', '1')
    pw = find('xephem .* Print', 15)
    if not pw: print('%-22s print dialog did not open' % name); return
    sh('xdotool', 'windowmove', pw, '700', '0'); time.sleep(1)
    sh('xdotool', 'mousemove', '718', '118', 'click', '1'); time.sleep(.5)
    sh('xdotool', 'mousemove', '744', '165', 'click', '1')
    end = time.time() + 20
    while time.time() < end and not (os.path.exists(out) and 'Generated' in open(out, errors='replace').read()):
        time.sleep(.5)
    time.sleep(1)
    print('%-22s %s' % (name, out if os.path.exists(out) else 'NOT WRITTEN'))

def grab(wid, name):
    sh('xdotool', 'mousemove', '1399', '999'); time.sleep(3)
    subprocess.run(['import', '-window', wid, os.path.join(opt.out, name + '.png')], env=env)
    print('%-22s %s' % (name, os.path.join(opt.out, name + '.png')))

ok = 0
RUNS = [(res, title, '') for res, title in VIEWS] + [(res, title, '_alt') for res, title in VIEWS
                                                     if res in MOONS or res == 'MarsViewUp'] + \
       [('SolSysViewUp', 'xephem Solar System view', v) for v in ('_alt', '_alt2')] + \
       [('DataViewUp', 'xephem Data Table', v) for v in sorted(DT_ALT)] + \
       [('PlotViewUp', 'xephem Plot of .*', v) for v in sorted(PLOTS)] + \
       [('MainWindow', 'XEphem .*', v) for v in ('', '_alt', '_alt2', '_blue')] + \
       [('MoonViewUp', 'xephem Moon view', v) for v in sorted(MOON_ALT)] + \
       [('EarthViewUp', 'xephem Earth view', v) for v in sorted(EARTH_ALT)] + \
       [('SaveWindow', 'xephem Save', v) for v in sorted(SAVE_ALT)] + \
       [('SkyViewUp', 'xephem Sky View', v) for v in sorted(SKY_ALT)] + \
       [(res, title, '_ano') for res, title in VIEWS if res in ANO]
try:
    for res, title, variant in RUNS:
        if opt.only and opt.only not in res + variant: continue
        home = tempfile.mkdtemp(dir=tmp); os.makedirs(home + '/.xephem')
        up = 'MarsViewUp' if res == 'MarsMoons' else res
        extra = ('' if variant == '_ano' else SS_ALT[variant] if res == 'SolSysViewUp' else DT_ALT[variant] if res == 'DataViewUp'
                 else PLOTS[variant][2] if res == 'PlotViewUp'
                 else MAIN_ALT[variant] if res == 'MainWindow'
                 else MOON_ALT[variant] if res == 'MoonViewUp'
                 else EARTH_ALT[variant] if res == 'EarthViewUp'
                 else '' if res == 'SaveWindow'
                 else SKY_ALT[variant] if res == 'SkyViewUp'
                 else MARS_ALT if res == 'MarsViewUp' else alt_res(MOONS[res][0])) if variant else ''
        if res == 'SolSysViewUp' and variant and variant != '_ano':
            shutil.copy(os.path.join(TOP, 'tests', 'solsys_test.edb'), home + '/.xephem/')
        if res == 'PlotViewUp':
            for t in range(1, 5):
                shutil.copy(os.path.join(TOP, 'tests', 'plot_test%d.plt' % t), home + '/.xephem/')
        if variant == '_wx': wx_file()
        if variant == '_ano': shutil.copy(os.path.join(TOP, 'tests', 'annot_test.ano'), home + '/.xephem/annotation.ano')
        if res == 'EarthViewUp' and variant in EARTH_OBJS:
            shutil.copy(os.path.join(TOP, 'tests', 'earth_test.fav'), home + '/.xephem/favorites.fav')
        if res == 'SkyViewUp' and variant == '_eyep':
            shutil.copy(os.path.join(TOP, 'tests', 'sky_test.epp'), home + '/.xephem/eyepieces.epp')
        if res == 'SkyViewUp' and variant == '_fits':
            shutil.copy(os.path.join(opt.share, 'fits', 'horsehead.fts'), home + '/.xephem/')
        if res == 'DataViewUp' and variant:
            shutil.copy(os.path.join(TOP, 'tests', 'datatable_test.fav'), home + '/.xephem/favorites.fav')
        ps = os.path.join(opt.out, res + variant + '.ps')
        open(home + '/.xephem/XEphem', 'w').write(('XEphem.ShareDir: %s\nXEphem.%s: 1\n%sXEphem*Print*Filename.value: %s\n'
                                                  % (opt.share, up, extra, ps)) if res != 'SaveWindow' else
                                                  'XEphem.ShareDir: %s\n%s' % (opt.share, SAVE_ALT[variant]))
        open(home + '/.xephem/nosplash', 'w').close()
        e = dict(env, HOME=home, TZ='UTC', LD_PRELOAD=tmp + '/shim.so', VIEW_SHOTS_EPOCH=str(EPOCH.get((res, variant), opt.epoch)),
                 QT_QPA_PLATFORM='xcb')
        log = open(os.path.join(opt.out, res + variant + '.log'), 'w')
        p = subprocess.Popen([opt.bin], env=e, stdout=log, stderr=log, cwd=tmp)
        if res == 'MarsMoons':
            mw = find('xephem Mars view')
            if mw:
                # no window manager, so no keyboard focus: click View in its menu bar, then "Moon view..."
                sh('xdotool', 'windowmove', mw, '0', '0'); time.sleep(1)
                sh('xdotool', 'mousemove', '67', '10', 'click', '1'); time.sleep(1)
                sh('xdotool', 'mousemove', '95', '127', 'click', '1')
        if res == 'PlotViewUp':
            # main window: Tools, Plot values...; Plot Control: Show plot file, the file
            mw = find('XEphem .*')
            if mw:
                sh('xdotool', 'windowmove', mw, '0', '0'); time.sleep(1)
                sh('xdotool', 'mousemove', '80', '9', 'click', '1'); time.sleep(1.5)
                sh('xdotool', 'mousemove', '110', '26', 'click', '1')
                pc = find('xephem Plot Control', 15)
                if pc:
                    sh('xdotool', 'windowmove', pc, '400', '0'); time.sleep(1)
                    sh('xdotool', 'mousemove', '590', '19', 'click', '1'); time.sleep(1.5)
                    sh('xdotool', 'mousemove', '570', str(PLOTS[variant][1]), 'click', '1')
        if res == 'SaveWindow':
            # main window: Preferences, Save...
            mw = find('XEphem .*')
            if mw:
                sh('xdotool', 'windowmove', mw, '0', '0'); time.sleep(1)
                sh('xdotool', 'mousemove', '165', '9', 'click', '1'); time.sleep(1.5)
                sh('xdotool', 'mousemove', '160', '220', 'click', '1')
        wid = find(title)
        if not wid: print('%-22s did not open' % (res + variant)); p.kill(); p.wait(); continue
        if res == 'SaveWindow':
            sh('xdotool', 'windowmove', wid, '500', '0'); time.sleep(1.5)
            sh('xdotool', 'mousemove', '546', '194', 'click', '1'); time.sleep(2.5)
            for y in SAVE_TAGS:
                sh('xdotool', 'mousemove', '586', str(y)); time.sleep(.3)
                sh('xdotool', 'click', '1'); time.sleep(1)
            grab(wid, res + variant); ok += 1
            sh('xdotool', 'mousemove', '582', '482', 'click', '1'); time.sleep(3)
            grab(wid, res + variant + '_saved'); ok += 1
            for ext in ('', '.bak'):
                f = home + '/.xephem/XEphem' + ext
                t = open(f, 'rb').read() if os.path.exists(f) else b'(none)\n'
                t = t.replace(opt.share.encode(), b'SHARE').replace(opt.out.encode(), b'OUT')
                open(os.path.join(opt.out, res + variant + (ext or '.res')), 'wb').write(t)
                print('%-22s %s' % (res + variant + (ext or '.res'), os.path.join(opt.out, res + variant + (ext or '.res'))))
            p.terminate(); p.wait(); log.close(); continue
        sh('xdotool', 'windowmove', wid, '0', str(MOON_Y if res in MOONS or res == 'PlotViewUp' else 0))
        sh('xdotool', 'windowraise', wid)
        if res == 'EarthViewUp' and variant in EARTH_OBJS:
            # Control, Objects...; the objects window at 600,600; the ISS row is at y 672
            time.sleep(1)
            sh('xdotool', 'mousemove', '25', '10', 'click', '1'); time.sleep(1)
            sh('xdotool', 'mousemove', '40', '43', 'click', '1')
            ow = find('xephem Earth objects', 15)
            if ow:
                sh('xdotool', 'windowmove', ow, '600', '600'); time.sleep(1.5)
                for x, y in ((658, 672), (658, 640)):
                    sh('xdotool', 'mousemove', str(x), str(y), 'click', '1'); time.sleep(3)
                sh('xdotool', 'mousemove', '813', '672', 'click', '1')
                tw = find('xephem Earth Trail setup', 15)
                if tw:
                    sh('xdotool', 'windowmove', tw, '700', '0'); time.sleep(1)
                    sh('xdotool', 'mousemove', '747', '397', 'click', '1'); time.sleep(4)
                else:
                    print('%-22s trail dialog did not open' % (res + variant))
                sh('xdotool', 'windowraise', wid)
            else:
                print('%-22s objects window did not open' % (res + variant))
        if variant == '_ano':
            y = MOON_Y if res in MOONS else 0
            time.sleep(1)
            sh('xdotool', 'mousemove', '20', str(y + 10), 'click', '1'); time.sleep(1.5)
            sh('xdotool', 'mousemove', '60', str(y + ANO[res]), 'click', '1')
            aw = find('xephem Annotation', 15)
            if aw: sh('xdotool', 'windowmove', aw, '1000', '700')
            else: print('%-22s annotation window did not open' % (res + variant))
            time.sleep(2); sh('xdotool', 'windowraise', wid)
        if res == 'SkyViewUp' and variant == '_eyep':
            # Control, Eyepieces...: the dialog at 620,0 and its "Read 4 eyepiece placements" alert away
            time.sleep(1)
            sh('xdotool', 'mousemove', '20', '10', 'click', '1'); time.sleep(1.5)
            sh('xdotool', 'mousemove', '50', '139', 'click', '1')
            ew = find('xephem Eyepiece Setup', 15)
            if ew:
                sh('xdotool', 'windowmove', ew, '620', '0'); time.sleep(1.5)
                aw = find('xephem Alert', 10)
                if aw: sh('xdotool', 'windowmove', aw, '700', '700'); time.sleep(1)
                sh('xdotool', 'windowraise', wid)
            else:
                print('%-22s eyepiece dialog did not open' % (res + variant))
        if res == 'SkyViewUp' and variant == '_trail':
            # the Moon is at 300,309: right click, Create Trail..., the setup dialog at 700,0, 1 Hour, Ok
            time.sleep(1)
            sh('xdotool', 'mousemove', '300', '309'); time.sleep(.3); sh('xdotool', 'click', '3'); time.sleep(1.5)
            sh('xdotool', 'mousemove', '361', '407'); time.sleep(.3); sh('xdotool', 'click', '1')
            tw = find('xephem Sky Trail setup', 15)
            if tw:
                sh('xdotool', 'windowmove', tw, '700', '0'); time.sleep(1.5)
                sh('xdotool', 'mousemove', '855', '96'); time.sleep(.3); sh('xdotool', 'click', '1'); time.sleep(.5)
                sh('xdotool', 'mousemove', '749', '398'); time.sleep(.3); sh('xdotool', 'click', '1'); time.sleep(4)
            else:
                print('%-22s trail dialog did not open' % (res + variant))
        if res == 'SkyViewUp' and variant == '_fits':
            time.sleep(1)
            sh('xdotool', 'mousemove', '72', '10'); time.sleep(.3); sh('xdotool', 'click', '1'); time.sleep(1)
            sh('xdotool', 'mousemove', '100', '27'); time.sleep(.3); sh('xdotool', 'click', '1')
            fw = find('xephem Sky FITS', 15)
            tw = None
            if fw:
                sh('xdotool', 'windowmove', fw, '650', '0'); time.sleep(1.5)
                sh('xdotool', 'mousemove', '900', '380'); time.sleep(.3)
                sh('xdotool', 'click', '--repeat', '2', '--delay', '80', '1'); time.sleep(5)
                sh('xdotool', 'mousemove', '72', '10'); time.sleep(.3); sh('xdotool', 'click', '1'); time.sleep(1)
                sh('xdotool', 'mousemove', '100', '43'); time.sleep(.3); sh('xdotool', 'click', '1')
                tw = find('xephem Sky Image Tools', 15)
            if tw:
                sh('xdotool', 'windowmove', tw, '0', '450'); time.sleep(1.5)
                for x, y in ((114, 565),) * 4 + ((174, 545),):
                    sh('xdotool', 'mousemove', str(x), str(y)); time.sleep(.3); sh('xdotool', 'click', '1'); time.sleep(1.5)
                grab(tw, res + variant + '_tools'); ok += 1
            else:
                print('%-22s FITS or image tools dialog did not open' % (res + variant))
        grab(wid, res + variant); ok += 1
        if res in MOONS:
            for y, t, tag in ((115, MOONS[res][1], '_info'), (26, MOONS[res][2], '_top')):
                w2 = menu_pick(y, t)
                if not w2: print('%-22s did not open' % (res + variant + tag)); continue
                if tag == '_info': sh('xdotool', 'windowmove', w2, '700', '0')
                time.sleep(1); grab(w2, res + variant + tag); ok += 1
            print_ps(res + variant)
        if res in ('MarsViewUp', 'MoonViewUp', 'EarthViewUp'):
            print_ps(res + variant, 0)
        if res == 'SkyViewUp' and variant:
            print_ps(res + variant, 0, 59)
        if res == 'MainWindow' and variant:
            # Update: one step (dawn / sun set)
            sh('xdotool', 'mousemove', '150', '475', 'click', '1'); time.sleep(4)
            grab(wid, res + variant + '_step'); ok += 1
        if res == 'PlotViewUp':
            if variant == '_alt':
                # the coordinates under the pointer, drawn at the top left
                sh('xdotool', 'mousemove', '200', str(MOON_Y + 220)); time.sleep(2)
                subprocess.run(['import', '-window', wid, os.path.join(opt.out, res + variant + '_coords.png')],
                               env=env)
                print('%-22s %s' % (res + variant + '_coords', os.path.join(opt.out, res + variant + '_coords.png')))
                ok += 1
            print_ps(res + variant)
        if res == 'SolSysViewUp' and variant and variant != '_ano':
            if variant == '_alt':
                # Control, Create Trails..., Ok (the trails dialog's defaults)
                sh('xdotool', 'mousemove', '25', '10', 'click', '1'); time.sleep(1.5)
                sh('xdotool', 'mousemove', '60', '74', 'click', '1')
                tw = find('xephem Solar System trails setup', 15)
                if tw:
                    sh('xdotool', 'windowmove', tw, '700', '0'); time.sleep(1)
                    sh('xdotool', 'mousemove', '749', '398', 'click', '1'); time.sleep(3)
                    grab(wid, res + variant + '_trails')
                    ok += 1
                else:
                    print('%-22s trails dialog did not open' % (res + variant))
            # Control, Stereo pair.  The stereo window keeps itself just left of the main one,
            # so the main one goes to x 400 meanwhile.
            sh('xdotool', 'windowmove', wid, '400', '0'); time.sleep(1)
            sh('xdotool', 'mousemove', '425', '10', 'click', '1'); time.sleep(1.5)
            sh('xdotool', 'mousemove', '460', '140', 'click', '1')
            sw = find('xephem Stereo Solar System', 15)
            if sw:
                time.sleep(1)
                grab(sw, res + variant + '_stereo')
                ok += 1
            else:
                print('%-22s stereo window did not open' % (res + variant))
            sh('xdotool', 'windowmove', wid, '0', '0'); time.sleep(1)
            print_ps(res + variant, 0)
        p.terminate(); p.wait()
finally:
    xvfb.terminate(); shutil.rmtree(tmp, ignore_errors=True)
print('VIEW_SHOTS: %d windows' % ok)
