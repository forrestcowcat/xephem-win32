#!/usr/bin/env python3
# C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#
# asteroids_test.py: data/asteroids.cpp against the perl scripts it stands in for (64, requested by
# Forrest Cowcat): made-up MPCORB.DAT and astorb.dat files, with every kind of asteroid and of blank
# field, go through auxil/mpcorb2edb.pl / astorb2edb.pl and through asteroids_test; the .edb files must
# be the same but for the lines that say who made them and when.
#
#   asteroids_test.py asteroids_test <source>/GUI/xephem/auxil
import gzip, os, random, subprocess, sys, tempfile

tool, auxil = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
R = random.Random(64)
N = 4000

def put(cols, first, text):
    cols[first-1:first-1+len(text)] = list(text)

def elements():
    a = R.choice([R.uniform(.6, 1.6), R.uniform(1.8, 3.6), R.uniform(5, 90)])
    e = R.choice([R.uniform(0, .3), R.uniform(0, .97)])
    return a, e

def mpc():
    out = ["MINOR PLANET CENTER ORBIT DATABASE (MPCORB)", "", "Des'n     H     G   Epoch     M        Peri.", "-"*194]
    for k in range(N):
        c = [" "]*194
        a, e = elements()
        put(c, 1, "%05d" % (k+1))
        if R.random() > .03: put(c, 9, "%5.2f" % R.uniform(3, 24))
        put(c, 15, "%5.2f" % R.choice([.15, .12, -.12, .4]))
        put(c, 21, R.choice("IJKKK") + "%02d" % R.randrange(100) + R.choice("123456789ABC") + R.choice("123456789ABCDEFGHIJKLMNOPQRSTUV"))
        put(c, 27, "%9.5f" % R.uniform(0, 360)); put(c, 38, "%9.5f" % R.uniform(0, 360))
        put(c, 49, "%9.5f" % R.uniform(0, 360)); put(c, 60, "%9.5f" % R.uniform(0, 170))
        put(c, 71, "%9.7f" % e); put(c, 93, "%11.7f" % a)
        name = R.choice(["(%d) Ceres" % (k+1), "2019 AB%d" % k, "  (%d) 1999 RQ36 " % k, "(%d) O'Neil-X" % k])
        put(c, 167, name.ljust(28)[:28])
        s = "".join(c)
        r = R.random()
        if r < .02: s = ""                       # the gaps between the kinds
        elif r < .04: s = s[:R.randrange(150, 166)]
        elif r < .3: s = s.rstrip() + ("" if r < .2 else " 20250101")
        out.append(s)
    return "\n".join(out) + "\n"

def lowell():
    out = []
    for k in range(N):
        c = [" "]*266
        a, e = elements()
        if R.random() > .2: put(c, 1, "%6d" % (k+1))
        put(c, 8, R.choice(["Ceres", "2019 AB%d" % k, "Seneca", "1999 RQ36"]).ljust(18))
        put(c, 43, "%5.2f" % R.uniform(3, 24)); put(c, 49, "%5.2f" % R.choice([.15, .12, -.12]))
        put(c, 107, "%04d%02d%02d" % (R.randrange(1890, 2027), R.randrange(1, 13), R.randrange(1, 29)))
        put(c, 116, "%10.6f" % R.uniform(0, 360)); put(c, 127, "%10.6f" % R.uniform(0, 360))
        put(c, 138, "%10.6f" % R.uniform(0, 360)); put(c, 149, "%9.6f" % R.uniform(0, 99))
        put(c, 159, "%10.8f" % e)
        if R.random() > .02: put(c, 170, "%12.8f" % a)
        out.append("".join(c))
    return "\n".join(out) + "\n"

def body(fn):
    keep = open(fn, encoding="latin-1").read().split("\n")
    return [l for l in keep if not l.startswith(("# Data ", "# Generated ", "# Processed "))]

bad = 0
for what, script, raw, base, text in (("MPC", "mpcorb2edb.pl", "MPCORB.DAT", "AstMPC", mpc()),
                                      ("Lowell", "astorb2edb.pl", "astorb.dat", "AstLowell", lowell())):
    with tempfile.TemporaryDirectory() as d:
        os.mkdir(d + "/perl"); os.mkdir(d + "/ours")
        open(d + "/perl/" + raw, "w", newline="").write(text)
        z = text.encode("latin-1"); cut = len(z)//3
        open(d + "/x.gz", "wb").write(gzip.compress(z[:cut]) + gzip.compress(z[cut:]))   # two members
        # with one argument: the output's prefix; it reads MPCORB.DAT here
        subprocess.run(["perl", auxil + "/" + script, base], cwd=d + "/perl", stdout=subprocess.DEVNULL, check=True)
        r = subprocess.run([tool, what, d + "/x.gz", d + "/ours"], capture_output=True, text=True)
        print(what + ":", (r.stdout + r.stderr).strip())
        for f in (base + ".edb", base + "_dim.edb"):
            p, o = body(d + "/perl/" + f), body(d + "/ours/" + f)
            diff = [(a, b) for a, b in zip(p, o) if a != b]
            same = not diff and len(p) == len(o)
            print("  %-20s %d lines: %s" % (f, len(p), "same" if same else "DIFFERENT"))
            if not same:
                bad += 1
                for a, b in diff[:3]: print("   perl", a, "\n   ours", b)
        # a file cut short must fail and leave nothing
        open(d + "/x.gz", "wb").write(gzip.compress(z)[:-500])
        r = subprocess.run([tool, what, d + "/x.gz", d + "/ours"], capture_output=True, text=True)
        if r.returncode == 0 or os.listdir(d + "/ours"):
            print("  a short file was taken for a whole one"); bad += 1
print("ASTEROIDS_TEST:", "FAIL" if bad else "PASS")
sys.exit(1 if bad else 0)
