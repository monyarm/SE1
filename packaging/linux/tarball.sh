#!/usr/bin/env bash
# The generic Linux tarball: plain CMake on an old distro (debian-deps.sh), so it
# runs on that distro's glibc and newer. SE1, its modules, the tools and the
# editors in Bin/ (RPATH $ORIGIN), the shared libraries every distro packages
# from the system (SDL2, zlib, libvorbis, mpg123, LuaJIT, and for the editors
# GTK 3), assimp in Bin/ (its soname differs between distros).
# The editors link wx.sh's static wxWidgets (WX_PREFIX, default /opt/wx).
#   tarball.sh <output dir>      writes SE1-<build id>-linux-<arch>.tar.gz
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mkdir -p "$1" && cd "$1" && pwd)"
ID="$("$ROOT/packaging/build-id.sh")"
NAME="SE1-$ID-linux-$(uname -m)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
PKG="$WORK/$NAME"

# shellcheck disable=SC2086 # SE1_CMAKE_FLAGS is several flags
# (Makefiles: the links pass -rpath,$ORIGIN, which Ninja's shell would empty)
cmake -S "$ROOT" -B "$WORK/build" \
  -DCMAKE_BUILD_TYPE=Release \
  -DLOCAL_INSTALL=ON \
  -DSE1_NATIVE_CPU=OFF \
  -DCMAKE_INSTALL_PREFIX="$PKG" \
  -DSE1_PARTS='engine;game;exe;tools;editors' \
  -DSE1_EDITORS_REQUIRED=ON \
  -DwxWidgets_CONFIG_EXECUTABLE="${WX_PREFIX:-/opt/wx}/bin/wx-config" \
  ${SE1_CMAKE_FLAGS:-}
cmake --build "$WORK/build" -j"$(nproc)"
cmake --install "$WORK/build" --strip

# assimp and what it needs beyond glibc, libstdc++ and zlib
bundle() {
  local lib dep
  for lib in "$@"; do
    [ -e "$PKG/Bin/$(basename "$lib")" ] && continue
    cp -L "$lib" "$PKG/Bin/"
    # its own dependencies beside it too (an executable's RUNPATH isn't inherited)
    # shellcheck disable=SC2016 # $ORIGIN is for the loader
    patchelf --set-rpath '$ORIGIN' "$PKG/Bin/$(basename "$lib")"
    for dep in $(ldd "$lib" | awk '/=> \//{print $3}'); do
      case "$(basename "$dep")" in
        libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*|ld-linux*|libstdc++.so*|libgcc_s.so*|libz.so*) ;;
        *) bundle "$dep" ;;
      esac
    done
  done
}
# shellcheck disable=SC2046 # one path per line
bundle $(ldd "$PKG/Bin/Modeler" | awk '/libassimp/{print $3}')

"$ROOT/packaging/stage.sh" "$PKG"
# shellcheck disable=SC2046 # one path per line
"$ROOT/packaging/linux/notices.sh" "$PKG" $(find "$PKG/Bin" -name 'lib*.so*' ! -name 'libEngine.so' \
  ! -name 'libGame*' ! -name 'libEntities*' ! -name 'libShaders.so')
tar -C "$WORK" -czf "$OUT/$NAME.tar.gz" "$NAME"
echo "$OUT/$NAME.tar.gz"
