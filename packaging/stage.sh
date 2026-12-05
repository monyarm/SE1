#!/usr/bin/env bash
# What the self-contained packages (the Windows zip and the macOS .dmg's folder) carry
# beside Bin/: the shipped games/ profiles (SE1 finds them by walking up from its own
# directory), the licences and the package README. The Unix packages get the same files
# in the layout from packaging/install.sh.
#   stage.sh <package dir>
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$1"
mkdir -p "$DEST"
rm -rf "$DEST/games" "$DEST/licenses"
cp -r "$ROOT/games" "$DEST/games"
cp "$ROOT/LICENSE.md" "$DEST/LICENSE.md"
cp -r "$ROOT/licenses" "$DEST/licenses"
cp "$ROOT/packaging/README.package.md" "$DEST/README.md"
