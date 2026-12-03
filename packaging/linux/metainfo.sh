#!/usr/bin/env bash
# The AppStream file with this build's version and the commit's date:
#   metainfo.sh <output file> <version>
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
DATE="$(git -C "$HERE" log -1 --format=%cs)"
sed "s/@VERSION@/$2/; s/@DATE@/$DATE/" "$HERE/io.github.monyarm.SE1.metainfo.xml.in" > "$1"
