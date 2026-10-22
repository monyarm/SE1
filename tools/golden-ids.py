#!/usr/bin/env python3
"""Golden serializer-ID gate for SE1 entity classes.

Dumps the serialization-critical identity of every compiled entity class and, in
check mode, fails if any baseline row vanished (additions are allowed).

Rows (tab-separated, sorted):
    class <Class> <classID> <Base>
    prop  <Class> <classID> <propNum> <Type>
    state <Class> 0x<code>

Class IDs, property IDs (classID<<8 | propNum) and state/event codes are baked
into worlds, savegames and network traffic. A changed row means saved content
would break. Only *additions* are safe.

Classes in tools/runtime-classes.txt (only created at runtime, never placed by a
level) are not frozen: original saves and demos are unsupported, and levels can't hold
them. Everything else stays frozen, levels' classes and their bases above all
(tools/level-classes.txt lists what the retail levels place).

Usage:
    tools/golden-ids.py dump  [file]        # write the table (default: stdout)
    tools/golden-ids.py check <baseline>    # fail if a baseline row changed

A deliberate refactor (e.g. a reviewed reparenting) may update the baseline by
re-running `dump` and committing the change with its justification.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Real entity layers + engine entity classes (EntitiesMP/ is legacy, excluded).
ROOTS = ["Sources/Engine/Classes", "Sources/Entities", "Sources/Entities/Sam1"]

RE_CLASSDEF = re.compile(
    r"ENTITY_CLASSDEFINITION\(\s*(\w+)\s*,\s*(\w+)\s*,.*?(0x[0-9a-fA-F]+|\d+)\s*\)\s*;")
RE_ENTITYCLASS = re.compile(r"#define\s+ENTITYCLASS\s+(\w+)")
RE_PROP = re.compile(
    r"CEntityProperty\(\s*CEntityProperty::EPT_(\w+)\s*,\s*[^,]*,\s*"
    r"\(0x([0-9a-fA-F]+)<<8\)\+(\d+)")
RE_HANDLER = re.compile(
    r"\{\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*[^,]+,\s*"
    r"CEntity::pEventHandler\(&(\w+)::\s*(\w+)\)")


def collect():
    lines = set()
    for root in ROOTS:
        base = ROOT / root
        if not base.is_dir():
            continue
        for th in sorted(base.rglob("*_tables.h")):
            text = th.read_text(errors="replace")
            m = RE_ENTITYCLASS.search(text)
            name = m.group(1) if m else None
            cd = RE_CLASSDEF.search(text)
            if cd:
                cls, bcls, cid = cd.group(1), cd.group(2), cd.group(3)
                if not cid.startswith("0x"):
                    cid = "0x%08x" % int(cid)
                lines.add("class\t%s\t%s\t%s" % (cls, cid, bcls))
                name = cls
            if name is None:
                continue
            for ptype, cid, num in RE_PROP.findall(text):
                lines.add("prop\t%s\t0x%s\t%s\t%s" % (name, cid, num, ptype))
            for code, cls, handler in RE_HANDLER.findall(text):
                if not code.startswith("0x"):
                    code = "0x%08x" % int(code)
                # the procedure (and handler index) a code runs, so renumbering fails too
                name = re.sub(r"^H0x[0-9a-fA-F]+_", "", handler)
                lines.add("state\t%s\t%s\t%s" % (cls, code, name))
    return lines


# Property numbers retired on purpose: the data moved out of properties (an entity's
# Read_t loads old saves and levels through CEntity::GetRetiredProperty). They may
# vanish from the baseline, and must never be declared again with another meaning.
RETIRED = {
    # ammo counts/maximums, now ammo.lua types (`old_save` maps them)
    ("CPlayerWeapons", n) for n in range(40, 56)
} | {
    # AmmoPack per-type amounts, now ammo.lua types (`old_pack` maps them)
    ("CAmmoPack", n) for n in range(10, 18)
}


# Procedures removed on purpose: their state codes stay reserved (`retired N Target;`
# in the .es), so the codes after them keep their meaning; their rows may vanish.
RETIRED_PROCEDURES = {
    ("CPlayerWeapons", "FireSingleShotgun"),   # the single shotgun is weapons.lua data
    ("CPlayerWeapons", "FireRocketLauncher"),  # the rocket launcher too
    ("CPlayerWeapons", "FireGrenadeLauncher"),  # and the grenade launcher
    ("CPlayerWeapons", "FireDoubleShotgun"),
    ("CPlayerWeapons", "FireTommyGun"),
    ("CPlayerWeapons", "TommyGunStart"),
    ("CPlayerWeapons", "TommyGunStop"),
    ("CPlayerWeapons", "FireLaser"),
    ("CPlayerWeapons", "SwingKnife"),
    ("CPlayerWeapons", "FireSniper"),
    ("CPlayerWeapons", "FlamerStart"),
    ("CPlayerWeapons", "FlamerFire"),
    ("CPlayerWeapons", "FlamerStop"),
    ("CPlayerWeapons", "ChainsawFire"),
    ("CPlayerWeapons", "ChainsawBringUp"),
    ("CPlayerWeapons", "CannonFireStart"),
    ("CPlayerWeapons", "FireColt"),
    ("CPlayerWeapons", "ReloadColt"),
    ("CPlayerWeapons", "FireDoubleColt"),
    ("CPlayerWeapons", "ReloadDoubleColt"),
}


def runtime_classes(rows):
    """The classes of tools/runtime-classes.txt, and an error if one of them is placed by
    a retail level (tools/level-classes.txt) or is a base of a frozen class: its
    properties and states are stored inside every placed entity of the derived class."""
    def names(f):
        return {l.strip() for l in (ROOT / "tools" / f).read_text().splitlines()
                if l.strip() and not l.startswith("#")}
    runtime = names("runtime-classes.txt")
    placed = names("level-classes.txt")
    base = {f[1]: f[3] for f in (r.split("\t") for r in rows) if f[0] == "class"}
    for c in sorted(runtime):
        if c[1:].lower() in placed:
            return runtime, "%s is placed by a retail level" % c
        for d in base:
            b = base.get(d)
            while b is not None and d not in runtime:
                if b == c:
                    return runtime, "%s is a base of frozen class %s" % (c, d)
                b = base.get(b)
    return runtime, None


def retired(row):
    f = row.split("\t")
    if f[0] == "prop":
        return (f[1], int(f[3])) in RETIRED
    if f[0] == "state" and len(f) > 3:
        return (f[1], re.sub(r"_\d+$", "", f[3])) in RETIRED_PROCEDURES
    return False


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "dump"
    if mode == "dump":
        out = "\n".join(sorted(collect())) + "\n"
        if len(sys.argv) > 2:
            Path(sys.argv[2]).write_text(out)
            print("wrote %d rows to %s" % (len(collect()), sys.argv[2]))
        else:
            sys.stdout.write(out)
        return 0
    if mode == "check":
        if len(sys.argv) < 3:
            sys.stderr.write("usage: golden-ids.py check <baseline>\n")
            return 2
        baseline = set(Path(sys.argv[2]).read_text().splitlines())
        current = collect()
        reused = sorted(r for r in current if retired(r) and r.startswith("prop"))
        if reused:
            sys.stderr.write("FAIL: retired property number(s) declared again:\n")
            for row in reused:
                sys.stderr.write("  - " + row + "\n")
            return 1
        runtime, err = runtime_classes(baseline | current)
        if err:
            sys.stderr.write("FAIL: tools/runtime-classes.txt: " + err + "\n")
            return 1
        missing = sorted(r for r in baseline - current if not retired(r) and r.split("\t")[1] not in runtime)
        added = sorted(current - baseline)
        if missing:
            sys.stderr.write(
                "FAIL: %d baseline serializer ID(s) changed or vanished:\n"
                % len(missing))
            for row in missing:
                sys.stderr.write("  - " + row + "\n")
            sys.stderr.write(
                "  (if intentional and reviewed, re-dump the baseline)\n")
            return 1
        print("OK: no baseline ID changed (%d added; %d runtime classes not frozen)" % (len(added), len(runtime)))
        return 0
    sys.stderr.write("unknown mode '%s'\n" % mode)
    return 2


if __name__ == "__main__":
    sys.exit(main())
