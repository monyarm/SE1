#!/usr/bin/env python3
"""What a test demo exercised, from its behaviour records (tools/record-demo.sh).

    tools/demo-hits.py tools/demos/se1-tse.dem

Prints the number of records, the player's kills and health at the end, and for each
weapon the player held, the enemies it damaged (from the records' `dmg` lines). A
weapon with no enemies listed never hit one: re-record or change the arena.
"""
import re
import sys

data = open(sys.argv[1], "rb").read().decode("latin1")
records = [m.group(1) for m in re.finditer(r"DBEH....(Player#0.*?)(?=DTCK|DEND)", data, re.S)]
if not records:
    sys.exit("no behaviour records in %s" % sys.argv[1])
hits = {}
for m in re.finditer(r"dmg [\d.]+ Player#0 w(\d+) -> (\w+)#\d+ t\d+ [\d.]+", data):
    hits.setdefault(int(m.group(1)), set()).add(m.group(2))
last = records[-1].split("\n")[0]
print("records %d, kills %s, player health %s" % (len(records),
      re.search(r" k(\d+)", last).group(1), re.search(r" hp(-?[\d.]+)", last).group(1)))
for w in sorted({int(w) for w in re.findall(r"Player#0 [^\n]* w(\d+)", data)}):
    enemies = sorted(hits.get(w, set()) - {"Player", "Projectile"})
    print("weapon %2d: %s" % (w, ", ".join(enemies) if enemies else "NO HITS"))
