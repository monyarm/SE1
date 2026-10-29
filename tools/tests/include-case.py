#!/usr/bin/env python3
"""Every #include names its file with the file's own case, and with forward slashes.

A checkout on a case-insensitive file system (macOS, Windows, an ext4 casefold
directory) finds "Foo.h" for foo.h, so only a case-sensitive build (the Nix sandbox,
CI) would notice. Each path is resolved one component at a time against the real
directory listing, so this check gives the same answer on either kind of file system.

    include-case.py <Sources dir>

Not checked: vendored code (External/) and the MFC sources not ported yet (SKIP).
"""
import os, re, sys

SKIP = {"External", "Tools/EngineGui", "Tools/GameGUIMP", "Tools/WorldEditor"}
# where includes are looked up after the including file's own directory
BASES = ["", "Tools", "Entities/ModelHeaders", "Game"]
EXTS = (".c", ".cpp", ".h", ".hpp", ".inl", ".y", ".l", ".es")

root = os.path.abspath(sys.argv[1])
listing = {}

def names(d):
    if d not in listing:
        try:
            listing[d] = os.listdir(d)
        except OSError:
            listing[d] = []
    return listing[d]

def resolve(base, rel):
    """'exact', 'case' (found only by ignoring case) or None"""
    d, how = base, "exact"
    for part in rel.split("/"):
        if part in ("", "."):
            continue
        if part == "..":
            d = os.path.dirname(d)
            continue
        entries = names(d)
        if part in entries:
            d = os.path.join(d, part)
            continue
        lower = [e for e in entries if e.lower() == part.lower()]
        if not lower:
            return None
        d, how = os.path.join(d, lower[0]), "case"
    return how

problems = []
for dirpath, dirnames, filenames in os.walk(root):
    rel_dir = os.path.relpath(dirpath, root).replace(os.sep, "/")
    if rel_dir in SKIP:
        dirnames[:] = []
        continue
    dirnames[:] = [d for d in dirnames if (rel_dir + "/" + d).lstrip("./") not in SKIP]
    for fn in filenames:
        if not fn.endswith(EXTS):
            continue
        path = os.path.join(dirpath, fn)
        with open(path, errors="ignore") as f:
            for n, line in enumerate(f, 1):
                m = re.match(r'\s*#\s*include\s*([<"])([^>"]+)[>"]', line)
                if not m:
                    continue
                inc = m.group(2)
                where = "%s:%d: %s" % (os.path.relpath(path, root), n, inc)
                if "\\" in inc:
                    problems.append(where + " (use '/')")
                    inc = inc.replace("\\", "/")
                bases = ([dirpath] if m.group(1) == '"' else []) + [os.path.join(root, b) for b in BASES]
                results = [resolve(b, inc) for b in bases]
                if "exact" not in results and "case" in results:
                    problems.append(where + " (the file's case differs)")

for p in problems:
    print(p)
sys.exit(1 if problems else 0)
