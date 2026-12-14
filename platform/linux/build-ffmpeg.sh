#!/bin/sh
# Builds the FFmpeg that Musica's self-contained Linux packages ship: shared
# libraries, LGPL only, with the decoders and demuxers but nothing Musica
# doesn't use (no programs, encoders, video filters or network).
#
#   platform/linux/build-ffmpeg.sh <prefix>      # -> <prefix>/lib/libavcodec.so...
#
# Needs nasm. Options after the prefix go to FFmpeg's configure, e.g.
# --disable-x86asm for a slower test build without it.
#
# The Flatpak builds the same version with the same options: keep
# platform/linux/flatpak/io.github.musica_org.Musica.yml in step with this file.
set -eu

version=9.0.3
sha256=ca9648b3add91f598ae8fecdddc18d8e58adc210efff22fd14a3ed39664aa7da

prefix=${1:?usage: platform/linux/build-ffmpeg.sh <prefix> [configure options]}
shift
mkdir -p "$prefix"
prefix=$(cd "$prefix" && pwd)
stamp="$prefix/.musica-ffmpeg-$version"
[ ! -e "$stamp" ] || exit 0 # already built

work=$(mktemp -d "$prefix/build.XXXXXX")
trap 'rm -rf "$work"' EXIT
cd "$work"
curl -fsSLO "https://ffmpeg.org/releases/ffmpeg-$version.tar.xz"
echo "$sha256  ffmpeg-$version.tar.xz" | sha256sum -c -
tar -xf "ffmpeg-$version.tar.xz"
cd "ffmpeg-$version"

# No --enable-gpl, --enable-nonfree or --enable-version3: Musica is MIT and
# ships this as LGPL v2.1+. --disable-autodetect keeps whatever the build
# machine has installed out of it; zlib is for compressed Matroska tracks.
./configure --prefix="$prefix" --libdir="$prefix/lib" \
    --enable-shared --disable-static --disable-autodetect --enable-zlib \
    --disable-programs --disable-doc --disable-network \
    --disable-avdevice --disable-avfilter --disable-swscale \
    --disable-encoders --disable-muxers "$@"
make -j"${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc)}"
make install
install -Dm644 COPYING.LGPLv2.1 "$prefix/share/licenses/ffmpeg.txt"
touch "$stamp"
