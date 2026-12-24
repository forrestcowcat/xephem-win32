#!/usr/bin/env python3
"""The Windows interface's views against the Motif program's, pixel by pixel (52, requested by
Forrest Cowcat).  Takes the screenshots tests/view_shots.py wrote, finds the drawing area in each,
draws the same view at that size with view_w_shot (same resources, same clock) and compares.

usage: view_w_compare.py --tool build/view_w_shot --shots <view_shots out dir> [--only Jup] [--keep dir]
Needs ImageMagick's convert.  Exit status: 1 if a view differs or could not be drawn."""
import argparse, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap = argparse.ArgumentParser()
ap.add_argument('--tool', required=True)
ap.add_argument('--shots', required=True)
ap.add_argument('--only', default='')
ap.add_argument('--keep', default='')
ap.add_argument('--run', default='', help='how to start the tool, e.g. a wine wrapper for a Windows build')
ap.add_argument('--jobs', type=int, default=os.cpu_count())
opt = ap.parse_args()
opt.tool = os.path.abspath(opt.tool)

# the settings of the shots are view_shots.py's own: run its definitions, up to where it starts Xvfb
src = open(os.path.join(TOP, 'tests', 'view_shots.py')).read()
VS = {'__file__': os.path.join(TOP, 'tests', 'view_shots.py'), '__name__': 'view_shots'}
argv, sys.argv = sys.argv, ['view_shots.py', '--bin', opt.tool, '--out', opt.shots]
exec(compile(src[:src.index('# {end of settings}')], 'view_shots.py', 'exec'), VS)
sys.argv = argv

def read(fn):
    """[w, h, RGB bytes] of any picture"""
    d = subprocess.run(['convert', fn, '-depth', '8', 'ppm:-'], capture_output=True, check=True).stdout
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', d)
    return int(m[1]), int(m[2]), d[m.end():]

def area(img, bg):
    """the drawing area: the box around every pixel of its background colour, used nowhere else"""
    w, h, d = img
    x0, y0, x1, y1 = w, h, -1, -1
    for y in range(h):
        row = d[y*w*3:(y + 1)*w*3]
        hit = [x for x in range(w) if row[x*3:x*3 + 3] == bg]
        if hit: x0 = min(x0, hit[0]); x1 = max(x1, hit[-1]); y0 = min(y0, y); y1 = y
    return x0, y0, x1 - x0 + 1, y1 - y0 + 1

def compare(img, box, out):
    w, h, d = img; x0, y0, n, m = box
    ow, oh, o = read(out)
    # a view in a scrolled window is larger than what the window shows: its middle, as when it opens
    if (ow, oh) == (n, m): cx = cy = 0
    else:
        if ow < n or oh < m: return n*m, 'drawn %dx%d, the window shows %dx%d' % (ow, oh, n, m)
        cx = (ow - n)//2; cy = (oh - m)//2
    o = b''.join(o[((cy + y)*ow + cx)*3:((cy + y)*ow + cx + n)*3] for y in range(m))
    diff = 0; first = None
    for y in range(m):
        a = d[((y0 + y)*w + x0)*3:((y0 + y)*w + x0 + n)*3]; b = o[y*n*3:(y + 1)*n*3]
        if a != b:
            for x in range(n):
                if a[x*3:x*3 + 3] != b[x*3:x*3 + 3]:
                    diff += 1; first = first or (x, y, a[x*3:x*3 + 3].hex(), b[x*3:x*3 + 3].hex())
    return diff, first

