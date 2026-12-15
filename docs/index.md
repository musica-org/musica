## New look, who dis?
# Musica developer documentation {#mainpage}

Musica is a native desktop music player for Windows, macOS and Linux, written
in C++ with Qt Quick (QML), FFmpeg decoding and a SQLite library. These pages
cover its C++ side: the classes, what they do and how they fit together.

## Source layout
- `app/`: entry point and Qt app setup (`main.cpp`), data and settings
  locations, portable mode included (`Paths`), in-app hotkeys (`Hotkeys`),
  themes and their recoloured icons (`Themes`), the theme and plugin catalogs
  (`Catalog`), Lua plugins (`Plugins`)
- `audio/`: FFmpeg decoding (`Decoder`), output with gapless, crossfade,
  ReplayGain and the equalizer (`AudioEngine`), the queue and the settings
  the UI sees (`Player`), EBU R128 loudness (`Loudness`)
- `library/`: folder scanner and background loudness measuring (`Library`),
  tags (`TagReader`), the SQLite schema and migrations (`Database`), the
  album model (`AlbumModel`), `.m3u8` playlists (`Playlists`)
- `platform/`: per-OS bits: media keys (`MediaKeys`: MPRIS on Linux, SMTC on
  Windows), window snapping on Windows (`WindowSnap`), settings from older
  builds (`LegacySettings`)
- `ui/`: QML views and components (not covered here); `plugins/`: the
  built-in Lua plugins; `third_party/`: Lua and miniz

## Guides
- @ref progress "Current progress": what's done, in progress and not started.
- **Related Pages** has the rest: plugins and their API (`docs/plugins.md`),
  the theme format (`docs/themes.md`), translations, the Windows and Linux
  builds and packages, and the step-by-step plans, starting with
  `docs/steps/01-first-window.md`.

## Regenerating these docs
```sh
cmake -B build -G Ninja
cmake --build build --target docs
# then open build/docs/html/index.html
```
On Windows, `cmake --build --preset windows-debug --target docs` does the
same once Doxygen is installed. The settings are in `docs/Doxyfile`, and
Musica's look for these pages (the dark theme's colours and Neutral Sans) in
`docs/doxygen/musica.css`. On every push to `master`, the `docs` workflow
(`.github/workflows/docs.yml`) rebuilds them and publishes them to GitHub
Pages.
