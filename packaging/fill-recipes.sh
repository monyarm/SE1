#!/usr/bin/env bash
# The distribution recipes for a release, with its version and checksums filled in,
# ready to submit (AUR, a Gentoo overlay, the BSD ports trees, a Homebrew tap, a Scoop
# bucket): the source archive's checksum for the source recipes, the .dmg's for the
# cask, the Windows zip's for the Scoop manifest. The BSD ports still take their
# trees' own `makesum`.
#   fill-recipes.sh <version> <release assets dir> <output dir>
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
V="$1"; ASSETS="$2"; OUT="$3"
sha() { sha256sum "$1" | cut -d' ' -f1; }
mkdir -p "$OUT"
curl -fsSLo "$OUT/source.tar.gz" "https://github.com/monyarm/SE1/archive/refs/tags/v$V.tar.gz"
SRC="$(sha "$OUT/source.tar.gz")"; rm "$OUT/source.tar.gz"
DMG="$(sha "$ASSETS/SE1-$V-macos-universal.dmg")"
ZIP="$(sha "$ASSETS/SE1-$V-windows-x86_64.zip")"

cp -r "$ROOT/packaging/arch" "$ROOT/packaging/gentoo" "$ROOT/packaging/freebsd" \
  "$ROOT/packaging/openbsd" "$ROOT/packaging/netbsd" "$ROOT/packaging/homebrew" \
  "$ROOT/packaging/scoop" "$OUT/"
sed -i "s/@VERSION@/$V/g; s/@SHA256@/$SRC/g" "$OUT/arch/se1/PKGBUILD"
sed -i "s/@VERSION@/$V/g" "$OUT/freebsd/games/se1/Makefile" "$OUT/openbsd/games/se1/Makefile" \
  "$OUT/netbsd/games/se1/Makefile"
sed -i "s/@VERSION@/$V/g; s/@SHA256@/$DMG/g" "$OUT/homebrew/se1.rb"
sed -i "s/@VERSION@/$V/g; s/@SHA256@/$ZIP/g" "$OUT/scoop/se1.json"
mv "$OUT/gentoo/games-engines/se1/se1-9999.ebuild" "$OUT/gentoo/games-engines/se1/se1-$V.ebuild"
cp "$ROOT/packaging/gentoo/games-engines/se1/se1-9999.ebuild" "$OUT/gentoo/games-engines/se1/"
