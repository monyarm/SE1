#!/usr/bin/env bash
# The packages the Linux tarball builds with, on the Debian/Ubuntu release it is
# built on (the oldest supported Debian or Ubuntu LTS that packages them all:
# Debian 12 now). Run as root.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends \
  build-essential cmake bison flex pkg-config git ca-certificates file \
  libsdl2-dev zlib1g-dev libvorbis-dev libmpg123-dev libluajit-5.1-dev \
  libwxgtk3.2-dev libassimp-dev libgl-dev
