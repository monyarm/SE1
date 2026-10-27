#!/usr/bin/env bash
# Build the SE1 unified tree and run its self-checks. Exit non-zero on the first
# failure (never silently skip a missing build environment).
#
# One configure emits BOTH games' module sets; this script asserts that and then
# exercises each game's self-check flags. It also smoke-runs both games against
# installed data when available (skip with --no-smoke).
#
# Usage: tools/check.sh [--both-games] [--no-smoke]
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$ROOT/tools/se1-env.sh" ] && . "$ROOT/tools/se1-env.sh"

RUN_SMOKE=1
for arg in "$@"; do
  case "$arg" in
    --both-games) ;;            # both sets are always built now
    --no-smoke)   RUN_SMOKE=0 ;;
    *) echo "unknown option: $arg" >&2; exit 2 ;;
  esac
done

die() { echo "FATAL: $*" >&2; exit 1; }

# Wall-clock bounds so a hung run can't stall the gate forever.
SELF_TIMEOUT="${SE1_CHECK_TIMEOUT:-30}"
SMOKE_TIMEOUT="${SE1_SMOKE_WALL_TIMEOUT:-360}"

# --- Preflight: fail loudly rather than mis-build -------------------------
command -v cmake >/dev/null 2>&1 || die "cmake not found in PATH"
if [ -n "${SE1_NIX_PROFILE:-}" ] && [ ! -d "$SE1_NIX_PROFILE" ]; then
  die "SE1_NIX_PROFILE='$SE1_NIX_PROFILE' does not exist (set it to your toolchain prefix)"
fi

BUILD="${BUILD_DIR:-$ROOT/build}"
echo "== configure+build ($BUILD) =="
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=RelWithDebInfo ${SE1_CMAKE_FLAGS:-} >/dev/null \
  || die "cmake configure failed for $BUILD"
cmake --build "$BUILD" -j"$(nproc 2>/dev/null || echo 2)" || die "build failed"

SE1="$BUILD/Sources/SE1"
[ -x "$SE1" ] || die "no executable at $SE1"
# Engine modules are shared objects emitted under <build>/Sources/Debug.
LIBDIR="$BUILD/Sources/Debug"
export LD_LIBRARY_PATH="$LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

# --- One build must contain BOTH games' module sets -----------------------
echo "== module sets =="
for m in libEntitiesTFE.so libEntitiesTSE.so libGameTFE.so libGameTSE.so libShaders.so; do
  [ -f "$LIBDIR/$m" ] || die "missing module $LIBDIR/$m (both game sets must build)"
  echo "  ok $m"
done

# --- Self-check flags (fail = non-zero exit) ------------------------------
run() { # run <label> <args...>
  label="$1"; shift
  if timeout "$SELF_TIMEOUT" "$SE1" "$@" >/tmp/se1_check.out 2>&1; then echo "PASS $label"; else
    echo "FAIL $label"; sed -n '1,80p' /tmp/se1_check.out; exit 1; fi
}
run "print-game-info tfe" --game tfe --print-game-info
run "print-game-info tse" --game tse --print-game-info
run "list-content tfe"    --game tfe --list-content
run "list-content tse"    --game tse --list-content
run "dump-config"         --dump-config
run "lua-selftest"        --lua-selftest

# serializer IDs (class, property and state codes) against the original layout:
# a changed or renumbered one breaks saved games, levels and demos
if python3 "$ROOT/tools/golden-ids.py" check "$ROOT/tools/golden-ids.txt" >/tmp/se1-golden.out 2>&1; then
  echo "PASS serializer IDs: $(tail -1 /tmp/se1-golden.out)"
else
  cat /tmp/se1-golden.out; die "serializer IDs changed (tools/golden-ids.py)"
fi

# Shipped scripts are formatted (stylua.toml) and lint-clean (.luacheckrc).
for tool in stylua luacheck; do
  command -v "$tool" >/dev/null 2>&1 \
    || die "$tool not found (nix profile add nixpkgs#stylua nixpkgs#lua51Packages.luacheck)"
done
stylua --check "$ROOT/games" >/tmp/se1_stylua.out 2>&1 \
  || { echo "FAIL Lua formatting (run: stylua games)"; sed -n '1,40p' /tmp/se1_stylua.out; exit 1; }
luacheck --no-color -q "$ROOT/games" >/tmp/se1_luacheck.out 2>&1 \
  || { echo "FAIL luacheck"; sed -n '1,40p' /tmp/se1_luacheck.out; exit 1; }
