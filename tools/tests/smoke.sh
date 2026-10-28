#!/usr/bin/env bash
# A game reaches gameplay (and, with a demo, plays it without a desync):
# smoke.sh <tfe|tse> [demo]
. "$(dirname "$0")/common.sh"
need_se1
need_data
timeout "${SE1_SMOKE_WALL_TIMEOUT:-360}" bash "$SE1_ROOT/tools/smoke.sh" "$1" "$SE1" "${SE1_LIBDIR:-}" ${2:+"$2"}
