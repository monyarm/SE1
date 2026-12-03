#!/usr/bin/env bash
# A .deb and an .rpm of the Linux tarball (tarball.sh, x86_64 only: other CPUs take
# the tarball). Installed in /opt/se1, SE1 and the editors linked into /usr/bin,
# a menu entry each, and the AppStream file. Dependencies: the .deb's from dpkg-shlibdeps (Debian's names,
# which later Debian and Ubuntu releases still provide), the .rpm's by soname
# ("libSDL2-2.0.so.0()(64bit)"), which every RPM distribution provides whatever its
# packages are called. Packed by nfpm.
#   debrpm.sh <tarball> <output dir>
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TARBALL="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
OUT="$(mkdir -p "$2" && cd "$2" && pwd)"
NFPM_VERSION=2.49.0
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"

curl -fsSL "https://github.com/goreleaser/nfpm/releases/download/v$NFPM_VERSION/nfpm_${NFPM_VERSION}_Linux_x86_64.tar.gz" \
  | tar -xzf - nfpm
tar -xzf "$TARBALL"
PKG="$WORK/$(basename "$TARBALL" .tar.gz)"
ID="$("$ROOT/packaging/build-id.sh")"
# 0.2.0-dev-abc1234 -> 0.2.0~dev.abc1234 (sorts before 0.2.0 in dpkg and rpm)
VERSION="$(echo "$ID" | sed 's/-dev-/~dev./; s/-dev$/~dev/')"

ELFS=()
for f in "$PKG"/Bin/*; do file -b "$f" | grep -q ELF && ELFS+=("$f"); done
BUNDLED=" $(cd "$PKG/Bin" && echo *) "

# .deb: dpkg-shlibdeps wants a source package around it, and the bundled libraries'
# own directory to resolve them in
# the packages of the libraries we bundle (assimp's) are not dependencies
EXCLUDE=()
for so in $BUNDLED; do
  for p in $(dpkg -S "*/$so" 2>/dev/null | cut -d: -f1 | sort -u); do EXCLUDE+=("-x$p"); done
done
mkdir -p shlibs/debian && touch shlibs/debian/control
DEPENDS="$(cd shlibs && dpkg-shlibdeps -O -l"$PKG/Bin" --ignore-missing-info "${EXCLUDE[@]}" "${ELFS[@]}" \
  | sed -n 's/^shlibs:Depends=//p')"
# .rpm: every soname the binaries need that the package doesn't carry
REQUIRES="$(for f in "${ELFS[@]}"; do objdump -p "$f" | awk '/NEEDED/{print $2}'; done | sort -u \
  | while read -r so; do case "$BUNDLED" in *" $so "*) ;; *) echo "$so()(64bit)" ;; esac; done)"

"$ROOT/packaging/linux/metainfo.sh" io.github.monyarm.SE1.metainfo.xml "$VERSION"

{
  cat <<YAML
name: se1
arch: amd64
platform: linux
version: "$VERSION"
version_schema: none
maintainer: "SE1 <https://github.com/monyarm/SE1>"
homepage: https://github.com/monyarm/SE1
description: |
  Serious Engine 1, unified: one engine for Serious Sam Classic (The First and
  Second Encounter) and their mods, run from an installed copy of the game.
  Includes the editors (WorldEditor, Modeler, SeriousSkaStudio, RCon).
license: GPL-2.0-only
contents:
  - src: $PKG/
    dst: /opt/se1
    type: tree
YAML
  for b in SE1 WorldEditor Modeler SeriousSkaStudio RCon; do
    printf '  - src: /opt/se1/Bin/%s\n    dst: /usr/bin/%s\n    type: symlink\n' "$b" "$b"
  done
  for d in "$ROOT"/packaging/linux/*.desktop; do
    printf '  - src: %s\n    dst: /usr/share/applications/%s\n' "$d" "$(basename "$d")"
  done
  printf '  - src: %s\n    dst: /usr/share/icons/hicolor/scalable/apps/io.github.monyarm.SE1.svg\n' \
    "$ROOT/packaging/linux/io.github.monyarm.SE1.svg"
  printf '  - src: %s\n    dst: /usr/share/metainfo/io.github.monyarm.SE1.metainfo.xml\n' \
    "$WORK/io.github.monyarm.SE1.metainfo.xml"
  echo "overrides:"
  echo "  deb:"
  echo "    depends:"
  echo "$DEPENDS" | tr ',' '\n' | sed 's/^ *//; /^$/d; s/.*/      - "&"/'
  echo "  rpm:"
  echo "    depends:"
  echo "$REQUIRES" | sed '/^$/d; s/.*/      - "&"/'
} > nfpm.yaml

./nfpm package -f nfpm.yaml -p deb -t "$OUT/SE1-$ID-linux-x86_64.deb"
./nfpm package -f nfpm.yaml -p rpm -t "$OUT/SE1-$ID-linux-x86_64.rpm"