echo "PASS Lua scripts formatted and lint-clean"

# Shipped scripts run on LuaJIT and PUC Lua 5.1; LuaJIT accepts `goto <label>`,
# 5.1 doesn't. Only a goto statement counts: comments and names containing goto pass.
python3 - "$ROOT/games" <<'PYEOF' || exit 1
import re, sys, pathlib
bad = []
for f in sorted(pathlib.Path(sys.argv[1]).rglob("*.lua")):
    for n, line in enumerate(f.read_text().splitlines(), 1):
        code = line.split("--", 1)[0]
        if re.search(r"(?<![\w.])goto\s+[A-Za-z_]\w*\s*($|;|\s)", code):
            bad.append(f"{f}:{n}: {line.strip()}")
if bad:
    print("FAIL goto in a shipped script (PUC Lua 5.1 has no goto):\n  " + "\n  ".join(bad)); sys.exit(1)
print("PASS no goto in shipped scripts")
PYEOF

# Unknown --dump-config token must fail like --print-game-info.
echo "== negative checks =="
if timeout "$SELF_TIMEOUT" "$SE1" --dump-config bogus >/tmp/se1_check.out 2>&1; then
  echo "FAIL dump-config bogus (expected non-zero)"; exit 1
else
  grep -q "unknown game 'bogus'" /tmp/se1_check.out \
    || { echo "FAIL dump-config bogus (wrong message)"; sed -n '1,20p' /tmp/se1_check.out; exit 1; }
  echo "PASS dump-config bogus rejected"
fi

# --- No game is special-cased in code ----------------------------------------
# Per-game behaviour comes from game.toml and the presets; comparing the game id
# with a literal brings back the branch the profiles replaced.
echo "== no game-name checks =="
if git -C "$ROOT" grep -n -i -E '(strcmp|stricmp|strcasecmp|==|!=)[^;]*"(tfe|tse)"|"(tfe|tse)"[^;]*(==|!=)' \
     -- 'Sources/*.cpp' 'Sources/*.h' 'Sources/*.es' ':!Sources/External'; then
  echo "FAIL code compares the game id with a game name (use game.toml or a preset)"; exit 1
fi
echo "PASS no game-name checks in Sources/"

# --- UI appearance presets resolve ------------------------------------------
# Every screen must resolve to a shipped preset, and TSE must inherit TFE's via
# the fallbacks list (so it can offer both schemes).
echo "== ui presets =="
for game in tfe tse; do
  timeout "$SELF_TIMEOUT" "$SE1" --game "$game" --dump-config >/tmp/se1_ui.out 2>&1 \
    || { echo "FAIL dump-config $game"; sed -n '1,40p' /tmp/se1_ui.out; exit 1; }
  for screen in hud console netricsa loading map menu credits; do
    grep -qE "^ui\.$screen: selected=[A-Za-z0-9_-]+ available=" /tmp/se1_ui.out \
      || { echo "FAIL ui.$screen unresolved for $game"; grep "^ui\." /tmp/se1_ui.out; exit 1; }
    grep -qE "^ui\.$screen: selected=[^ <]" /tmp/se1_ui.out \
      || { echo "FAIL ui.$screen has no default preset for $game"; exit 1; }
  done
done
grep -q "^ui.hud: selected=.*available=.*TFE" /tmp/se1_ui.out \
  || { echo "FAIL tse does not inherit the tfe ui presets"; grep "^ui\." /tmp/se1_ui.out; exit 1; }
echo "PASS ui presets resolve (tfe + tse, tse inherits tfe)"

# Map paths lead to locations by name; a misspelt name would just drop the path.
python3 - "$ROOT" <<'PYEOF' || exit 1
import sys, glob, tomllib
bad = []
for f in sorted(glob.glob(sys.argv[1] + "/games/Sam1/*/ui/map/*.toml")):
    locs = tomllib.load(open(f, "rb")).get("locations", [])
    names = [l.get("name") for l in locs]
    if len(set(names)) != len(names): bad.append(f"{f}: duplicate location names")
    for l in locs:
        for p in l.get("paths", []):
            if p.get("to") not in names: bad.append(f"{f}: {l.get('name')} -> unknown '{p.get('to')}'")
    print(f"PASS {f.split('/games/')[1]}: {len(locs)} locations, paths resolve" if not bad else "", end="")
    print()
