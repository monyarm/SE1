#!/usr/bin/env bash
# Installs a CMake build the way packaging/ wants it, in the Unix layout:
#   <prefix>/bin/                 SE1, its tools and editors
#   <prefix>/lib/se1/             the engine, game modules and shared libraries
#   <prefix>/share/se1/games/     the game profiles and their scripts
#   <prefix>/share/applications/  a desktop file per program
#   <prefix>/share/metainfo/      the AppStream file
#   <prefix>/share/icons/hicolor/scalable/apps/
#   <prefix>/share/licenses/se1/  LICENSE.md and the licences it names
#   <prefix>/share/doc/se1/       README.md
#   install.sh <build dir> <DESTDIR> <prefix> <version>
# DESTDIR is the staging root; PREFIX is where the package goes when installed
# ("" for an archive root, /usr for a distribution package). CMake installs the
# programs and libraries into that layout itself; this adds the game data and the
# files that come from the repository rather than the build.
# Environment:
#   SE1_STRIP=1          strip the programs and libraries (the tarball and the
#                        .deb/.rpm set it; the distribution recipes do not)
#   SE1_BUNDLE_ASSIMP=1  also ship assimp and what it needs in lib/se1/, with
#                        RPATH $ORIGIN (needs patchelf): its soname differs
#                        between distributions, so the self-contained packages
#                        carry it; distributions use their own.
# The build is configured with -DLOCAL_INSTALL=ON -DSE1_NATIVE_CPU=OFF.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$1"; DESTDIR="$2"; PREFIX="$3"; VERSION="$4"
D="${DESTDIR:?the DESTDIR to install into (not /)}"
BIN="$D$PREFIX/bin"
LIB="$D$PREFIX/lib/se1"

# (the static libraries and the unit tests are installed too, and shipped by
# nobody: archives and packages carry bin/, lib/se1/ and share/)
strip=()
[ "${SE1_STRIP:-}" = 1 ] && strip=(--strip)
cmake --install "$BUILD" --prefix "$D$PREFIX" "${strip[@]}"
# (the unit test program and the static Lua library are installed too, and are for
# the build tree, not for a package)
rm -rf "${D:?}$PREFIX/tests"
rm -f "$D$PREFIX"/lib/*.a
rmdir "$D$PREFIX/lib" 2>/dev/null || true

mkdir -p "$D$PREFIX/share/se1" "$D$PREFIX/share/applications" "$D$PREFIX/share/metainfo" \
  "$D$PREFIX/share/icons/hicolor/scalable/apps" "$D$PREFIX/share/licenses/se1" \
  "$D$PREFIX/share/doc/se1"
rm -rf "${D:?}$PREFIX/share/se1/games"
cp -r "$ROOT/games" "$D$PREFIX/share/se1/games"
for f in "$ROOT"/packaging/linux/io.github.monyarm.SE1*.desktop; do
  exe="$(sed -n 's/^Exec=\([^ ]*\).*/\1/p' "$f")"
  if [ -e "$BIN/$exe" ]; then cp "$f" "$D$PREFIX/share/applications/"; fi
done
"$ROOT/packaging/linux/metainfo.sh" "$D$PREFIX/share/metainfo/io.github.monyarm.SE1.metainfo.xml" "$VERSION"
cp "$ROOT/packaging/linux/io.github.monyarm.SE1.svg" "$D$PREFIX/share/icons/hicolor/scalable/apps/"
cp "$ROOT/LICENSE.md" "$ROOT"/licenses/* "$D$PREFIX/share/licenses/se1/"
cp "$ROOT/packaging/README.package.md" "$D$PREFIX/share/doc/se1/README.md"

# assimp and what it needs beyond glibc, libstdc++ and zlib
if [ "${SE1_BUNDLE_ASSIMP:-}" = 1 ]; then
  bundle() {
    local lib dep
    for lib in "$@"; do
      [ -e "$LIB/$(basename "$lib")" ] && continue
      cp -L "$lib" "$LIB/"
      # (a copy from a Nix store path is read-only, and patchelf has to write into it)
      chmod u+w "$LIB/$(basename "$lib")"
      # its own dependencies beside it too (an executable's RUNPATH isn't inherited)
      # shellcheck disable=SC2016 # $ORIGIN is for the loader
      patchelf --set-rpath '$ORIGIN' "$LIB/$(basename "$lib")"
      for dep in $(ldd "$lib" | awk '/=> \//{print $3}'); do
        case "$(basename "$dep")" in
          libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*|ld-linux*|libstdc++.so*|libgcc_s.so*|libz.so*) ;;
          *) bundle "$dep" ;;
        esac
      done
    done
  }
  # shellcheck disable=SC2046 # one path per line
  bundle $(ldd "$BIN/Modeler" | awk '/libassimp/{print $3}')
fi
