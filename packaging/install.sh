#!/usr/bin/env bash
# Installs a CMake build the way the distribution recipes in packaging/ want it:
# <prefix>/lib/se1/Bin (SE1, its modules, the tools and editors) with games/ beside
# it, the programs linked into <prefix>/bin, a desktop file per program, the AppStream
# file, the icon, and the licences in <prefix>/share/licenses/se1.
#   install.sh <build dir> <DESTDIR> <prefix> <version>
# The build is configured with -DLOCAL_INSTALL=ON -DSE1_NATIVE_CPU=OFF.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$1"; DESTDIR="$2"; PREFIX="$3"; VERSION="$4"
APP="$PREFIX/lib/se1"
D="${DESTDIR:?the DESTDIR to install into (not /)}"

cmake --install "$BUILD" --prefix "$D$APP"
# (the unit tests and static libraries aren't for users)
rm -rf "${D:?}$APP/tests" "${D:?}$APP/lib"
cp -r "$ROOT/games" "$D$APP/games"
mkdir -p "$D$PREFIX/bin" "$D$PREFIX/share/applications" "$D$PREFIX/share/metainfo" \
  "$D$PREFIX/share/icons/hicolor/scalable/apps" "$D$PREFIX/share/licenses/se1"
for p in SE1 WorldEditor Modeler SeriousSkaStudio RCon se1-editors; do
  [ -e "$D$APP/Bin/$p" ] && ln -sf "$APP/Bin/$p" "$D$PREFIX/bin/$p"
done
for f in "$ROOT"/packaging/linux/io.github.monyarm.SE1*.desktop; do
  exe="$(sed -n 's/^Exec=\([^ ]*\).*/\1/p' "$f")"
  [ -e "$D$APP/Bin/$exe" ] && cp "$f" "$D$PREFIX/share/applications/"
done
"$ROOT/packaging/linux/metainfo.sh" "$D$PREFIX/share/metainfo/io.github.monyarm.SE1.metainfo.xml" "$VERSION"
cp "$ROOT/packaging/linux/io.github.monyarm.SE1.svg" "$D$PREFIX/share/icons/hicolor/scalable/apps/"
cp "$ROOT/LICENSE.md" "$ROOT"/licenses/* "$D$PREFIX/share/licenses/se1/"
