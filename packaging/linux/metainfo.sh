#!/usr/bin/env bash
# The AppStream file with this build's version and date:
#   metainfo.sh <output file> <version>
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
# the commit's date; from a release archive (no git), SOURCE_DATE_EPOCH's or today
DATE="$(git -C "$HERE" log -1 --format=%cs 2>/dev/null \
  || date -u -d "@${SOURCE_DATE_EPOCH:-$(date +%s)}" +%F 2>/dev/null \
  || date -u -r "${SOURCE_DATE_EPOCH:-$(date +%s)}" +%F)"
sed "s/@VERSION@/$2/; s/@DATE@/$DATE/" "$HERE/io.github.monyarm.SE1.metainfo.xml.in" > "$1"
