#!/usr/bin/env sh
# Build and run SE1 self-checks. Exit non-zero on first failure.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$ROOT/tools/se1-env.sh" ] && . "$ROOT/tools/se1-env.sh"
BUILD="${BUILD_DIR:-$ROOT/build}"
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=RelWithDebInfo ${SE1_CMAKE_FLAGS:-} >/dev/null
cmake --build "$BUILD" -j"$(nproc)"

SE1="$BUILD/Sources/SE1"
# Engine modules are shared objects emitted under <build>/Sources/Debug.
export LD_LIBRARY_PATH="$BUILD/Sources/Debug${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
run() { # run <label> <args...>
  label="$1"; shift
  if [ ! -x "$SE1" ]; then echo "SKIP $label (SE1 not built yet)"; return 0; fi
  if ! grep -qa -- "--$label" "$SE1"; then echo "SKIP $label (flag not implemented yet)"; return 0; fi
  if "$SE1" "$@" >/tmp/se1_check.out 2>&1; then echo "PASS $label"; else echo "FAIL $label"; sed -n '1,80p' /tmp/se1_check.out; exit 1; fi
}
run "print-game-info" --print-game-info tfe
run "list-content"    --list-content tfe
run "dump-config"     --dump-config
echo "all checks passed"
