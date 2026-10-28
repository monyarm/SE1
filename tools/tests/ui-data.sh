#!/usr/bin/env bash
# The shipped UI data is consistent: map paths lead to named locations, every HUD
# preset has its layout script, and each HUD preset names every texture key the
# renderer asks for (a missing key or a doubled backslash silently drops a widget).
. "$(dirname "$0")/common.sh"
for f in "$SE1_ROOT"/games/Sam1/*/ui/hud/*.toml; do
  [ -f "${f%.toml}.lua" ] || fail "$f has no ${f%.toml}.lua"
done
python3 - "$SE1_ROOT" <<'PYEOF'
import sys, glob, tomllib, re, os
root = sys.argv[1]
bad = []
for f in sorted(glob.glob(root + "/games/Sam1/*/ui/map/*.toml")):
    locs = tomllib.load(open(f, "rb")).get("locations", [])
    names = [l.get("name") for l in locs]
    if len(set(names)) != len(names): bad.append(f"{f}: duplicate location names")
    for l in locs:
        for p in l.get("paths", []):
            if p.get("to") not in names: bad.append(f"{f}: {l.get('name')} -> unknown '{p.get('to')}'")
# One renderer serves every game. Keys it loads with HUD_LoadPresetTexture are
# required in every preset; HUD_LoadOptionalTexture ones are art only some games
# ship, and `[layout.armor] icons` names the armor keys.
hud = open(os.path.join(root, "Sources/Entities/Common/HUD.cpp")).read()
required = set(re.findall(r'HUD_LoadPresetTexture\(_a?to[A-Za-z0-9_\[\]]+,\s*up,\s*"([^"]+)"\)', hud))
required.discard("armor")   # only the fallback when a preset has no icons list
for preset in ("games/Sam1/TFE/ui/hud/TFE.toml", "games/Sam1/TSE/ui/hud/TSE.toml"):
    toml = open(os.path.join(root, preset)).read()
    m = re.search(r"^\[textures\]\n(.*?)(?=^\[|\Z)", toml, re.M | re.S)
    have = dict(re.findall(r"^(\w+)\s*=\s*'([^']*)'", m.group(1) if m else "", re.M))
    # `pattern` derives every key the preset does not list
    derived = have.pop("pattern", None) is not None
    m = re.search(r"^\[layout\.armor\][^\[]*?^icons\s*=\s*\[([^\]]*)\]", toml, re.M | re.S)
    icons = set(re.findall(r'"([^"]+)"', m.group(1))) if m else {"armor"}
    missing = [] if derived else sorted((required | icons) - set(have))
    if missing: bad.append("%s: preset lacks keys %s" % (preset, missing))
    for k, v in sorted(have.items()):
        if '\\\\' in v: bad.append("%s: key '%s' has a doubled backslash: %s" % (preset, k, v))
if bad:
    print("FAIL ui data:\n  " + "\n  ".join(bad)); sys.exit(1)
PYEOF