def one(job):
    res, variant, view, extra, bg, top = job[:6]; suffix = job[6] if len(job) > 6 else ''
    name = res + variant + suffix
    fn = os.path.join(opt.shots, name + '.png')
    if not os.path.exists(fn): return 1, '%-22s no screenshot' % name
    tmp = tempfile.mkdtemp()
    try:
        os.makedirs(tmp + '/.xephem')
        rf = tmp + '/.xephem/XEphem'
        if res == 'SolSysViewUp': shutil.copy(TOP + '/tests/solsys_test.edb', tmp + '/.xephem/')
        if '+ano' in view: shutil.copy(TOP + '/tests/annot_test.ano', tmp + '/.xephem/annotation.ano')
        if '+eyep' in view: shutil.copy(TOP + '/tests/sky_test.epp', tmp + '/.xephem/eyepieces.epp')
        if '+objs' in view: shutil.copy(TOP + '/tests/earth_test.fav', tmp + '/.xephem/favorites.fav')
        open(rf, 'w').write('XEphem.ShareDir: %s\n%s' % (VS['opt'].share, extra))
        epoch = VS['EPOCH'].get((res, variant), VS['opt'].epoch)
        env = dict(os.environ, HOME=tmp, VIEW_SHOTS_HOME=tmp, TZ='UTC', VIEW_SHOTS_EPOCH=str(epoch))
        img = read(fn); box = BOX.get(name) or area(img, bg)
        cmd = opt.run.split() + [opt.tool, rf, view, str(box[2]), str(box[3]), tmp + '/m.ppm']
        todo = [(name, img, box, tmp + '/m.ppm')]
        if top:
            timg = read(os.path.join(opt.shots, res + variant + top + '.png')); tb = area(timg, bg)
            cmd += [str(tb[2]), str(tb[3]), tmp + '/t.ppm']
            todo.append((res + variant + top, timg, tb, tmp + '/t.ppm'))
        # 67: the PostScript the Motif program printed too, but for the line with the time
        ps = os.path.join(opt.shots, name + '.ps') if '+trails' not in view else os.path.join(opt.shots, res + variant + '.ps')
        if name == 'SolSysViewUp_alt' or not os.path.exists(ps): ps = ''	# that one is printed after the trails
        if ps: env['VIEW_PS'] = tmp + '/m.ps'
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
        if r.returncode: return 1, '%-22s %s failed: %s' % (name, opt.tool, r.stderr[-500:])
        bad = 0; txt = []
        for nm, im, bx, out in todo:
            diff, first = compare(im, bx, out)
            bad += diff
            txt.append('%-22s %dx%d at %d,%d: %s' % (nm, bx[2], bx[3], bx[0], bx[1],
                       'identical' if not diff else '%d pixels differ, first %s' % (diff, first)))
            if opt.keep:
                os.makedirs(opt.keep, exist_ok=True); shutil.copy(out, os.path.join(opt.keep, nm + '.ppm'))
        if ps:
            def lines(f): return [l for l in open(f, 'rb').read().split(b'\n') if not l.startswith(b'(Generated ')]
            x, y = lines(ps), lines(tmp + '/m.ps') if os.path.exists(tmp + '/m.ps') else []
            if opt.keep and y:
                os.makedirs(opt.keep, exist_ok=True); shutil.copy(tmp + '/m.ps', os.path.join(opt.keep, os.path.basename(ps)))
            if x != y:
                bad += 1; n = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
                txt.append('%-22s PostScript: line %d differs: %s | %s' % (os.path.basename(ps), n + 1, x[n:n+1], y[n:n+1]))
            else: txt.append('%-22s PostScript: %d lines identical' % (os.path.basename(ps), len(x)))
        if bad and r.stderr: txt.append(r.stderr[-500:])
        return bad, '\n'.join(txt)
    finally:
        shutil.rmtree(tmp)

# the full-size Moon covers the background at the edges of what its window shows: as the other sizes'
BOX = {'MoonViewUp_alt': (3, 27, 400, 408), 'MoonViewUp_eclipse': (3, 27, 400, 408)}
# the sky's border is the window's colour (56)
BOX.update({'SkyViewUp' + v: (46, 49, 508, 505) for v in VS['SKY_ALT']})
BOX['SkyViewUp_fits'] = (46, 49, 402, 338)                 # 62: that window is smaller
BOX['EarthViewUp_wx'] = (20, 24, 484, 460)		# 67: no background there
BG = bytes((0x15, 0x15, 0x15))
JOBS = [(res, v, VS['MOONS'][res][0], VS['alt_res'](VS['MOONS'][res][0]) if v else '', BG, '_top')
        for res in VS['MOONS'] for v in ('', '_alt')]
