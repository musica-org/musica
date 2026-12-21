# Building on Windows

Musica builds on Windows with MSVC, Qt from the Qt installer and FFmpeg from
[vcpkg](https://vcpkg.io). The `windows` GitHub Actions workflow does the same
on every push and uploads a ready-to-run zip (`musica-windows-x64`) and an
installer (`musica-windows-x64-setup`).

## What you need (once)
1. **Visual Studio 2022** (Community is fine) with the **"Desktop development
   with C++"** workload. It brings the MSVC compiler, CMake, Ninja and vcpkg.
2. **Qt 6.5 or newer** from the [Qt Online Installer](https://www.qt.io/download-qt-installer-oss):
   pick **MSVC 2022 64-bit** and the **Qt Multimedia** module.
3. **Git**.

## Build and run
Open **"x64 Native Tools Command Prompt for VS 2022"** (it sets `VCPKG_ROOT`),
then:

```bat
set QT_ROOT_DIR=C:\Qt\6.12.1\msvc2022_64
cmake --preset windows-debug
cmake --build --preset windows-debug
build\windows-debug\musica.exe
```

Use your own Qt version in `QT_ROOT_DIR`. The first configure builds FFmpeg
through vcpkg (`vcpkg.json`), which takes a while (roughly 20–40 minutes);
later builds reuse it. vcpkg copies the FFmpeg DLLs next to `musica.exe`.
If Windows can't find the Qt DLLs when you run it, add `%QT_ROOT_DIR%\bin`
to `PATH` in that prompt, or make the runnable folder below.

**A folder that runs anywhere** (Qt and FFmpeg DLLs included), like the CI zip:

```bat
cmake --preset windows-release
cmake --build --preset windows-release
cmake --install build\windows-release --prefix "%CD%\dist\musica"
dist\musica\bin\musica.exe
```
The prefix must be an absolute path (`%CD%` makes it one): Qt's deploy step
refuses a relative one.

The folder also has the Visual C++ runtime's DLLs, so it runs on a Windows that
never had it installed.

## Portable
The same folder with `platform\windows\portable.txt` copied into it (next to
`bin`, not inside it) is portable: Musica keeps its settings, library, themes,
plugins and caches in a `data` folder there instead of `%LOCALAPPDATA%\Musica`,
and doesn't touch an installed Musica's files (`app/Paths.h`). Deleting
`portable.txt` makes it an ordinary copy again. The `windows` workflow makes
it as `musica-windows-x64-portable` and checks that it writes only to `data`.
Releases carry it as `musica-<version>-windows-x64-portable.zip` (from 0.5.0).

The folder can move (another drive letter, another PC): at each start a
portable copy re-aims the library's cover thumbnails at its own `data\cache`
(`library/Database.cpp`). The albums and playlists folders are kept as full
paths, though, so music on the same USB stick needs choosing again in options
when the stick gets another letter.

## Installer
`platform/windows/installer.iss` packs that folder with
[Inno Setup](https://jrsoftware.org/isinfo.php) 6.7:

```bat
iscc /DVersion=0.5.0-beta.1 platform\windows\installer.iss
```
It makes `dist\musica-0.5.0-beta.1-windows-x64-setup.exe`, which:
- installs for the current user in `%LOCALAPPDATA%\Programs\Musica`, without
  asking for an administrator, with a Start menu entry and an optional desktop
  icon;
- replaces an earlier Musica when there is one (never change its `AppId`);
- leaves the library and settings (`%LOCALAPPDATA%\Musica`) alone, also when
  uninstalling.

When the app gets a new language, add it under `[Languages]` if Inno Setup has
it. The `windows` workflow names the installer after the newest version in
`CHANGELOG.md`, then installs, updates, starts and uninstalls it.

## How FFmpeg is brought in
- `vcpkg.json` asks for FFmpeg with only what Musica uses (`avcodec`,
  `avformat`, `swresample`, plus `zlib` for compressed Matroska tracks),
  pinned to the vcpkg `2026.10.16` release (`builtin-baseline`).
- It's an **LGPL build linked as DLLs**: FFmpeg's native decoders cover mp3,
  flac, aac, ogg/vorbis, opus, alac and wav without any GPL or external codec
  library. Keep it that way: Musica is MIT, and enabling the port's `gpl`
  feature (or linking FFmpeg statically) would change what we can ship.
- `CMakeLists.txt` uses vcpkg's FFmpeg when configured with the vcpkg
  toolchain, and pkg-config (the system FFmpeg) otherwise, so Linux builds are
  unchanged. Under vcpkg it finds the four libraries one by one rather than
  with `find_package(FFMPEG)`: Qt's own `FindFFMPEG.cmake` would be picked up
  instead of vcpkg's, and it leaves out swresample (`swr_init` unresolved).
- To update FFmpeg, move `builtin-baseline` (and `VCPKG_REF` in
  `.github/workflows/windows.yml`) to a newer vcpkg release.
