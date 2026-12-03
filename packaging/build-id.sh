#!/usr/bin/env bash
# The build id, as CMake and flake.nix compute it: VERSION, and for a development
# version ("-dev") the commit's short hash after it. Release assets are named by it.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
v="$(head -n1 "$ROOT/VERSION")"
case "$v" in
  *-dev) echo "$v-$(git -C "$ROOT" rev-parse --short=7 HEAD)" ;;
  *) echo "$v" ;;
esac