JOBS += [('MarsViewUp', v, 'Mars', VS['MARS_ALT'] if v else '', BG, '') for v in ('', '_alt')]
JOBS += [('MoonViewUp', v, 'Moon', VS['MOON_ALT'][v] if v else '', BG, '') for v in [''] + sorted(VS['MOON_ALT'])]
JOBS += [('SolSysViewUp', '', 'SolarSystem', '', BG, ''), ('SolSysViewUp', '_alt', 'SolarSystem', VS['SS_ALT']['_alt'], BG, ''),
         ('SolSysViewUp', '_alt', 'SolarSystem+trails', VS['SS_ALT']['_alt'], BG, '_stereo', '_trails'),
         ('SolSysViewUp', '_alt2', 'SolarSystem', VS['SS_ALT']['_alt2'], BG, '_stereo')]   # 54
# the zoomed Earth reaches under the pointer, which starts in the middle of the screen
JOBS += [('EarthViewUp', v, 'Earth+objs' if v in VS['EARTH_OBJS'] else 'Earth+at:680,476' if v == '_alt3' else 'Earth', VS['EARTH_ALT'][v] if v else '', BG, '')
         for v in [''] + sorted(VS['EARTH_ALT'])]
if os.path.exists(os.path.join(opt.shots, 'EarthViewUp_wx.png')): VS['wx_file']()     # 67
FITS = VS['opt'].share + '/fits/horsehead.fts'          # 62
# 56: the border around the sky is the drawing area's too, and the pointer is over the view in some
JOBS += [('SkyViewUp', v, 'Sky' + {'_eyep': '+eyep', '_trail': '+trail', '_blue': '+bg:161b24', '_fits': '+fits:' + FITS}.get(v, ''), VS['SKY_ALT'].get(v, ''), BG, '')
         for v in [''] + sorted(v for v in VS['SKY_ALT'])]
BOX.update({'NaaGViewUp': (7, 27, 436, 352), 'SunViewUp': (2, 26, 512, 512)})   # 63
PB = bytes((0x10, 0x10, 0x10))
def plot(v): return (VS['opt'].share + '/auxil/' if not v else TOP + '/tests/') + VS['PLOTS'][v][0]
JOBS += [('PlotViewUp', v, 'Plot:' + plot(v), VS['PLOTS'][v][2], PB, '') for v in sorted(VS['PLOTS'])]
JOBS += [('PlotViewUp', '_alt', 'Plot:199,200:' + plot('_alt'), VS['PLOTS']['_alt'][2], PB, '', '_coords'),
         ('NaaGViewUp', '', 'Night', '', BG, ''), ('SunViewUp', '', 'Sun', '', BG, '')]
# 68: the user annotation
JOBS += [(res, '_ano', v + '+ano', '', BG, '_top' if v == 'Jupiter' else '') for res, v in (('JupViewUp', 'Jupiter'),
         ('MarsViewUp', 'Mars'), ('MoonViewUp', 'Moon'), ('EarthViewUp', 'Earth'), ('SolSysViewUp', 'SolarSystem'),
         ('SkyViewUp', 'Sky'))]
BOX['SkyViewUp_ano'] = BOX['SkyViewUp_alt']
bad = 0
with ThreadPoolExecutor(opt.jobs) as ex:
    for b, text in ex.map(one, [j for j in JOBS if opt.only in j[0] + j[1]]):
        print(text); bad += b != 0
print('VIEW_W_COMPARE: %s' % ('PASS' if not bad else 'FAIL (%d)' % bad))
sys.exit(bad != 0)
