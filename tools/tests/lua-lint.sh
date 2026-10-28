#!/usr/bin/env bash
# Shipped scripts are formatted (stylua.toml), lint-clean (.luacheckrc), and use no
# `goto`: they run on LuaJIT and PUC Lua 5.1, and 5.1 has no goto.
. "$(dirname "$0")/common.sh"
for tool in stylua luacheck; do
  command -v "$tool" >/dev/null 2>&1 || fail "$tool not found (nix profile add nixpkgs#stylua nixpkgs#lua51Packages.luacheck)"
done
cd "$SE1_ROOT"
stylua --check games >"$OUT" 2>&1 || fail "Lua formatting (run: stylua games)"
luacheck --no-color -q games >"$OUT" 2>&1 || fail "luacheck"
python3 - games <<'PYEOF'
import re, sys, pathlib
bad = []
for f in sorted(pathlib.Path(sys.argv[1]).rglob("*.lua")):
    for n, line in enumerate(f.read_text().splitlines(), 1):
        code = line.split("--", 1)[0]
        if re.search(r"(?<![\w.])goto\s+[A-Za-z_]\w*\s*($|;|\s)", code):
            bad.append(f"{f}:{n}: {line.strip()}")
if bad:
    print("FAIL goto in a shipped script (PUC Lua 5.1 has no goto):\n  " + "\n  ".join(bad)); sys.exit(1)
PYEOF
