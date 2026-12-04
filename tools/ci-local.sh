#!/usr/bin/env bash
# Builds every CI job of this machine's system (flake.nix `ciJobs`, the cross targets
# included), as CI's build matrix does, and prints which outputs built. Most of it
# comes from the se1 Cachix cache. The engine builds run the unit tests (natively,
# or under qemu-user for another CPU); the Windows and BSD unit tests and the data
# tests (the installed games: tools/check.sh) aren't run here.
#
# Usage: tools/ci-local.sh [attribute-prefix]   e.g. tools/ci-local.sh cross.i686-linux
set -u
cd "$(dirname "$0")/.." || exit 1
NIXOPT=(--option auto-optimise-store false --accept-flake-config)
sys=$(nix eval "${NIXOPT[@]}" --impure --raw --expr builtins.currentSystem)
prefix="${1:-}"
log="$(mktemp -d)"
trap 'rm -rf "$log"' EXIT

# this system's jobs, and on x86_64-linux the ones named without a system (checks)
roots="$sys"
[ "$sys" = x86_64-linux ] && roots="$sys checks"
echo "== evaluating .#ciJobs: $roots"
# (plain `nix eval`: nix-eval-jobs brings its own Nix, which can disagree with the
# system's about the checkout's hash)
# shellcheck disable=SC2016 # the ${...} below is Nix
for root in $roots; do
nix eval "${NIXOPT[@]}" --raw ".#ciJobs.$root" --apply '
  let
    walk = path: v:
      if v ? type && v.type == "derivation" then [ path ]
      else if builtins.isAttrs v then
        builtins.concatLists (map (n: walk (if path == "" then n else "${path}.${n}") v.${n}) (builtins.attrNames v))
      else [ ];
  in j: builtins.concatStringsSep "\n" (walk "" j)' | sed "s|^|$root.|" >> "$log/attrs" \
  || { echo "evaluation failed"; exit 1; }
echo >> "$log/attrs"
done
# (the prefix is matched after the system: `cross.i686` for x86_64-linux.cross.i686-linux...)
mapfile -t attrs < <(grep -v '^$' "$log/attrs" | grep -E "^($sys\.)?${prefix//./\\.}")

failed=()
for a in "${attrs[@]}"; do
  echo "== $a"
  if nix build "${NIXOPT[@]}" --no-link -L ".#ciJobs.$a" > "$log/build.log" 2>&1; then
    grep -h 'tests passed' "$log/build.log" | sed 's/^/   /'
    echo "   ok"
  else
    grep -h -E 'error:|DIFFERS|Failed' "$log/build.log" | head -5 | sed 's/^/   /'
    failed+=("$a")
  fi
done

echo
if [ ${#failed[@]} -eq 0 ]; then
  echo "all ${#attrs[@]} outputs built"
else
  echo "${#failed[@]} of ${#attrs[@]} outputs failed:"
  printf '  %s\n' "${failed[@]}"
  exit 1
fi
