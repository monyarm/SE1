#!/usr/bin/env bash
# THIRD-PARTY.md and third-party licences for the libraries a Linux package carries,
# from the Debian packages they came from (their copyright files), plus the static
# wxWidgets (WX_PREFIX, default /opt/wx) when the editors are in. Run where they were
# built (debian-deps.sh's packages installed).
#   notices.sh <doc dir> <licenses dir> <library>...
set -euo pipefail
DOC="$1"; LIC="$2"; shift 2
mkdir -p "$LIC/third-party"
{
  echo "# Third-party libraries"
  echo
  echo "SE1 is GPLv2 (LICENSE.md). This package also carries these libraries, each under"
  echo "its own licence; their copyright and licence texts are in"
  echo "share/licenses/se1/third-party/, and their source is Debian's"
  echo "(https://sources.debian.org/src/<source>/<version>/)."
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
    [ -e "/usr/share/doc/$pkg/copyright" ] && cp "/usr/share/doc/$pkg/copyright" "$LIC/third-party/$src.txt"
    echo "| $name | $src | $ver |"
  done
  wx="${WX_PREFIX:-/opt/wx}"
  if [ -e "$wx/licence.txt" ]; then
    echo "| wxWidgets (in the editors) | wxWidgets $(cat "$wx/wx-version") | |"
    cat "$wx/licence.txt" "$wx/lgpl.txt" > "$LIC/third-party/wxwidgets.txt"
  fi
} > "$DOC/THIRD-PARTY.md"
