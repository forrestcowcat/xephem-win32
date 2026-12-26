#!/usr/bin/env python3
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# YOURS, requested by Forrest Cowcat. No uploads. Python 3.9+ standard library.
import argparse
import difflib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

sys.dont_write_bytecode = True
from compare_trace import read_trace

HERE = Path(__file__).resolve().parent
CASES = [
    ("emptywin", "emptywin", []),
    ("msgtrace", "msgtrace", []),
    ("transitions", "msgtrace", ["--transitions"]),
    ("gditest", "gditest", []),
    ("hellowin", "hellowin", ["--verify"]),
]


def run(command, directory, name, timeout):
    with (directory / (name + ".txt")).open("wb") as out, (
        directory / (name + ".stderr.txt")
    ).open("wb") as err:
        try:
            return subprocess.run(command, cwd=directory, stdout=out, stderr=err,
                                  timeout=timeout, check=False).returncode
        except subprocess.TimeoutExpired:
            err.write(b"\nTIMEOUT\n")
            return 124
        except OSError as exc:
            err.write(str(exc).encode("utf-8", "replace"))
            return 125


def compare(directory, test, tag):
    actual = directory / (test + "-" + tag + ".txt")
    baseline = HERE / (test + "-w3g-linux.txt")
    report = directory / (test + ".diff")
    try:
        got, ref = read_trace(actual), read_trace(baseline)
    except (ValueError, OSError) as exc:
        report.write_text("INCOMPLETE " + str(exc) + "\n", encoding="utf-8")
        return "INCOMPLETE"
    changes = difflib.unified_diff(got, ref, actual.name, baseline.name, lineterm="")
    report.write_text("".join(line + "\n" for line in changes), encoding="utf-8")
    return "MATCH" if got == ref else "DIFFERENT"


def main():
    parser = argparse.ArgumentParser(description="Collect local YOURS W3g evidence")
    parser.add_argument("--linux-build", type=Path, help="Linux self-check only, not a Windows reference")
    args = parser.parse_args()
    linux = args.linux_build is not None
    if linux and not sys.platform.startswith("linux"):
        parser.error("--linux-build requires Linux")
    if not linux and (sys.platform != "win32" or not shutil.which("cl.exe")):
        parser.error("Run from a Visual Studio x64 Developer PowerShell with cl.exe on PATH.")
    tag = "linux-check" if linux else "win"
    status = ["W3g / " + tag]
    result = 0
    # A new directory per run prevents stale executables or traces from being reused.
    base = Path(tempfile.mkdtemp(prefix="yours-" + tag + "-", dir=Path.cwd()))
    logs = base / "logs"
    logs.mkdir()
    binaries = args.linux_build.resolve() if linux else base
    targets = {}
    for name, program, params in CASES:
        if program not in targets:
            path = binaries / (program if linux else program + ".exe")
            if not linux:
                cmd = ["cl.exe", "/nologo", "/std:c++17", "/EHsc", "/utf-8", "/W4",
                       "/DUNICODE", "/D_UNICODE", "/DNOMINMAX", str(HERE / (program + ".cpp")),
                       "/Fe" + str(path), "/Fo" + str(base / (program + ".obj")),
                       "/link", "user32.lib", "gdi32.lib", "uxtheme.lib"]
                rc = run(cmd, logs, "build-" + program, 180)
                status.append(f"build {program}: exit {rc}")
                if rc:
                    targets[program] = None
                    result = 2
                    continue
            targets[program] = path if path.is_file() else None
        target = targets[program]
        if not target:
            status.append(name + ": unavailable")
            result = 2
            continue
        rc = run([str(target)] + params, logs, name + "-" + tag, 30)
        status.append(f"{name}: exit {rc}")
        if rc:
            result = 2
        if name in ("msgtrace", "transitions"):
            outcome = compare(logs, name, tag)
            status.append(name + ": " + outcome)
            if outcome != "MATCH":
                result = max(result, 2 if outcome == "INCOMPLETE" else 1)
    if not (logs / "gditest.png").is_file():
        status.append("Missing gditest.png")
        result = 2
    status.append(f"Collector exit {result}")
    (logs / "summary.txt").write_text("\n".join(status) + "\n", encoding="utf-8")
    archive = base / ("yours-w3g-" + tag + ".zip")
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as z:
        for f in sorted(logs.iterdir()):
            if f.is_file() and f.suffix in (".txt", ".diff", ".png"):
                z.write(f, f.name)
    print(*status, str(archive), sep="\n")
    return result


if __name__ == "__main__":
    sys.exit(main())
