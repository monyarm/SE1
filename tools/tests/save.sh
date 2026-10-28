#!/usr/bin/env bash
# A save in the middle of a fight loads back as it was: save.sh <build-dir> <tfe|tse>
. "$(dirname "$0")/common.sh"
need_se1
need_data
timeout "${SE1_SMOKE_WALL_TIMEOUT:-360}" bash "$SE1_ROOT/tools/save-test.sh" "$1" "$2"
