#!/usr/bin/env bash
# The generic Linux tarball: SE1, the tools, the editors and their libraries in the
# Unix layout (bin/, lib/se1/, share/se1/games/), with assimp and what it needs
# bundled so one archive runs on every distribution. Built with plain CMake, for the
# oldest still-supported Debian: the Makefiles, since the link line passes
# -rpath,$ORIGIN, which Ninja's shell would empty. Nothing in it is newer than that
# distribution's glibc.
#   tarball.sh <output dir> [<build dir>]
# The second argument reuses a CMake tree (debrpm.sh builds from the same one).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
ID="$("$ROOT/packaging/build-id.sh")"
NAME="SE1-$ID-linux-$(uname -m)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
BUILD="${2:-$WORK/build}"
PKG="$WORK/$NAME"

cmake -S "$ROOT" -B "$BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DLOCAL_INSTALL=ON \
  -DSE1_NATIVE_CPU=OFF \
  -DSE1_PARTS='engine;game;exe;tools;editors' \
  -DSE1_EDITORS_REQUIRED=ON \
  -DwxWidgets_CONFIG_EXECUTABLE="${WX_PREFIX:-/opt/wx}/bin/wx-config" \
  ${SE1_CMAKE_FLAGS:-}
cmake --build "$BUILD" -j"$(nproc)"

SE1_STRIP=1 SE1_BUNDLE_ASSIMP=1 "$ROOT/packaging/install.sh" "$BUILD" "$PKG" "" "$ID"

"$ROOT/packaging/linux/notices.sh" "$PKG/share/doc/se1" "$PKG/share/licenses/se1" \
  "$PKG"/lib/se1/lib*.so*

tar -C "$WORK" -czf "$OUT/$NAME.tar.gz" "$NAME"
echo "$OUT/$NAME.tar.gz"
