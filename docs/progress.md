# Current progress {#progress}

Where Musica stands, as of 15 December 2026. Update this page when a feature
lands. The detailed plans are under `docs/steps/`, and the short-term to-do
list is `TODO.md`.

## Done
| Area | What works | Plan |
|------|------------|------|
| Window and library | Album grid and list views, album page, singles, empty state | `01-first-window.md`, `02-views-and-options.md` |
| Library scanning | Scans folders into SQLite at startup, when they change, and on F5, and reads tags and covers, including webm and mkv (Matroska attachment covers) | `01-first-window.md` |
| Playback | FFmpeg decoding, `QAudioSink` output, play / pause / seek, elapsed and remaining time beside the progress bar | `01-first-window.md` |
| Queue | Queue panel, play next, add to queue, jump, remove, clear, right-click menu, "show metadata" popup | `03-queue.md` |
| Audio options | Gapless playback, crossfade, global volume, output device | `05-audio-options.md` |
| Equalizer and ReplayGain | 10-band equalizer with presets; ReplayGain (track or album) from the files' tags, Opus R128 included, or from loudness Musica measures in the background (EBU R128) | `08-equalizer-replaygain.md` |
| Shuffle and repeat | Shuffle that can be undone, repeat the queue or one song, gapless either way | `07-shuffle-repeat.md` |
| Hotkeys | In-app shortcuts that you can rebind in Options › hotkeys | `06-hotkeys.md` |
| Playlists | m3u8 storage, playlists grid and list, playlist page, new playlist, add songs to a playlist, save the queue as a playlist, rename, picture, delete, reorder and remove songs | `04-playlists.md` |
| Options | General, files, audio, hotkeys, themes and credits tabs | `02-views-and-options.md` |
| Themes | JSON themes: four built-in (dark, light, OLED, Material Expressive) and the user's own (zips put in the themes folder are unpacked), every colour and icon themed, own fonts and icons | `docs/themes.md` |
| System tray | Tray icon with the current song, previous / play / next, show or hide the window, quit; optional close to tray | `09-tray.md` |
| Media keys | The keyboard's media keys and the desktop's now-playing controls, with the window in the background or hidden: MPRIS on Linux, System Media Transport Controls on Windows | `10-media-keys.md` |
| Watching folders | The library's folders are watched; new, removed and renamed songs and folders show up a moment later; F5 rescans by hand | `11-watching-folders.md` |
| First-run setup | Welcome screen and five steps on a new install: albums folder, playlists folder, close to tray, hotkeys; the playlists folder can now be chosen | `12-first-run.md` |
| Plugins | Lua plugins dropped into Options › plugins (folders or zips), sandboxed (memory and time limits, crashes stop only the plugin): playback events and control, HTTP, JSON, settings, toasts, side panels and settings built from widgets, the library (reading, tag and cover changes kept in the database, playlists, the queue) and audio effects on the decoder thread; built-in Lyrics plugin (LRCLIB) | `13-plugins.md`, `docs/plugins.md` |
| Catalogs | Browse, install, update and remove themes and plugins from `musica-org/themes` and `musica-org/plugins`, each download checked against the catalog's sha256; updates looked for at startup and every 30 minutes, with notices (Options › updates turns it off) | `docs/themes.md`, `docs/plugins.md` |
| Translations | English and Italian; every UI string translatable; one Qt Linguist file per language, built into the app, from a base file (`i18n/musica.ts`); language choice in Options › general and at the start of the setup, switching at once | `docs/translations.md` |
| App icon and font | Musica icon on all three platforms, bundled Neutral Sans | n/a |
| Docs | Doxygen API docs, published to GitHub Pages on every push to `master` | n/a |
| Windows port | Builds with MSVC, FFmpeg from vcpkg, CI zip on every push; tested on a real Windows machine | `docs/windows.md` |
| Data folders | One `Musica` folder per OS for the database, covers and `settings.ini`; earlier files moved over | n/a |
| Release packaging | Built by CI, with Qt and FFmpeg included: Windows zip, portable zip and installer, Linux AppImage, tarball and Flatpak | `docs/windows.md`, `docs/linux.md` |

## Released
Pre-releases were dev builds up to 0.4.1; from 0.5.0 they are beta builds
(`v0.5.0-beta.1`, "Beta 0.5.0").

- **Dev build 0.1.0** (`v0.1.0-dev.1`, 6 December 2026): Windows zip and
  Linux tarball.
- **Dev build 0.2.0** (`v0.2.0-dev.1`, 8 December 2026): Windows zip and
  Linux tarball; equalizer, ReplayGain, themes, tray, media keys, folder
  watching, first-run setup and translation support.
- **Dev build 0.3.0** (`v0.3.0-dev.1`, 8 December 2026): Windows zip and
  Linux tarball; Lua plugins (playback, HTTP, settings, panels, the
  library, audio effects) and the built-in Lyrics plugin.
- **Dev build 0.4.0** (`v0.4.0-dev.1`, 14 December 2026): Windows zip and
  Linux tarball; the theme and plugin catalogs, update notices and the
  Italian translation.
- **Dev build 0.4.1** (`v0.4.1-dev.1`, 15 December 2026): Windows zip and
  installer, Linux tarball with Qt and FFmpeg inside; the tray menu on
  Windows.

## Not started
- **Integrations:** media keys on macOS (there is no macOS build yet)
- **Options:** updates of Musica itself (the updates tab only covers themes and plugins)
- **Packaging:** Flathub, an AUR package, a macOS build, code signing

## Known issues
- Windows: Win+Left/Right don't snap the frameless window to half the screen.
