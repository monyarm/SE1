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
VORBISFILE="$(ldconfig -p | awk '/libvorbisfile\.so\.3 .*'"$( [ "$ARCH" = x86_64 ] && echo x86-64 || echo AArch64)"'/{print $NF; exit}')"

# appdir <dir>: the tarball's tree (bin/, lib/se1/, share/) as the AppDir's usr/
appdir() {
  local dir="$1"
  mkdir -p "$dir/usr"
  cp -a "$PKG/." "$dir/usr/"
}
# run <dir> <desktop file> <AppRun> <output name> [linuxdeploy arguments...]
run() {
  local dir="$1" desktop="$2" apprun="$3" name="$4"; shift 4
  local args=()
  for f in "$dir"/usr/bin/*; do args+=(--executable "$f"); done
  for f in "$dir"/usr/lib/se1/*.so*; do args+=(--deploy-deps-only "$f"); done
  export LDAI_OUTPUT="$OUT/$name"
  if [ -n "$CHANNEL" ]; then
    export LDAI_UPDATE_INFORMATION="gh-releases-zsync|monyarm|SE1|$CHANNEL|${name%%-"$ID"*}-*-$ARCH.AppImage.zsync"
  fi
  LD_LIBRARY_PATH="$PKG/lib/se1" linuxdeploy --appdir "$dir" "${args[@]}" --library "$VORBISFILE" \
    --desktop-file "$desktop" --icon-file "$HERE/io.github.monyarm.SE1.svg" \
    --custom-apprun "$apprun" "$@"
  # the notices for what it bundled, then the AppImage
  "$HERE/notices.sh" "$dir/usr/share/doc/se1" "$dir/usr/share/licenses/se1" "$dir"/usr/lib/*.so*
  linuxdeploy --appdir "$dir" --output appimage
}

appdir se1.AppDir
# (no editors, so no wxWidgets)
WX_PREFIX=/nonexistent run se1.AppDir "$HERE/io.github.monyarm.SE1.desktop" "$HERE/appimage/AppRun.se1" "SE1-$ID-$ARCH.AppImage"

appdir editors.AppDir
DEPLOY_GTK_VERSION=3 run editors.AppDir "$HERE/appimage/io.github.monyarm.SE1.Editors.desktop" \
  "$HERE/appimage/AppRun.editors" "SE1-Editors-$ID-$ARCH.AppImage" --plugin gtk
# appimagetool writes the .zsync files beside where it runs
mv ./*.zsync "$OUT/" 2>/dev/null || true
ls -la "$OUT"
