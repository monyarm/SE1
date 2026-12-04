#!/usr/bin/env bash
# The AppImages, from the Linux tarball (tarball.sh) with linuxdeploy: SE1's, and the
# editors' (WorldEditor, Modeler, SeriousSkaStudio, RCon and the se1-editors picker,
# with linuxdeploy's GTK plugin). Everything but glibc and the GPU drivers inside, so
# the same glibc floor as the tarball. Run where the tarball was built (the libraries
# it copies come from there).
#   appimage.sh <tarball> <output dir> [latest|nightly]
# The third argument is the release the AppImages update from (zsync, beside them).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TARBALL="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
OUT="$(mkdir -p "$2" && cd "$2" && pwd)"
CHANNEL="${3:-}"
ARCH="$(uname -m)"
ID="$("$ROOT/packaging/build-id.sh")"
HERE="$ROOT/packaging/linux"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"
# no FUSE in a container
export APPIMAGE_EXTRACT_AND_RUN=1

LD=https://github.com/linuxdeploy
curl -fsSLo linuxdeploy "$LD/linuxdeploy/releases/download/continuous/linuxdeploy-$ARCH.AppImage"
curl -fsSLo linuxdeploy-plugin-appimage "$LD/linuxdeploy-plugin-appimage/releases/download/continuous/linuxdeploy-plugin-appimage-$ARCH.AppImage"
curl -fsSLo linuxdeploy-plugin-gtk.sh "https://raw.githubusercontent.com/linuxdeploy/linuxdeploy-plugin-gtk/master/linuxdeploy-plugin-gtk.sh"
chmod +x linuxdeploy linuxdeploy-plugin-*
export PATH="$WORK:$PATH"

tar -xzf "$TARBALL"
PKG="$WORK/$(basename "$TARBALL" .tar.gz)"
VERSION="$(echo "$ID" | sed 's/-dev-/~dev./; s/-dev$/~dev/')"
"$HERE/metainfo.sh" "$WORK/io.github.monyarm.SE1.metainfo.xml" "$VERSION"
VORBISFILE="$(ldconfig -p | awk '/libvorbisfile\.so\.3 .*'"$( [ "$ARCH" = x86_64 ] && echo x86-64 || echo AArch64)"'/{print $NF; exit}')"

# appdir <dir> <programs...>: usr/bin with the programs and the modules (which load
# from beside the executable), the game profiles, licences and AppStream file;
# linuxdeploy puts the rest (libEngine, assimp, the system's) in usr/lib
appdir() {
  local dir="$1"; shift
  mkdir -p "$dir/usr/bin" "$dir/usr/share/se1" "$dir/usr/share/metainfo"
  for p in "$@"; do cp -a "$PKG/Bin/$p" "$dir/usr/bin/"; done
  cp -a "$PKG"/Bin/libGame*.so "$PKG"/Bin/libEntities*.so "$PKG"/Bin/libShaders.so "$dir/usr/bin/"
  cp -r "$PKG/games" "$PKG/licenses" "$PKG/LICENSE.md" "$PKG/README.md" "$dir/usr/share/se1/"
  cp "$WORK/io.github.monyarm.SE1.metainfo.xml" "$dir/usr/share/metainfo/"
}
# run <dir> <desktop file> <AppRun> <output name> [linuxdeploy arguments...]
run() {
  local dir="$1" desktop="$2" apprun="$3" name="$4"; shift 4
  local args=()
  for f in "$dir"/usr/bin/*; do
    case "$(basename "$f")" in
      lib*) args+=(--deploy-deps-only "$f") ;;
      *) args+=(--executable "$f") ;;
    esac
  done
  export LDAI_OUTPUT="$OUT/$name"
  if [ -n "$CHANNEL" ]; then
    export LDAI_UPDATE_INFORMATION="gh-releases-zsync|monyarm|SE1|$CHANNEL|${name%%-"$ID"*}-*-$ARCH.AppImage.zsync"
  fi
  LD_LIBRARY_PATH="$PKG/Bin" linuxdeploy --appdir "$dir" "${args[@]}" --library "$VORBISFILE" \
    --desktop-file "$desktop" --icon-file "$HERE/io.github.monyarm.SE1.svg" \
    --custom-apprun "$apprun" "$@"
  # the notices for what it bundled, then the AppImage
  "$HERE/notices.sh" "$dir/usr/share/se1" "$dir"/usr/lib/*.so*
  linuxdeploy --appdir "$dir" --output appimage
}

appdir se1.AppDir SE1
# (no editors, so no wxWidgets)
WX_PREFIX=/nonexistent run se1.AppDir "$HERE/io.github.monyarm.SE1.desktop" "$HERE/appimage/AppRun.se1" "SE1-$ID-$ARCH.AppImage"

appdir editors.AppDir WorldEditor Modeler SeriousSkaStudio RCon se1-editors
DEPLOY_GTK_VERSION=3 run editors.AppDir "$HERE/appimage/io.github.monyarm.SE1.Editors.desktop" \
  "$HERE/appimage/AppRun.editors" "SE1-Editors-$ID-$ARCH.AppImage" --plugin gtk
# appimagetool writes the .zsync files beside where it runs
mv ./*.zsync "$OUT/" 2>/dev/null || true
ls -la "$OUT"
