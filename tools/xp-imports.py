#!/usr/bin/env python3
"""Windows XP import gate for the XP package's DLLs and programs.

Windows resolves a program's imports when it loads it, before main() runs, and
Windows XP has no control over which functions it provides: one function from
Windows 7 there and the program does not start at all (that is how mcfgthread's
GetLogicalProcessorInformationEx kept the XP zip from starting).

This dumps every import of every *.exe/*.dll in a directory from a DLL that is
*not* shipped in that directory (the ones Windows has to provide), as sorted
"dll<TAB>symbol" rows, and in check mode fails on a row the reviewed baseline
does not have. Imports only ever get added after checking that Windows XP
exports them (its export lists are in the wine or mingw-w64 headers); a row that
went away is reported but allowed, since fewer imports never hurt.

Usage:
    tools/xp-imports.py dump  <dir>                 # write the table (stdout)
    tools/xp-imports.py check <dir> <baseline>      # fail on unknown imports

Needs objdump (binutils), which reads PE files on any host.
"""
import os
import re
import subprocess
import sys

# a member line looks like "\t00013248  <none>  000e  _Unwind_Resume": the hint,
# then the name or "<none>" (an import by ordinal), then the thunk, then the symbol
RE_SYMBOL = re.compile(r"^\s+[0-9a-f]{8}\s+(?:<none>|[0-9]+)\s+[0-9a-f]{4}\s+(\S+)\s*$")


def imports_of(path):
    """The (dll, symbol) pairs a PE file imports, by DLL name as printed."""
    out = subprocess.run(["objdump", "-p", path], capture_output=True, text=True).stdout
    # objdump prints the imports after "The Import Tables" and the exports after
    # "The Export Tables"; only the first region counts
    start = out.find("The Import Tables")
    if start < 0:
        return []
    end = out.find("The Export Tables", start)
    body = out[start:end if end > start else len(out)]

    pairs = []
    dll = None
    for line in body.splitlines():
        name = line.strip()
        if name.startswith("DLL Name:"):
            dll = name.split(":", 1)[1].strip()
            continue
        if dll is None:
            continue
        m = RE_SYMBOL.match(line)
        if m:
            pairs.append((dll, m.group(1)))
    return pairs


def system_imports(directory):
    """The imports the system provides, as sorted (dll, symbol) pairs."""
    DLLS = (".exe", ".dll")
    paths = []
    for name in sorted(os.listdir(directory)):
        if name.lower().endswith(DLLS):
            paths.append(os.path.join(directory, name))
    if not paths:
        sys.exit(f"xp-imports: no .exe or .dll in '{directory}'")

    # a DLL beside the program is ours: nothing to check Windows for
    shipped = {os.path.basename(p).lower() for p in paths}
    found = set()
    for p in paths:
        for dll, symbol in imports_of(p):
            if dll.lower() not in shipped:
                found.add((dll.lower(), symbol))
    return sorted(found)


def read_baseline(path):
    rows = set()
    with open(path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            dll, _, symbol = line.partition("\t")
            rows.add((dll, symbol))
    return rows


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__.strip().splitlines()[-1].strip())
    mode, directory = argv[1], argv[2]
    rows = system_imports(directory)

    if mode == "dump":
        for dll, symbol in rows:
            print(f"{dll}\t{symbol}")
        return 0

    if mode != "check" or len(argv) < 4:
        sys.exit(__doc__.strip().splitlines()[-1].strip())
    known = read_baseline(argv[3])

    unknown = [r for r in rows if r not in known]
    if unknown:
        print(f"xp-imports: {len(unknown)} import(s) Windows XP may not have:")
        for dll, symbol in unknown:
            print(f"  {dll}\t{symbol}")
        print("(check that Windows XP exports them, then add them to the baseline)")
        return 1

    stale = len([r for r in known if r not in set(rows)])
    print(f"xp-imports: {len(rows)} system imports, all reviewed ({stale} baseline rows gone)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
