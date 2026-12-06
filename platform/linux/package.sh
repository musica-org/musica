#!/bin/sh
# Builds a Release Musica and packs it as musica-<version>-linux-x86_64.tar.gz:
# a musica/ folder with bin/musica, the icon, LICENSE and CREDITS.md. It uses
# the system's Qt and FFmpeg, so it runs on distributions that ship the same
# (or newer, ABI-compatible) versions as the one it was built on.
#
#   platform/linux/package.sh 0.1.0-dev.1      # -> dist/musica-0.1.0-dev.1-linux-x86_64.tar.gz
set -eu

version=${1:?usage: platform/linux/package.sh <version, e.g. 0.1.0-dev.1>}
root=$(cd "$(dirname "$0")/../.." && pwd)
build="$root/build/linux-release"
stage="$root/dist/linux"
name="musica-$version-linux-$(uname -m)"

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$build"

rm -rf "$stage"
cmake --install "$build" --prefix "$stage/musica"
# The launcher's Exec line names the staging path, which won't exist on the
# user's machine: leave it out, people start bin/musica (or install from source).
rm -rf "$stage/musica/share/applications"

tar -C "$stage" -czf "$root/dist/$name.tar.gz" musica
echo "$root/dist/$name.tar.gz"
