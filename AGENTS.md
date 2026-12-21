# AGENTS.md

## Overview
Musica: native desktop music player for Windows, macOS and Linux.
Fully native. No web UI, no Electron, no Tauri.

UI source of truth: Figma — https://www.figma.com/design/46oWPbCtSe1vJM8KCuhLwm/Musica-template?node-id=0-1

## Tech stack
- Language: C++
- UI: Qt Quick (QML)
- Audio decoding: FFmpeg (all formats)
- Audio output: Qt Multimedia `QAudioSink` (fed with FFmpeg-decoded PCM)
- Library storage: SQLite via Qt Sql
- Build system: CMake + Ninja, C++20, Qt >= 6.5; FFmpeg via pkg-config (Linux)
  or vcpkg (Windows, `vcpkg.json`), always LGPL and dynamically linked

## Features
Done unless marked *(planned)*; `docs/progress.md` has the details.
- Playback: gapless, crossfade, 10-band equalizer, ReplayGain (tags, or
  loudness measured in the background), shuffle, repeat.
- Library: indexed library (SQLite), rescanned at startup, when a watched
  folder changes, and on F5.
- Playlists: `.m3u8` files in the playlists folder.
- First run: a setup for new installs (folders, close to tray, hotkeys).
- Plugins: Lua plugins installed by dropping their folder in, sandboxed,
  with player control, HTTP, settings, panels and widgets, the library
  (tags, covers, playlists) and audio effects; built-in Lyrics plugin
  (`docs/plugins.md`).
- Integrations: in-app hotkeys, system tray (optional close to tray),
  system-wide media keys (MPRIS on Linux, SMTC on Windows; macOS *(planned)*).
- Packaging: pre-releases on GitHub Releases (dev builds up to 0.4.1, beta
  builds from 0.5.0), all built by CI and with Qt and FFmpeg included: Windows
  zip, portable zip and installer (`docs/windows.md`), Linux AppImage, tarball
  and Flatpak (`docs/linux.md`).

## Architecture
- `app/` — entry point and Qt app setup (`main.cpp`), per-OS data and
  settings paths (`Paths`), in-app hotkeys (`Hotkeys`), JSON themes and the
  recoloured icons (`Themes`), the theme and plugin catalogs'
  browsing and installing (`Catalog`; their page is `ui/CatalogPage.qml`), Lua plugins (`Plugins`, with their sandbox
  and API in `PluginsApi.cpp`, audio effects in `PluginEffects.cpp`;
  `docs/plugins.md`)
- `ui/` — QML views and components (match Figma); `Theme.qml` exposes the
  current theme's colours, fonts and sizes, `themes/` holds the built-in
  themes (format: `docs/themes.md`)
- `audio/` — FFmpeg decoding (`Decoder`), output with gapless, crossfade,
  ReplayGain and equalizer (`AudioEngine`), the queue and settings exposed to
  QML (`Player`), EBU R128 loudness measuring (`Loudness`)
- `library/` — scanner and background loudness measuring (`Library`), tag
  reader (`TagReader`), SQLite schema and migrations (`Database`), album
  model (`AlbumModel`), `.m3u8` playlists (`Playlists`)
- `plugins/` — built-in Lua plugins, compiled into the app (`Plugins` loads
  them from `:/qt/qml/Musica/plugins/`; list each file in `CMakeLists.txt`)
- `third_party/` — bundled libraries built with the app: Lua 5.4
  (`third_party/lua/`, compiled as C++), miniz for reading zips
  (`third_party/miniz/`)
- `platform/` — per-OS bits: launcher entry, package scripts and the Flatpak
  (`linux/`), installer (`windows/`), icons and resources (`windows/`, `macos/`), moving settings
  from older builds (`LegacySettings`), media keys (`MediaKeys`: one
  implementation per OS, `MediaKeys.cpp` is the stub for the rest)

## Build and run
```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/musica
# optional, Linux: launcher entry + icon (needed for the icon on Wayland)
cmake --install build --prefix ~/.local
# optional: API docs with Doxygen (target exists only if doxygen is installed)
cmake --build build --target docs   # -> build/docs/html/index.html
```
Windows (MSVC + vcpkg for FFmpeg): see `docs/windows.md`
(`cmake --preset windows-debug`). CI builds the Windows and Linux packages on
every push (`docs/linux.md` for the Linux ones).

Step-by-step plans live in `docs/steps/` (start with `01-first-window.md`).

## CONTRIBUTING.md: read it, especially "AI usage"
**LOOK VERY CAREFULLY at what `CONTRIBUTING.md` says about AI usage before
every commit, and follow it to the letter.** It is the project's rule, it
applies to AI agents as much as to people, and it overrides any default
habit of yours. Re-read the file each session rather than relying on memory
of it, since it may change. The rest of its rules (conventional commits,
split commits by area, cross-platform changes, no new classes unless needed)
apply to agents too.

## Temporary: files not to commit
Until the user says otherwise, never stage or commit the "Where we left off"
note in `TODO.md`. Remove this section when told.

## Conventions
- Follow the Figma design for all UI.
- The app's name is written "Musica" (or "MUSICA" in the UI), never
  "MÜSICA": the Figma spells it with a Ü in places; drop the umlaut.
- No hard-coded colours or sizes in QML: colours and shared design values are
  `Theme.*` keys (add new ones to `ui/themes/dark.json` and `docs/themes.md`);
  any other number of the layout is `Theme.get("File.object.property", n)`
  (`Theme.duration(...)` for animation lengths). Afterwards run
  `python3 docs/gen-theme-details.py` to update `docs/theme-details.md`.
- New UI text goes through `qsTr()` in QML (`tr()` in C++), as whole
  sentences with `%1` for values; see `docs/translations.md`.
- UI font: Neutral Sans, bundled in `ui/assets/fonts/` (SIL OFL 1.1) and loaded at startup.
- Record every bundled third-party asset (fonts, icons) in `CREDITS.md`.
- App icon: `ui/assets/images/musica.svg` is the source; `platform/windows/musica.ico` and
  `platform/macos/musica.icns` are generated from it (regenerate both when it changes).
- Keep platform-specific code isolated under `platform/`.
- Doc comments in headers use `///` (or `///<` after a member) so Doxygen picks
  them up; plain `//` is for implementation notes and group labels.
- Code style and tests: TBD.

## Open questions
- [ ] Tests and code style
- [x] Database choice: SQLite (Qt Sql)
- [x] Build system: CMake
- [x] Themes: JSON files (`docs/themes.md`), dark by default; no following
  the system's light/dark mode
- [x] Playlist format: `.m3u8` (UTF-8), `#EXTINF` lines, optional picture
  in an `#EXTIMG` line
- [x] Tags and album art: tags read through FFmpeg (`TagReader`); covers from
  embedded pictures, Matroska attachments, or `cover`/`folder`/`front`/`album`
  `.jpg`/`.png` next to the files; embedded ones are copied to the cover cache
