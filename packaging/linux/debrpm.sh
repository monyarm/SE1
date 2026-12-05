#!/usr/bin/env bash
# A .deb and an .rpm of the Linux build (tarball.sh's CMake tree; x86_64 only: other
# CPUs take the tarball). The Unix layout (bin/, lib/se1/, share/se1/games/), each
# program and its menu entry, and the AppStream file, with the distribution's own
# libraries as dependencies: the .deb's from dpkg-shlibdeps (Debian's names, which
# later Debian and Ubuntu releases still provide), the .rpm's by soname
# ("libSDL2-2.0.so.0()(64bit)"), which every RPM distribution provides whatever its
# packages are called. Packed by nfpm.
#   debrpm.sh <build dir> <output dir>
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$(cd "$1" && pwd)"
OUT="$(mkdir -p "$2" && cd "$2" && pwd)"
NFPM_VERSION=2.49.0
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

ID="$("$ROOT/packaging/build-id.sh")"
# 0.2.0-dev-abc1234 -> 0.2.0~dev.abc1234 (sorts before 0.2.0 in dpkg and rpm)
VERSION="$(echo "$ID" | sed 's/-dev-/~dev./; s/-dev$/~dev/')"

SE1_STRIP=1 "$ROOT/packaging/install.sh" "$BUILD" "$WORK/root" /usr "$VERSION"
PKG="$WORK/root/usr"
ELFS=()
for f in "$PKG"/bin/* "$PKG"/lib/se1/*; do file -b "$f" | grep -q ELF && ELFS+=("$f"); done
BUNDLED=" $(cd "$PKG/lib/se1" && echo *) "

# .deb: dpkg-shlibdeps wants a source package around it, and the bundled libraries'
# own directory to resolve them in
# the packages of the libraries we bundle are not dependencies
EXCLUDE=()
for so in $BUNDLED; do
  for p in $(dpkg -S "*/$so" 2>/dev/null | cut -d: -f1 | sort -u); do EXCLUDE+=("-x$p"); done
done
mkdir -p "$WORK/shlibs/debian" && touch "$WORK/shlibs/debian/control"
DEPENDS="$(cd "$WORK/shlibs" && dpkg-shlibdeps -O -l"$PKG/lib/se1" --ignore-missing-info "${EXCLUDE[@]}" "${ELFS[@]}" \
  | sed -n 's/^shlibs:Depends=//p')"
# .rpm: every soname the binaries need that the package doesn't carry
REQUIRES="$(for f in "${ELFS[@]}"; do objdump -p "$f" | awk '/NEEDED/{print $2}'; done | sort -u \
  | while read -r so; do case "$BUNDLED" in *" $so "*) ;; *) echo "$so()(64bit)" ;; esac; done)"

# the version the package manager knows, not the build id
curl -fsSL "https://github.com/goreleaser/nfpm/releases/download/v$NFPM_VERSION/nfpm_${NFPM_VERSION}_Linux_x86_64.tar.gz" \
  | tar -xzf - -C "$WORK" nfpm

cat > "$WORK/nfpm.yaml" <<YAML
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
    dst: /usr
    type: tree
overrides:
  deb:
    depends:
YAML
echo "$DEPENDS" | tr ',' '\n' | sed 's/^ *//; /^$/d; s/.*/      - "&"/' >> "$WORK/nfpm.yaml"
echo "  rpm:" >> "$WORK/nfpm.yaml"
echo "    depends:" >> "$WORK/nfpm.yaml"
echo "$REQUIRES" | sed '/^$/d; s/.*/      - "&"/' >> "$WORK/nfpm.yaml"

"$WORK/nfpm" package -f "$WORK/nfpm.yaml" -p deb -t "$OUT/SE1-$ID-linux-x86_64.deb"
"$WORK/nfpm" package -f "$WORK/nfpm.yaml" -p rpm -t "$OUT/SE1-$ID-linux-x86_64.rpm"
