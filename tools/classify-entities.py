#!/usr/bin/env python3
"""Classify each shared entity class (base vs TSE overlay) for the merge.

The base uses the `Entities/` include prefix and the TSE overlay uses
`EntitiesMP/`; everything else about a shared class should be either identical,
additive (TSE only adds), or a genuine conflict. This normalizes the prefix and
comments, then buckets every file so the merge in Step 3 can be script-assisted.

Buckets:
    identical  base == tse                 -> one copy in the generic base
    additive   base is a subset of tse     -> merge TSE's additions into base
    conflict   base has lines TSE lacks    -> runtime branch / overlay fallback
    base-only  only in the base (shared by both games, or TFE-only)
    tse-only   only in the TSE overlay

Read-only. Usage: tools/classify-entities.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASE = ROOT / "Sources/Entities"
TSE = ROOT / "Sources/Entities/Sam1/TSE"

RE_BLOCK = re.compile(r"/\*.*?\*/", re.S)
RE_LINE = re.compile(r"//[^\n]*")


def normalize(path):
    text = path.read_text(errors="replace")
    text = text.replace("EntitiesMP/", "Entities/")
    text = RE_BLOCK.sub("", text)
    text = RE_LINE.sub("", text)
    # Compare per line with whitespace dropped, so indentation and spacing
    # (`(const char*)` vs `(const char *)`) do not register but added/removed lines
    # do (keeps additive detection sharp).
    lines = (re.sub(r"\s+", "", ln) for ln in text.splitlines())
    return {ln for ln in lines if ln}


def main():
    base_files = {p.name: p for p in BASE.glob("*.es")}
    tse_files = {p.name: p for p in TSE.glob("*.es")}
    shared = sorted(set(base_files) & set(tse_files))

    buckets = {"identical": [], "additive": [], "conflict": []}
    for name in shared:
        b = normalize(base_files[name])
        t = normalize(tse_files[name])
        if b == t:
            buckets["identical"].append(name)
        elif b <= t:
            buckets["additive"].append((name, len(t - b)))
        else:
            buckets["conflict"].append((name, len(b - t)))

    base_only = sorted(set(base_files) - set(tse_files))
    tse_only = sorted(set(tse_files) - set(base_files))

    print("shared classes: %d" % len(shared))
    print("  identical: %d" % len(buckets["identical"]))
    print("  additive : %d" % len(buckets["additive"]))
    print("  conflict : %d" % len(buckets["conflict"]))
    print("base-only  : %d" % len(base_only))
    print("tse-only   : %d" % len(tse_only))
    print()

    print("== additive (merge; (+N) = TSE-only lines) ==")
    for name, n in sorted(buckets["additive"], key=lambda x: -x[1]):
        print("  +%-5d %s" % (n, name))
    print()
    print("== conflict (~N = lines TSE lacks) ==")
    for name, n in sorted(buckets["conflict"], key=lambda x: -x[1]):
        print("  ~%-5d %s" % (n, name))
    print()
    print("== identical ==")
    print("  " + " ".join(buckets["identical"]))
    print()
    print("== tse-only ==")
    print("  " + " ".join(tse_only))
    print()
    print("== base-only ==")
    print("  " + " ".join(base_only))


if __name__ == "__main__":
    main()
