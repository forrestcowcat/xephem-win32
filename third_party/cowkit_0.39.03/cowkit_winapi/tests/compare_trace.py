#!/usr/bin/env python3
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# YOURS, requested by Forrest Cowcat. Compare raw MSVC and YOURS traces.
import codecs
import difflib
from pathlib import Path
import re
import sys
import zipfile


def read_trace(path):
    data = path.read_bytes()
    encoding = "utf-16" if data.startswith((codecs.BOM_UTF16_LE, codecs.BOM_UTF16_BE)) else "utf-8-sig"
    rows = []
    passed = False
    for line in data.decode(encoding).splitlines():
        line = line.strip()
        if not line:
            continue
        if line == "PASS msgtrace" and not passed:
            passed = True
        elif not passed and re.fullmatch(r"\d+ W\d+ WM_\w+(?: \+ \d+)? -?\d+ -?\d+", line):
            rows.append(line)
        else:
            raise ValueError(f"{path}: unexpected output: {line}")
    if not passed or not rows:
        raise ValueError(f"{path}: empty or incomplete trace")
    return rows


def compare_archive(path):
    """Reuse the native capture when only the compatibility layer has changed."""
    result = 0
    try:
        with zipfile.ZipFile(path) as archive:
            for name in ("msgtrace", "transitions"):
                source = name + "-win.txt"
                if archive.namelist().count(source) != 1 or archive.getinfo(source).file_size > 1048576:
                    raise ValueError("Missing, duplicated or oversized trace: " + source)
                win = read_trace(zipfile.Path(archive, source))
                baseline = Path(__file__).with_name(name + "-w3g-linux.txt")
                linux = read_trace(baseline)
                matches = sum(x.size for x in difflib.SequenceMatcher(
                    None, win, linux, autojunk=False).get_matching_blocks())
                print(f"{name}: {'MATCH' if win == linux else 'DIFFERENT'} "
                      f"windows={len(win)} linux={len(linux)} ordered={matches}")
                if win != linux:
                    result = 1
                    for row in difflib.unified_diff(win, linux, source, baseline.name, lineterm=""):
                        print(row)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile, KeyError) as exc:
        print("INCOMPLETE", exc, file=sys.stderr)
        return 2
    return result


def main(args):
    if len(args) == 1 and args[0].lower().endswith(".zip"):
        return compare_archive(Path(args[0]))
    if len(args) not in (1, 2):
        print("Usage: compare_trace.py msgtrace-win.txt [msgtrace-linux.txt]", file=sys.stderr)
        return 2
    win = Path(args[0])
    linux = Path(args[1]) if len(args) == 2 else Path(__file__).with_name("msgtrace-w3g-linux.txt")
    try:
        expected, actual = read_trace(win), read_trace(linux)
    except (OSError, ValueError) as exc:
        print(exc, file=sys.stderr)
        return 2
    if expected == actual:
        print(f"MATCH {len(actual)} events")
        return 0
    for row in difflib.unified_diff(expected, actual, str(win), str(linux), lineterm=""):
        print(row)
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
