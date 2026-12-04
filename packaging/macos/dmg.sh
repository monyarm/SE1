#!/usr/bin/env bash
# The macOS .dmg from the Nix packages of both CPUs (run on macOS: otool,
# install_name_tool, lipo, codesign, hdiutil): SE1.app, and an .app per editor
# (WorldEditor, Modeler, SeriousSkaStudio, RCon). Each carries the /nix/store
# libraries it uses in Contents/Frameworks, their paths rewritten to @rpath; every
# executable and library is universal (x86_64 + arm64) and ad-hoc signed.
#   dmg.sh <x86_64-darwin se1> <aarch64-darwin se1> <output dir>
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
X86="$1"
ARM="$2"
OUT="$(mkdir -p "$3" && cd "$3" && pwd)"
ID="$("$ROOT/packaging/build-id.sh")"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

is_macho() { file -b "$1" | grep -q Mach-O; }
nix_deps() { otool -L "$1" | awk 'NR>1 {print $1}' | grep '^/nix/store/' || true; }

# stage <arch> <package>: $WORK/<arch>/{Bin,Frameworks}, with every library from
# /nix/store the programs need copied in and every path to one made @rpath/<name>
stage() {
  local d="$WORK/$1" pkg="$2"
  mkdir -p "$d/Bin" "$d/Frameworks"
  cp -L "$pkg"/Bin/* "$d/Bin/"
  # libvorbisfile is dlopened, so nothing names it: the wrapper's library path does
  local vorbis
  vorbis="$(grep -o '/nix/store/[^:"]*libvorbis[^:"]*/lib' "$pkg/bin/SE1" | head -n1)"
  cp -L "$vorbis"/libvorbisfile*.dylib "$d/Frameworks/"
  chmod -R u+w "$d"
  local queue=("$d"/Bin/* "$d"/Frameworks/*) f dep name
  while [ ${#queue[@]} -gt 0 ]; do
    f="${queue[0]}"; queue=("${queue[@]:1}")
    is_macho "$f" || continue
    for dep in $(nix_deps "$f"); do
      name="$(basename "$dep")"
      if [ ! -e "$d/Bin/$name" ] && [ ! -e "$d/Frameworks/$name" ]; then
        cp -L "$dep" "$d/Frameworks/$name" && chmod u+w "$d/Frameworks/$name"
        queue+=("$d/Frameworks/$name")
      fi
      install_name_tool -change "$dep" "@rpath/$name" "$f"
    done
    case "$f" in *.dylib) install_name_tool -id "@rpath/$(basename "$f")" "$f" ;; esac
    # the store's search paths out; the bundle's in
    for r in $(otool -l "$f" | awk '/LC_RPATH/{getline; getline; print $2}' | grep '^/nix/store/' || true); do
      install_name_tool -delete_rpath "$r" "$f"
    done
    case "$f" in
      */Frameworks/*) install_name_tool -add_rpath @loader_path "$f" 2>/dev/null || true ;;
      *) install_name_tool -add_rpath @loader_path -add_rpath @loader_path/../Frameworks "$f" 2>/dev/null || true ;;
    esac
  done
}
stage x86_64 "$X86"
stage arm64 "$ARM"

# universal: each file of both CPUs, joined
mkdir -p "$WORK/uni/Bin" "$WORK/uni/Frameworks"
for sub in Bin Frameworks; do
  for f in "$WORK/arm64/$sub"/*; do
    n="$(basename "$f")"
    if is_macho "$f" && [ -e "$WORK/x86_64/$sub/$n" ]; then
      lipo -create "$f" "$WORK/x86_64/$sub/$n" -output "$WORK/uni/$sub/$n"
    else
      echo "warning: $sub/$n is arm64 only" >&2
      cp "$f" "$WORK/uni/$sub/$n"
    fi
  done
done
MINOS="$(otool -l "$WORK/x86_64/Bin/SE1" | awk '/minos|LC_VERSION_MIN_MACOSX/{getline; getline; print $2; exit}')"
MINOS="${MINOS:-11.0}"

# app <executable> <name>: <name>.app, with the modules beside the executable
app() {
  local exe="$1" name="$2" a="$WORK/dmg/$2.app/Contents"
  mkdir -p "$a/MacOS" "$a/Frameworks" "$a/Resources"
  cp "$WORK/uni/Bin/$exe" "$a/MacOS/"
  cp "$WORK"/uni/Bin/lib*.dylib "$a/MacOS/"
  cp "$WORK"/uni/Frameworks/* "$a/Frameworks/"
  cp -r "$ROOT/games" "$a/Resources/games"
  echo "$ID" > "$a/Resources/build-id"
  cp "$X86/share/doc/se1/THIRD-PARTY.md" "$a/Resources/"
  cat > "$a/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>$name</string>
  <key>CFBundleDisplayName</key><string>$name</string>
  <key>CFBundleIdentifier</key><string>io.github.monyarm.SE1$( [ "$exe" = SE1 ] || echo ".$exe")</string>
  <key>CFBundleExecutable</key><string>$exe</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$(head -n1 "$ROOT/VERSION" | sed 's/-.*//')</string>
  <key>CFBundleVersion</key><string>$ID</string>
  <key>LSMinimumSystemVersion</key><string>$MINOS</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
  codesign --force --deep --sign - "$WORK/dmg/$name.app"
}
app SE1 SE1
for e in WorldEditor Modeler SeriousSkaStudio RCon; do
  [ -e "$WORK/uni/Bin/$e" ] && app "$e" "SE1 $e"
done

"$ROOT/packaging/stage.sh" "$WORK/extra"
cp "$WORK/extra/README.md" "$WORK/extra/LICENSE.md" "$WORK/dmg/"
cp "$X86/share/doc/se1/THIRD-PARTY.md" "$WORK/dmg/"
cp -r "$WORK/extra/licenses" "$WORK/dmg/"
ln -s /Applications "$WORK/dmg/Applications"
hdiutil create -volname "SE1 $ID" -srcfolder "$WORK/dmg" -format UDZO -ov \
  "$OUT/SE1-$ID-macos-universal.dmg"
