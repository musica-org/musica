# Building on Windows

Musica builds on Windows with MSVC, Qt from the Qt installer and FFmpeg from
[vcpkg](https://vcpkg.io). The `windows` GitHub Actions workflow does the same
on every push and uploads a ready-to-run zip (`musica-windows-x64`).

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
