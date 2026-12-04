#!/usr/bin/env bash
# wxWidgets for the Linux tarball and AppImages: static, GTK 3, only what the editors
# use, so the editors carry it and users need only GTK 3. The version is nixpkgs'
# wxwidgets_3_2 (bump the two together), so every build of the editors uses one wx.
#   wx.sh <prefix>        builds and installs into <prefix> (CI caches it)
set -euo pipefail
WX_VERSION=3.2.11
PREFIX="$1"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
curl -fsSL "https://github.com/wxWidgets/wxWidgets/releases/download/v$WX_VERSION/wxWidgets-$WX_VERSION.tar.bz2" \
  | tar -C "$WORK" -xjf -
cd "$WORK/wxWidgets-$WX_VERSION"
./configure --prefix="$PREFIX" \
  --disable-shared --with-gtk=3 --with-opengl \
  --enable-aui --enable-propgrid --enable-stc --enable-xrc --enable-html \
  --disable-webview --disable-mediactrl --disable-sound --disable-tests --disable-detect_sm \
  --without-libtiff --without-libcurl --without-liblzma --without-libnotify \
  --with-libpng=builtin --with-libjpeg=builtin --with-zlib=sys \
  --with-expat=builtin --with-regex=builtin
make -j"$(nproc)"
make install
# its licence, for the packages that carry the editors
cp docs/licence.txt docs/lgpl.txt "$PREFIX/"
echo "$WX_VERSION" > "$PREFIX/wx-version"
