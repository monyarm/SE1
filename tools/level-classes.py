#!/usr/bin/env python3
"""List the entity classes the retail levels place, into tools/level-classes.txt.

A .wld is the same world-state stream as a save: its placed entities are stored with
their properties and state stacks, so these classes (and every base class of theirs,
see golden-ids.py) keep their serializer IDs frozen. Levels name classes by their
.ecl file in the stream dictionary; ECL names are the .es names, lowercased here.

    tools/level-classes.py [install ...]   (default: $SE1_TFE_DATA $SE1_TSE_DATA)

Needs the retail installs; the output is checked in so the gate doesn't.
"""
import os
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAT = re.compile(rb"Classes[\\/]+([A-Za-z0-9_]+)\.ecl", re.I)


def scan(roots):
    found, worlds = set(), 0
    for root in roots:
        for dp, _, files in os.walk(root):
            for f in files:
                p = os.path.join(dp, f)
                if f.lower().endswith(".wld"):
                    data = [open(p, "rb").read()]
                elif f.lower().endswith(".gro"):
                    z = zipfile.ZipFile(p)
                    data = [z.read(i) for i in z.infolist() if i.filename.lower().endswith(".wld")]
                else:
                    continue
                for d in data:
                    worlds += 1
                    found |= {m.group(1).decode().lower() for m in PAT.finditer(d)}
    return found, worlds


def main():
    roots = sys.argv[1:] or [os.environ[v] for v in ("SE1_TFE_DATA", "SE1_TSE_DATA") if os.environ.get(v)]
    if not roots:
        sys.exit("level-classes.py: no installs given (and SE1_TFE_DATA/SE1_TSE_DATA unset)")
    found, worlds = scan(roots)
    out = ROOT / "tools" / "level-classes.txt"
    out.write_text("# entity classes placed by the retail levels (tools/level-classes.py, %d worlds)\n" % worlds
                   + "".join(c + "\n" for c in sorted(found)))
    print("%d classes from %d worlds -> %s" % (len(found), worlds, out))


if __name__ == "__main__":
    main()
