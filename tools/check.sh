#!/usr/bin/env bash
# Build the SE1 unified tree and run its tests (CTest). Exit non-zero on the first
# failure (never silently skip a missing build environment).
#
# One configure emits BOTH games' module sets; this script asserts that, then runs
# ctest: the lint, source and self-check tests, and the smoke, demo and save runs
# against the installed games when available (skip those with --no-smoke).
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

# --- The tests (tools/tests/, registered in Sources/CMakeLists.txt) ----------
# --no-smoke leaves out the runs against the installed games (label `data`); without
# SE1_TFE_DATA / SE1_TSE_DATA they skip anyway.
CTEST_ARGS="--output-on-failure"
[ "$RUN_SMOKE" = 1 ] || CTEST_ARGS="$CTEST_ARGS -LE data"
(cd "$BUILD" && ctest $CTEST_ARGS) || die "tests failed (see above; rerun one with: cd $BUILD && ctest -R <name> -V)"

echo "all checks passed"
