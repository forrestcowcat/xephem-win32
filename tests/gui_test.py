#!/usr/bin/env python3
#
# C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# "To John Ioannidis, your code fire burns forever in this repository."
#
"""自动界面测试：在看不见的虚拟屏幕上开 xephem，点、拖、缩放、截图，出 PASS/FAIL 表。
不碰你的屏幕、鼠标和 ~/.xephem 设置。requested by Forrest Cowcat.

装依赖： apt install -y xvfb xdotool x11-utils imagemagick
运行：   python3 tests/gui_test.py            （在源码顶层目录，先编好 build/）
选项：   --bin 程序  --out 结果目录  --only 名字片段  --delay 倍数（机器慢就给 2）
退出码： 0 = 全过
"""
import argparse, os, re, shutil, signal, subprocess, sys, tempfile, time

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap.add_argument('--bin', default=TOP + '/build/xephem')
ap.add_argument('--out', default=TOP + '/gui_test_out')
ap.add_argument('--only', default='')
ap.add_argument('--delay', type=float, default=1.0)
opt = ap.parse_args()
SHARE = TOP + '/GUI/xephem'
W, H = 1400, 1000

need = [p for p in ('Xvfb', 'xdotool', 'xwininfo', 'import') if not shutil.which(p)]
if need:
    sys.exit('缺少 %s，先运行：apt install -y xvfb xdotool x11-utils imagemagick' % ', '.join(need))
if not os.access(opt.bin, os.X_OK):
    sys.exit('没找到程序 %s，先编译' % opt.bin)
opt.bin = os.path.abspath(opt.bin)
opt.out = os.path.abspath(opt.out)
os.makedirs(opt.out, exist_ok=True)

class Fail(Exception): pass
class Skip(Exception): pass

def nap(s): time.sleep(s * opt.delay)
def sh(*a):
    return subprocess.run(a, env=env, capture_output=True, text=True, errors='replace').stdout

