#!/usr/bin/env bash
# The packages the Linux tarball builds with, on the Debian/Ubuntu release it is
# built on (the oldest supported Debian or Ubuntu LTS that packages them all:
# Debian 12 now). wxWidgets is built by wx.sh. Run as root.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends \
  build-essential cmake bison flex pkg-config git ca-certificates file curl bzip2 patchelf \
  libsdl2-dev zlib1g-dev libvorbis-dev libmpg123-dev libluajit-5.1-dev \
  libassimp-dev libgl-dev libegl-dev libglu1-mesa-dev libgtk-3-dev
