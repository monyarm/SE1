#!/usr/bin/env bash
# THIRD-PARTY.md and licences/third-party/ for the libraries a Linux package carries,
# from the Debian packages they came from (their copyright files), plus the static
# wxWidgets (WX_PREFIX, default /opt/wx) when the editors are in. Run where they were
# built (debian-deps.sh's packages installed).
#   notices.sh <package dir> <library>...
set -euo pipefail
DEST="$1"; shift
mkdir -p "$DEST/licenses/third-party"
{
  echo "# Third-party libraries"
  echo
  echo "SE1 is GPLv2 (LICENSE.md). This package also carries these libraries, each under"
  echo "its own licence; their copyright and licence texts are in licenses/third-party/,"
  echo "and their source is Debian's (https://sources.debian.org/src/<source>/<version>/)."
  echo
  echo "| Library | Debian source | Version |"
  echo "| --- | --- | --- |"
  for lib in "$@"; do
    name="$(basename "$lib")"
    # (SE1's own)
    case "$name" in libEngine.so|libGame*.so|libEntities*.so|libShaders.so) continue ;; esac
    pkg="$(dpkg -S "*/$name" 2>/dev/null | head -n1 | cut -d: -f1)" || true
    [ -n "$pkg" ] || { echo "| $name | (not from a Debian package) | |"; continue; }
    src="$(dpkg-query -W -f '${source:Package}' "$pkg")"
    ver="$(dpkg-query -W -f '${source:Version}' "$pkg")"
    [ -e "/usr/share/doc/$pkg/copyright" ] && cp "/usr/share/doc/$pkg/copyright" "$DEST/licenses/third-party/$src.txt"
    echo "| $name | $src | $ver |"
  done
  wx="${WX_PREFIX:-/opt/wx}"
  if [ -e "$wx/licence.txt" ]; then
    echo "| wxWidgets (in the editors) | wxWidgets $(cat "$wx/wx-version") | |"
    cat "$wx/licence.txt" "$wx/lgpl.txt" > "$DEST/licenses/third-party/wxwidgets.txt"
  fi
} > "$DEST/THIRD-PARTY.md"