# ---- 虚拟屏幕
env = dict(os.environ)
env.pop('WAYLAND_DISPLAY', None)
r, w = os.pipe()
xvfb = subprocess.Popen(['Xvfb', '-displayfd', str(w), '-screen', '0', '%dx%dx24' % (W, H), '-nolisten', 'tcp', '-noreset'],
                        pass_fds=[w], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
os.close(w)
num = os.read(r, 16).decode().strip()
if not num: sys.exit('Xvfb 起不来')
env['DISPLAY'] = ':' + num

class Win:
    def __init__(s, wid): s.id = wid; s.geo()
    def geo(s):
        t = sh('xwininfo', '-id', s.id)
        g = lambda k: int(re.search(k + r':\s+(-?\d+)', t)[1])
        try: s.x, s.y, s.w, s.h = g('Absolute upper-left X'), g('Absolute upper-left Y'), g('Width'), g('Height')
        except TypeError: raise Fail('窗口不见了')
        return s
    def kids(s):
        """all descendants: (depth, x, y, w, h), absolute"""
        res = []
        for l in sh('xwininfo', '-id', s.id, '-tree').splitlines():
            m = re.match(r'( +)0x[0-9a-f]+ .*?(\d+)x(\d+)\+-?\d+\+-?\d+ +\+(-?\d+)\+(-?\d+)$', l)
            if m: res.append((len(m[1]), int(m[4]), int(m[5]), int(m[2]), int(m[3])))
        return res
    def canvas(s):
        """the picture: the largest window with no children that is not the whole shell"""
        k = s.kids(); leaf = [a for i, a in enumerate(k) if i + 1 == len(k) or k[i+1][0] <= a[0]]
        leaf = [a for a in leaf if a[3] > 60 and a[4] > 60]
        if not leaf: raise Fail('没找到绘图区')
        _, x, y, w, h = max(leaf, key=lambda a: a[3] * a[4])
        return x, y, w, h

def shot(box=None, save=None):
    """pixels of the screen (or of a box) as rows of bytes"""
    d = subprocess.run(['import', '-window', 'root', '-depth', '8', 'ppm:-'], env=env, capture_output=True).stdout
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', d); w, h = int(m[1]), int(m[2]); b = d[m.end():]
    if save: subprocess.run(['convert', 'ppm:-', os.path.join(opt.out, save)], input=d)
    x, y, bw, bh = box or (0, 0, w, h)
    x, y = max(0, x), max(0, y); bw, bh = min(bw, w - x), min(bh, h - y)
    return [b[(j * w + x) * 3:(j * w + x + bw) * 3] for j in range(y, y + bh)]
def ndiff(a, b): return sum(1 for p, q in zip(a, b) if p != q for i in range(0, len(p), 3) if p[i:i+3] != q[i:i+3])
def colors(a): return len({p[i:i+3] for p in a[::3] for i in range(0, len(p), 9)})

def move(x, y): sh('xdotool', 'mousemove', str(int(x)), str(int(y))); nap(.25)
def click(x, y, b=1, hold=.06):
    move(x, y); sh('xdotool', 'mousedown', str(b)); time.sleep(hold); sh('xdotool', 'mouseup', str(b))
def drag(x0, y0, x1, y1, b=1):
    move(x0, y0); sh('xdotool', 'mousedown', str(b))
    for i in range(1, 9): sh('xdotool', 'mousemove', str(int(x0 + (x1-x0)*i/8)), str(int(y0 + (y1-y0)*i/8))); time.sleep(.06)
    sh('xdotool', 'mouseup', str(b)); nap(.5)
def park(): move(W - 3, H - 3)
def popups():
    """menus that are on screen now (windows the window manager does not own)"""
    res = []
    for l in sh('xwininfo', '-root', '-children').splitlines():
        m = re.match(r'\s+(0x[0-9a-f]+) .*?(\d+)x(\d+)\+', l)
        if m and int(m[2]) > 20 and int(m[3]) > 12:
            t = sh('xwininfo', '-id', m[1], '-all')
            if 'IsViewable' in t and re.search(r'Override Redirect State: yes', t): res.append(m[1])
    return res

class App:
    """one xephem with settings of its own"""
    n = 0
    def __init__(s, view=None, home=None, title=None):
        App.n += 1
        s.home = home or tempfile.mkdtemp(prefix='xephem_test_')
        os.makedirs(s.home + '/.xephem', exist_ok=True)
        if not home:
            with open(s.home + '/.xephem/XEphem', 'w') as f:
                f.write('XEphem.ShareDir: %s\n' % SHARE + ('XEphem.%s: 1\n' % view if view else ''))
        s.logname = os.path.join(opt.out, 'xephem_%02d_%s.log' % (App.n, view or 'main'))
        s.log = open(s.logname, 'wb')
        s.p = subprocess.Popen([opt.bin], env=dict(env, HOME=s.home), stdout=s.log, stderr=s.log, cwd='/tmp')
        s.main = s.win('^XEphem')
        if title:
            s.view = s.win(title)
            sh('xdotool', 'windowmove', s.view.id, '450', '5'); sh('xdotool', 'windowraise', s.view.id); nap(1.5); s.view.geo()
        else: nap(1)
    def win(s, title, t=25):
        end = time.time() + t * opt.delay
        while time.time() < end:
            s.alive()
            ids = sh('xdotool', 'search', '--onlyvisible', '--name', title).split()
            if ids: return Win(ids[-1])
            time.sleep(.3)
        raise Fail('窗口没出来: ' + title)
    def alive(s):
        if s.p.poll() is not None: raise Fail('程序退出了，返回码 %s，见 %s' % (s.p.returncode, os.path.basename(s.logname)))
    def close(s):
        if s.p.poll() is None: s.p.terminate()
        try: s.p.wait(5)
        except subprocess.TimeoutExpired: s.p.kill(); s.p.wait()
        s.log.close()
        t = open(s.logname, errors='replace').read()
        bad = [l.strip() for l in t.splitlines() if re.search(r'Bug!|runtime error|AddressSanitizer|X Error|BadDrawable|BadWindow|BadGC|Segmentation', l)]
        return bad
    def __enter__(s): return s
    def __exit__(s, *e):
        bad = s.close()
        if e[0] is None and bad: raise Fail('日志里有错误: ' + bad[0][:100])

VIEWS = [('SkyViewUp', 'Sky View', '星空'), ('MoonViewUp', 'Moon view', '月面'), ('EarthViewUp', 'Earth view', '地球'),
         ('MarsViewUp', 'Mars view', '火星'), ('JupViewUp', 'Jupiter view', '木星'), ('SatViewUp', 'Saturn view', '土星'),
         ('UranusViewUp', 'Uranus view', '天王星'), ('SolSysViewUp', 'Solar System', '太阳系'), ('SunViewUp', 'xephem Sun', '太阳'),
         ('NaaGViewUp', 'Night at a Glance', '今夜一览'), ('DataViewUp', 'Data Table', '数据表')]
MENU = {'SkyViewUp', 'MoonViewUp', 'EarthViewUp', 'MarsViewUp', 'JupViewUp', 'SatViewUp', 'UranusViewUp', 'SolSysViewUp', 'NaaGViewUp'}

tests = []
def test(name):
    def d(f): tests.append((name, f)); return f
    return d

@test('编译日志 build.log 没有警告和错误')
def t_log():
    f = TOP + '/build.log'
    if not os.path.exists(f): raise Skip('没有 build.log')
    bad = [l for l in open(f, errors='replace') if re.search(r'(warning|error): ', l)]
    if bad: raise Fail('%d 条，第一条: %s' % (len(bad), bad[0].strip()[:90]))

@test('ctest（数值、数据层、分层检查）')
def t_ctest():
    d = os.path.dirname(opt.bin)
    if not os.path.exists(d + '/CTestTestfile.cmake'): raise Skip('不在 build 目录里')
    r = subprocess.run(['ctest'], cwd=d, capture_output=True, text=True)
    m = re.search(r'\d+% tests passed.*', r.stdout)
    if r.returncode: raise Fail(m[0] if m else 'ctest 失败')
    return m[0]

@test('主窗口：能开，画出东西')
def t_main():
    with App() as a:
        if colors(shot((a.main.x, a.main.y, a.main.w, a.main.h), 'main.png')) < 5: raise Fail('窗口是空的')

def mk_open(res, title, cn):
    @test('%s：能开，画出东西' % cn)
    def f():
        with App(res, title=title) as a:
            v = a.view; px = shot((v.x, v.y, v.w, v.h), 'view_%s.png' % res)
            if colors(px) < (3 if res == 'DataViewUp' else 5): raise Fail('窗口是空的')
            park(); sh('xdotool', 'windowsize', v.id, str(v.w + 80), str(v.h + 60)); nap(1.5); a.alive()
            v.geo()
            if colors(shot((v.x, v.y, v.w, v.h), 'view_%s_big.png' % res)) < (3 if res == 'DataViewUp' else 5): raise Fail('放大窗口后变空')

def spots(box, res):
    """where an object is likely: the centre for planets, then a grid"""
    x, y, w, h = box
    yield x + w/2, y + h/2
    for fy in (.35, .5, .2, .65):
        for fx in (.3, .5, .7, .4): yield x + w*fx, y + h*fy

def mk_menu(res, title, cn):
    @test('%s：第一次右键，松手后菜单还在' % cn)
    def f():
        for k, (x, y) in enumerate(spots((0, 0, 1, 1), res)):
            # a fresh program each time: only the very first click shows the old bug
            with App(res, title=title) as a:
                X, Y, w, h = a.view.canvas()
                # find a spot that has a menu, holding the button down
                px, py = X + w*x, Y + h*y
                move(px, py); sh('xdotool', 'mousedown', '3'); nap(.12)
                seen = False; end = time.time() + .1
                sh('xdotool', 'mouseup', '3'); nap(.9)
                if popups():
                    shot(None, 'menu_%s.png' % res); sh('xdotool', 'key', 'Escape'); nap(.4)
                    click(px, py, 3, .35); nap(.9)
                    if not popups(): raise Fail('点得慢一点（0.35 秒）菜单就没了')
                    return
                # no menu: nothing to show there, or the bug? hold the button and look
                move(px, py); sh('xdotool', 'mousedown', '3'); nap(.8); seen = bool(popups()); sh('xdotool', 'mouseup', '3'); nap(.3)
                if seen: raise Fail('按住有菜单，第一次点击松手就没了')
            if k == 5: break
        raise Skip('试了 6 个位置都没点到天体')

for v in VIEWS: mk_open(*v)
for v in VIEWS:
    if v[0] in MENU: mk_menu(*v)

def sky(): return App('SkyViewUp', title='Sky View')
def bars(v, box):
    """toolbar buttons left and right of the picture, top to bottom (gaps are shorter)"""
    X, Y, w, h = box; k = [a for a in v.kids() if 18 <= a[3] <= 36 and 18 <= a[4] <= 30 and Y - 20 < a[2] < Y + h]
    l = sorted((a for a in k if a[1] < X), key=lambda a: a[2]); r = sorted((a for a in k if a[1] >= X + w), key=lambda a: a[2])
    c = lambda a: (a[1] + a[3]/2, a[2] + a[4]/2)
    return [c(a) for a in l], [c(a) for a in r]

@test('星空：滚轮放大再缩小')
def t_wheel():
    with sky() as a:
        b = a.view.canvas(); park(); p0 = shot(b)
        move(b[0] + b[2]/2, b[1] + b[3]/2)
        for i in range(6): sh('xdotool', 'click', '4'); nap(.25)
        park(); nap(.5); p1 = shot(b, 'sky_wheel.png')
        if ndiff(p0, p1) < 2000: raise Fail('滚轮没有放大')

@test('星空：框选放大，再退回原样')
def t_box():
    with sky() as a:
        b = a.view.canvas(); X, Y, w, h = b; _, R = bars(a.view, b)
        if len(R) < 4: raise Fail('右边工具条只认出 %d 个按钮' % len(R))
        zoom, undo, roi = R[1], R[2], R[3]
        park(); p0 = shot(b)
        click(*zoom); nap(1); park()
        if ndiff(p0, shot(b)) > 50: raise Fail('没框选时放大镜不该起作用')
        click(*roi); nap(.5); drag(X + w*.35, Y + h*.45, X + w*.6, Y + h*.7); park()
        if ndiff(p0, shot(b)) < 200: raise Fail('没画出选框')
        click(*zoom); nap(1.5); park(); p1 = shot(b, 'sky_boxzoom.png')
        if ndiff(p0, p1) < 5000: raise Fail('放大镜点了没放大')
        click(*undo); nap(1.5); click(*roi); nap(1); park(); p2 = shot(b, 'sky_unzoom.png')
        if ndiff(p0, p2) >= ndiff(p0, p1) / 4: raise Fail('退不回原来的样子')

@test('星空：左右、上下翻转，翻两次回到原样')
def t_flip():
    with sky() as a:
        b = a.view.canvas(); L, _ = bars(a.view, b)
        if len(L) < 4: raise Fail('左边工具条只认出 %d 个按钮' % len(L))
        park(); p0 = shot(b)
        for name, bt in (('左右', L[-2]), ('上下', L[-1])):
            # the tall "How" label may be picked up or not: the flips are the last two 25-high ones
            click(*bt); nap(1.2); park(); p1 = shot(b)
            if ndiff(p0, p1) < 3000: raise Fail(name + '翻转没反应')
            click(*bt); nap(1.2); park()
            if ndiff(p0, shot(b)) > 50: raise Fail(name + '翻两次回不到原样')

@test('星空：拖右边和下边的滚动条')
def t_scroll():
    with sky() as a:
        b = a.view.canvas(); X, Y, w, h = b; park(); p0 = shot(b)
        bar = [k for k in a.view.kids() if k[3] > w*.8 and 8 < k[4] < 20 and k[2] >= Y + h]
        if not bar: raise Skip('没认出下边的滚动条')
        _, x, y, bw, bh = bar[-1]
        drag(x + bw/2, y + bh/2, x + bw*.7, y + bh/2); nap(1); park(); p1 = shot(b)
        if ndiff(p0, p1) < 3000: raise Fail('拖下边的滚动条没反应')

def mk_black(res, title, cn):
    @test('%s：没有漏画的纯黑条' % cn)
    def f():
        # the backgrounds are dark grey, so a full row of pure black was never drawn
        for n in range(3):          # depends on timing: try a few fresh starts
            with App(res, title=title) as a:
                big = [k[1:] for k in a.view.kids() if k[3] > 150 and k[4] > 150 and k[1] >= a.view.x and k[2] > a.view.y + 5]
                x, y, w, h = min(big, key=lambda k: k[2] * k[3]) if res != 'MoonViewUp' else [k for k in big if k[0] < a.view.x + a.view.w/2][-1]
                w, h = min(w, a.view.x + a.view.w - x), min(h, a.view.y + a.view.h - y)
                park(); nap(.5); p = shot((int(x), int(y), int(w), int(h)), 'black_%s.png' % res)
                bad = sum(1 for r in p if not any(r))
                if bad > 5: raise Fail('第 %d 次启动：%d 行全黑，图见 black_%s.png' % (n + 1, bad, res))
for v in VIEWS:
    if v[0] in ('SkyViewUp', 'MoonViewUp', 'EarthViewUp', 'MarsViewUp', 'JupViewUp', 'SatViewUp', 'UranusViewUp', 'SolSysViewUp'): mk_black(*v)

def mk_walk(res, title, cn):
    @test('%s：菜单逐项点一遍，不退出不报错' % cn)
    def f():
        for m in range(2):
            with App(res, title=title) as a:
                top = [k for k in a.view.kids() if k[2] - a.view.y < 12 and 30 < k[3] < 140 and 15 < k[4] < 40]
                top = sorted(set(top), key=lambda k: k[1])[:-1]      # the last one is Help: it starts a browser
                for k in top:
                    for n in range(1 + m, 12, 2):
                        if not sh('xdotool', 'search', '--onlyvisible', '--name', title).split(): break
                        sh('xdotool', 'windowraise', a.view.id)
                        click(k[1] + k[3]/2, k[2] + k[4]/2); time.sleep(.12)
                        for i in range(n): sh('xdotool', 'key', 'Down')
                        sh('xdotool', 'key', 'Return'); time.sleep(.2); a.alive()
                nap(1); a.alive(); shot(None, 'walk_%s_%d.png' % (res, m))
for v in VIEWS: mk_walk(*v)

# ---- run
def width(s): return sum(2 if ord(c) > 0x2e80 else 1 for c in s)
res = []; t0 = time.time()
def bye(*a): xvfb.terminate(); sys.exit(1)
signal.signal(signal.SIGTERM, bye)
rep = open(os.path.join(opt.out, 'report.txt'), 'w', encoding='utf-8')
def say(s): print(s, flush=True); rep.write(s + '\n'); rep.flush()
say('xephem 界面测试  %s\n程序 %s\n' % (time.strftime('%Y-%m-%d %H:%M:%S'), opt.bin))
try:
    for name, f in tests:
        if opt.only not in name: continue
        why = ''
        try: why = f() or ''; r = 'PASS'
        except Skip as e: r, why = 'SKIP', str(e)
        except Fail as e: r, why = 'FAIL', str(e); shot(None, 'FAIL_%02d.png' % (len(res) + 1))
        except Exception as e: r, why = 'FAIL', '脚本出错 %s: %s' % (type(e).__name__, e)
        res.append(r); say('%s  %s%s%s' % (r, name, ' ' * max(1, 52 - width(name)), why))
except KeyboardInterrupt: say('中断')
finally: xvfb.terminate()
say('\n%d 过，%d 没过，%d 跳过，用时 %d 秒。截图和日志在 %s' % (res.count('PASS'), res.count('FAIL'), res.count('SKIP'), time.time() - t0, opt.out))
sys.exit(1 if 'FAIL' in res or not res else 0)