if bad:
    print("FAIL map paths:\n  " + "\n  ".join(bad)); sys.exit(1)
PYEOF

# A HUD preset's layout is its script; one without it draws no HUD.
for f in "$ROOT"/games/Sam1/*/ui/hud/*.toml; do
  [ -f "${f%.toml}.lua" ] || { echo "FAIL $f has no ${f%.toml}.lua"; exit 1; }
done
echo "PASS every HUD preset has its script"

# The HUD asks its preset for textures by key. A key the preset lacks, or a path
# with a doubled backslash (TOML literal strings do not unescape), silently leaves
# HUD widgets unloaded - so assert the key sets match instead of finding out in
# game.
python3 - "$ROOT" <<'PYEOF' || exit 1
import re, sys, os
root = sys.argv[1]
# One renderer serves every game. Keys it loads with HUD_LoadPresetTexture are
# required in every preset; HUD_LoadOptionalTexture ones (sniper, powerups, ...) are
# art only some games ship, and `[layout.armor] icons` names the armor keys.
hud = open(os.path.join(root, "Sources/Entities/Common/HUD.cpp")).read()
required = set(re.findall(r'HUD_LoadPresetTexture\(_a?to[A-Za-z0-9_\[\]]+,\s*up,\s*"([^"]+)"\)', hud))
optional = set(re.findall(r'HUD_LoadOptionalTexture\(_a?to[A-Za-z0-9_\[\]]+,\s*up,\s*"([^"]+)"\)', hud))
required.discard("armor")   # only the fallback when a preset has no icons list
presets = ("games/Sam1/TFE/ui/hud/TFE.toml", "games/Sam1/TSE/ui/hud/TSE.toml")
fail = False
for preset in presets:
    toml = open(os.path.join(root, preset)).read()
    m = re.search(r"^\[textures\]\n(.*?)(?=^\[|\Z)", toml, re.M | re.S)
    have = dict(re.findall(r"^(\w+)\s*=\s*'([^']*)'", m.group(1) if m else "", re.M))
    # `pattern` derives every key the preset does not list, so only a preset
    # without one can be missing a key; the derived files are checked in game.
    derived = have.pop("pattern", None) is not None
    m = re.search(r"^\[layout\.armor\][^\[]*?^icons\s*=\s*\[([^\]]*)\]", toml, re.M | re.S)
    icons = set(re.findall(r'"([^"]+)"', m.group(1))) if m else {"armor"}
    asked = required | icons
    missing = [] if derived else sorted(asked - set(have))
    if missing:
        print("FAIL %s: preset lacks keys %s" % (preset, missing)); fail = True
    for k, v in sorted(have.items()):
        if '\\\\' in v:
            print("FAIL %s: key '%s' has a doubled backslash: %s" % (preset, k, v)); fail = True
    extra = sorted(set(have) - asked - optional)
    if extra:
        print("note %s: %d unused texture keys %s" % (preset, len(extra), extra))
    print("PASS %s: %d listed, %s" % (preset, len(have),
          "the rest from its pattern" if derived else "all %d keys" % len(asked)))
sys.exit(1 if fail else 0)
PYEOF

# --- Smoke-run both games against the same binary -------------------------
if [ "$RUN_SMOKE" = 1 ]; then
  if [ -d "${SE1_TFE_DATA:-}" ] && [ -d "${SE1_TSE_DATA:-}" ]; then
    timeout "$SMOKE_TIMEOUT" bash "$ROOT/tools/smoke.sh" tfe "$SE1" || die "smoke tfe failed or timed out"
    timeout "$SMOKE_TIMEOUT" bash "$ROOT/tools/smoke.sh" tse "$SE1" || die "smoke tse failed or timed out"
    # a save in the middle of a fight loads back as it was (the save check)
    for g in tfe tse; do
      timeout "$SMOKE_TIMEOUT" bash "$ROOT/tools/save-test.sh" "$BUILD" "$g" || die "save test $g failed"
    done
    # our own demos (tools/demos/, recorded on this fork; retail demos desync, see
    # docs/TODO.md "Demo replay fidelity")
    for g in tfe tse; do
      timeout "$SMOKE_TIMEOUT" bash "$ROOT/tools/smoke.sh" "$g" "$SE1" "" "se1-$g" || die "demo smoke $g failed or timed out"
    done
  else
    echo "SKIP smoke (set SE1_TFE_DATA/SE1_TSE_DATA to run both games)"
  fi
fi

echo "all checks passed"
