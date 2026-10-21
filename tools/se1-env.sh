#!/usr/bin/env bash
# SE1 unified-tree build environment — portable template.
#
# Sourced by tools/check.sh and tools/smoke.sh. Every machine-specific path is
# an env var so this file can be committed and overridden elsewhere; nothing
# here is required for a system that has SDL2/zlib/toml++ in its default prefix.
#
# Overridable:
#   SE1_NIX_PROFILE  Nix profile prefix providing SDL2/zlib (default ~/.nix-profile)
#   SE1_TFE_DATA     TFE install dir used by tools/smoke.sh
#   SE1_TSE_DATA     TSE install dir used by tools/smoke.sh
#   SE1_GAMES_DIR    shipped games/ profile dir (defaults to the walk-up in Se1Config)

# Nix profile providing SDL2/zlib development files. Use it when explicitly
# set, or when the default ~/.nix-profile exists; otherwise leave it unset and
# fall back to the system toolchain's default search paths.
if [ -z "${SE1_NIX_PROFILE:-}" ] && [ -d "$HOME/.nix-profile" ]; then
  export SE1_NIX_PROFILE="$HOME/.nix-profile"
fi
if [ -n "${SE1_NIX_PROFILE:-}" ]; then
  export SE1_CMAKE_FLAGS="${SE1_CMAKE_FLAGS:--DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_PREFIX_PATH=$SE1_NIX_PROFILE -DSDL2_INCLUDE_DIR=$SE1_NIX_PROFILE/include/SDL2 -DSDL2_LIBRARY=$SE1_NIX_PROFILE/lib/libSDL2.so -DCMAKE_C_FLAGS=-idirafter$SE1_NIX_PROFILE/include -DCMAKE_CXX_FLAGS=-idirafter$SE1_NIX_PROFILE/include}"
else
  export SE1_CMAKE_FLAGS="${SE1_CMAKE_FLAGS:--DCMAKE_POLICY_VERSION_MINIMUM=3.5}"
fi

# Installed game data (Steam defaults; override per machine).
export SE1_TFE_DATA="${SE1_TFE_DATA:-$HOME/.local/share/Steam/steamapps/common/Serious Sam Classic The First Encounter}"
export SE1_TSE_DATA="${SE1_TSE_DATA:-$HOME/.local/share/Steam/steamapps/common/Serious Sam Classic The Second Encounter}"
