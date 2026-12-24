#!/usr/bin/env python3
#
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# The pieces other GUI toolkits have and Qt does not, written from scratch in C++17. This tool checks
# that CowKit's headers also build with a Qt compiled inside a namespace.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# Permission is hereby granted, free of charge, to any person obtaining a copy of this software
# and associated documentation files, to deal in the software without restriction, subject to
# the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
#
# CowKit 0.10.1 (requested by Forrest Cowcat): a program may be built on a Qt compiled inside a
# namespace (QT_NAMESPACE; the Vital VST3 uses a static Qt with QT_NAMESPACE=VitalQt), so every Qt
# class is really VitalQt::QFoo. A bare
# "class QFoo;" written outside QT_BEGIN_NAMESPACE then declares a second, different QFoo, and the
# compile fails ("ambiguous symbol") -- but only in that build. CowKit 0.10.0 broke the Vital VST3
# this way (GlyphArrangement_qt.h, now cowkit_juce/juce_graphics/fonts/). This check catches it on any machine:
# it takes every compile command of a normal (non-namespaced) build from compile_commands.json, adds
# -DQT_NAMESPACE=VitalQt and compiles with -fsyntax-only (nothing is linked, so Qt's libraries need not
# be namespaced). The Qt headers then put Qt in the namespace just as the static build does.
#
# Usage: python3 tools/qt_namespace_check.py <build dir with compile_commands.json> [--negative]
#   --negative: also compile a small file with a bare "class QPainter;" and expect it to FAIL, to show
#               the check really sees the problem.
# Prints one line per file and "ALL PASSED: 0 failed" at the end; exit code 1 if anything failed.

import concurrent.futures
import json
import os
import shlex
import subprocess
import sys
import tempfile

NAMESPACE_DEFINE = "-DQT_NAMESPACE=VitalQt"


def syntax_args(entry, source=None):
    if "arguments" in entry:
        args = list(entry["arguments"])
    else:
        args = shlex.split(entry["command"])
    out = []
    skip = False
    for a in args:
        if skip:
            skip = False
            continue
        if a == "-o":
            skip = True
            continue
        if a == "-c" or a.startswith("-o"):
            continue
        if source is not None and a == entry["file"]:
            a = source
        out.append(a)
    out.insert(1, NAMESPACE_DEFINE)
    out.insert(2, "-fsyntax-only")
    return out


def check_command(entry):
    r = subprocess.run(syntax_args(entry), cwd=entry["directory"], capture_output=True, text=True)
    errors = [l for l in (r.stdout + r.stderr).splitlines() if "error" in l]
    return entry["file"], r.returncode, errors


NEGATIVE_SOURCE = ("#include <QtGlobal>\n"
                   "class QPainter;\n"
                   "void f(QPainter& p);\n"
                   "#include <QPainter>\n"
                   "void f(QPainter& p) { p.end(); }\n")


def negative_check(entries):
    # The first file that includes Qt Gui headers, so its include paths reach <QPainter>.
    entry = next((e for e in entries if "QtGui" in (e.get("command") or " ".join(e.get("arguments", [])))),
                 entries[0])
    with tempfile.NamedTemporaryFile("w", suffix=".cpp", delete=False) as t:
        t.write(NEGATIVE_SOURCE)
        name = t.name
    try:
        r = subprocess.run(syntax_args(entry, name), cwd=entry["directory"], capture_output=True, text=True)
        return r.returncode != 0 and "QPainter" in (r.stdout + r.stderr)
    finally:
        os.unlink(name)


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    build = sys.argv[1]
    with open(os.path.join(build, "compile_commands.json")) as f:
        entries = [e for e in json.load(f) if e["file"].endswith((".cpp", ".cc", ".cxx"))]
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
        for name, code, errors in pool.map(check_command, entries):
            short = name
            if code == 0:
                print("ok      " + short)
            else:
                failed += 1
                print("FAILED  " + short)
                for l in errors[:5]:
                    print("        " + l)
    print(f"{len(entries)} files compiled with {NAMESPACE_DEFINE}")
    if "--negative" in sys.argv:
        if negative_check(entries):
            print("negative: bare 'class QPainter;' fails as expected")
        else:
            failed += 1
            print("negative: FAILED -- a bare 'class QPainter;' compiled, the check does not see it")
    print(("ALL PASSED: " if failed == 0 else "FAILED: ") + f"{failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
