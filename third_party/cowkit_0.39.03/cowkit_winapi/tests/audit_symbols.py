#!/usr/bin/env python3
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# YOURS, requested by Forrest Cowcat. Inspect ELF objects without running them.
"""Compare real undefined object symbols with exact definitions in static libraries."""
import argparse
from pathlib import Path
import subprocess


def symbols(paths, mode):
    result = set()
    for path in paths:
        proc = subprocess.run(["nm", "-g", "-P", mode, str(path.resolve())],
                              check=True, stdout=subprocess.PIPE, text=True)
        for line in proc.stdout.splitlines():
            parts = line.split()
            if len(parts) < 2 or parts[1] in ("w", "v"):
                continue
            result.add(parts[0])
    return result


def names(items):
    if not items:
        return []
    return subprocess.run(["c++filt"], input="\n".join(sorted(items))+"\n",
                          stdout=subprocess.PIPE, text=True, check=True).stdout.splitlines()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--objects", nargs="+", type=Path, required=True)
    parser.add_argument("--providers", nargs="+", type=Path, required=True)
    parser.add_argument("--linked", type=Path, help="Optional linked executable for residual import check")
    args = parser.parse_args()
    needs = symbols(args.objects, "--undefined-only") - symbols(args.objects, "--defined-only")
    provided = symbols(args.providers, "--defined-only")
    matched = needs & provided
    remaining = needs - provided
    print("Exact provider matches", len(matched))
    print(*names(matched), sep="\n")
    print("Other dependencies to review (includes runtime and third-party libraries)", len(remaining))
    print(*names(remaining), sep="\n")
    if args.linked:
        outstanding = matched & symbols([args.linked], "--undefined-only")
        print("Matched symbols still undefined in executable", len(outstanding))
        print(*names(outstanding), sep="\n")
        return int(bool(outstanding))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
