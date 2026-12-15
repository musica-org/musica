#!/bin/sh
# Builds a Release Musica that runs on its own, with Qt and FFmpeg inside, and
# packs it twice:
#   dist/musica-<version>-linux-<arch>.tar.gz     a musica/ folder, start musica/musica
#   dist/musica-<version>-linux-<arch>.AppImage   the same in one file
#
#   QT_ROOT_DIR=~/Qt/6.10.2/gcc_64 platform/linux/package.sh 0.1.0-dev.1
#
# QT_ROOT_DIR is a Qt from the Qt installer (or aqtinstall), not the system's,
# which is tied to its distribution. The packages run on distributions with the
# glibc of the build machine or newer, so the released ones are built by CI on
# Ubuntu 22.04 (.github/workflows/linux.yml). See docs/linux.md.
set -eu

version=${1:?usage: QT_ROOT_DIR=<Qt folder> platform/linux/package.sh <version, e.g. 0.1.0-dev.1>}
: "${QT_ROOT_DIR:?set it to a Qt from the Qt installer, e.g. ~/Qt/6.10.2/gcc_64}"
root=$(cd "$(dirname "$0")/../.." && pwd)
arch=$(uname -m)
build="$root/build/linux-bundle"
tools="$root/build/linux-tools"
stage="$root/dist/linux"
name="musica-$version-linux-$arch"

# fetch <url> <sha256>: downloads into $tools once, checked.
fetch() {
    mkdir -p "$tools"
    file="$tools/$(basename "$1")"
    [ -e "$file" ] || curl -fsSL -o "$file" "$1"
    echo "$2  $file" | sha256sum -c -
}

"$root/platform/linux/build-ffmpeg.sh" "$root/build/ffmpeg"

# First of all, as Qt looks for QML files to deploy in the whole source tree.
rm -rf "$stage"
PKG_CONFIG_PATH="$root/build/ffmpeg/lib/pkgconfig" cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" -DMUSICA_BUNDLE=ON
cmake --build "$build"
cmake --install "$build" --prefix "$stage/musica"
# The launcher entry names the staging path, which won't exist on the user's
# machine. The AppImage gets its own below.
rm -rf "$stage/musica/share/applications"

# The deploy script only skips what it can't find: make sure nothing is missing.
for lib in avcodec avformat avutil swresample ssl crypto xcb-cursor xcb-icccm \
    xcb-image xcb-keysyms xcb-render-util xcb-util xkbcommon xkbcommon-x11; do
    ls "$stage/musica/lib/lib$lib.so."* > /dev/null
done

tar -C "$stage" -czf "$root/dist/$name.tar.gz" musica
echo "$root/dist/$name.tar.gz"

if [ "$arch" != x86_64 ]; then
    echo "No AppImage: the tools below are pinned for x86_64 only." >&2
    exit 0
fi
appdir="$stage/Musica.AppDir"
cp -a "$stage/musica" "$appdir"
mv "$appdir/musica" "$appdir/AppRun"
cp "$root/platform/linux/musica.desktop" "$root/ui/assets/images/musica.svg" "$appdir"
ln -s musica.svg "$appdir/.DirIcon"
# The runtime is what starts the AppImage; it's static, so FUSE 2 isn't needed.
fetch https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64 \
    2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
fetch https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage \
    ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0
chmod +x "$tools/appimagetool-x86_64.AppImage"
# appimagetool is an AppImage too: unpack it rather than mount it, for containers.
APPIMAGE_EXTRACT_AND_RUN=1 ARCH=$arch "$tools/appimagetool-x86_64.AppImage" \
    --no-appstream --runtime-file "$tools/runtime-x86_64" "$appdir" "$root/dist/$name.AppImage"
echo "$root/dist/$name.AppImage"
