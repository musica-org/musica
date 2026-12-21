# Linux packages

Musica has three packages for Linux, and all of them bring Qt and FFmpeg along:

| Package | Qt | FFmpeg | Runs on |
|---|---|---|---|
| `.AppImage` | inside | inside | glibc 2.35 or newer |
| `.tar.gz` | inside | inside | glibc 2.35 or newer |
| `.flatpak` | KDE runtime, from Flathub | inside | anything with Flatpak |

The `linux` GitHub Actions workflow builds them on every push and names them
after the newest version in `CHANGELOG.md`. Use those for releases: a package
runs on the glibc it was built with or newer, and CI builds on Ubuntu 22.04. It
also starts the AppImage and the tarball on Fedora, where nothing can be
borrowed from the system they were built on.

Building from source for yourself needs none of this: it uses the system's Qt
and FFmpeg (see the README).

## AppImage and tarball
```sh
QT_ROOT_DIR=~/Qt/6.10.2/gcc_64 platform/linux/package.sh 0.5.0-beta.1
# -> dist/musica-0.5.0-beta.1-linux-x86_64.tar.gz and .AppImage
```
`QT_ROOT_DIR` is a Qt from the Qt installer (with Qt Multimedia), since the
system's is tied to its distribution. You also need `nasm`, for FFmpeg, and
OpenSSL 3. On a machine with little memory, set `CMAKE_BUILD_PARALLEL_LEVEL=4`.

How it works:
- `platform/linux/build-ffmpeg.sh` builds FFmpeg once into `build/ffmpeg`:
  shared libraries, LGPL only, without what Musica doesn't use. Keep it that
  way, for the reasons in `docs/windows.md`.
- `-DMUSICA_BUNDLE=ON` makes `cmake --install` add the libraries: FFmpeg's, Qt's
  with the plugins and QML modules the UI needs, OpenSSL 3, and the few X11
  helpers that not every distribution has, with the `libxkbcommon` that
  `libxkbcommon-x11` must match. `CMakeLists.txt` says why for each.
  The rest (glibc, graphics drivers, X11, Wayland, PulseAudio) is the system's.
- `platform/linux/AppRun` starts it: `musica/musica` in the tarball, and what
  the AppImage runs. It asks for the desktop's own file dialogs through its
  portal (`xdg-desktop-portal`).

## Flatpak
The app's ID is `io.github.musica_org.Musica`; its files are in
`platform/linux/flatpak/`.

```sh
flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
flatpak-builder --user --install --install-deps-from=flathub --force-clean \
    --state-dir=build/flatpak-state build/flatpak \
    platform/linux/flatpak/io.github.musica_org.Musica.yml
flatpak run io.github.musica_org.Musica
```

- It can read and write the Music folder and drives under `/media`,
  `/run/media` and `/mnt`. A folder anywhere else works once chosen in Musica.
- It keeps its own settings and library, in
  `~/.var/app/io.github.musica_org.Musica/`.
- FFmpeg's version and options are the ones of `build-ffmpeg.sh`: change both
  together.
- For a release, add a `<release>` to the `.metainfo.xml`.
