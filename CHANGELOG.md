# Changelog

All notable changes to Musica. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), entries come from the
[Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/) history,
and versions follow [Semantic Versioning](https://semver.org/). Pre-releases
were dev builds (`-dev.N`) up to 0.4.1, and are beta builds (`-beta.N`) from
0.5.0 on.

## [0.4.1-dev.1] - 2026-12-15

A fix for the tray menu on Windows, a Windows installer, and a Linux tarball
with Qt and FFmpeg inside.

### Bug fixes
- **app:** right-clicking the tray icon on Windows shows its menu again;
  Qt had turned native menus off, so there was no menu at all ([5971bd1])

### Packaging
- **windows:** an installer, `musica-<version>-windows-x64-setup.exe`, that
  installs for your user without an administrator; the zip stays, now with
  the Visual C++ runtime in the folder ([a2ad268])
- **linux:** the tarball now has Qt and FFmpeg inside, so it no longer needs
  them from your distribution and runs on any with glibc 2.35 or newer
  ([eb5621d], [6455bb8])
- **ci:** the Windows installer and the Linux tarball are built and tried on
  every push ([2a6482c])

## [0.4.0-dev.1] - 2026-12-14

Fourth dev build: the theme and plugin catalogs inside Musica, update notices
for what's installed from them, and Italian. Expect rough edges.

### Features

**Catalogs**
- "get new plugins" in options › plugins: browse, search, install, update,
  turn on or off and remove plugins from the plugin catalog, with their
  permissions shown before they're installed ([13af071], [ab90bec])
- "get new themes" in options › themes: the same for themes ([9f3e9f8],
  [c88d8b9], [95876ed], [54c73a3])
- Downloads are checked against the catalog's sha256 and unpacked safely:
  nothing outside their folder, no links, size limits ([9f3e9f8])

**Updates**
- The catalogs are looked at when Musica starts and every 30 minutes, and
  when their page opens; options › updates turns the background checks off
  ([1dac3fe], [52398b7])
- Update notices: a message for each new version, a dot on the settings
  button and the options tabs, and a button to the updates ([52398b7])

**Themes**
- The theme in use is reapplied when its files change, and themes added or
  removed show up by themselves ([84202f1], [0c7f2b2])
- What the theme creator's preview needs: a theme's values without choosing
  it, and its icon folders ([0e7b857], [dfef427])

**Translations**
- Italian ([7b1eec1])
- `i18n/musica.ts`, a base file with all the English text to start a language
  from ([f37d37f], [9082f44])

### Bug fixes
- **app:** crash when a running plugin was changed, updated or removed while
  others kept running ([92baddf])
- **ui:** a plugin update that asks for more permissions than the installed
  version asks first ([8cc21a5])
- **ui:** dropdown lists stay inside the window and scroll ([0eaad56])
- **ui:** the catalog pages' search and grid are centred ([1ceacaf]), and the
  filter fits longer translations ([21af3f3])
- **app, ui:** texts are lowercase except proper names ([a48db07], [53ff559])
- **app, ui, plugins:** "..." instead of "…", which the font draws as one dot
  ([8b909c8], [07ee326], [80cd00f])

### Build and CI
- miniz 3.1.2 bundled in `third_party/miniz/`, to read zips ([baf547d])
- Qt's Linguist tools are needed to build, now that there is a translation
  ([7b1eec1]); `update_translations` also refreshes the base file ([f37d37f])

### Documentation
- The catalogs, update notices and background checks in `docs/themes.md`,
  `docs/plugins.md` and the README ([5f07204], [f959533], [6e885d1],
  [fee9482])
- Guidelines for translations ([37f7097], [66ff93f], [3e316ef])

### Known limitations
- The theme catalog is empty for now.
- Updates are only found for themes and plugins installed from the catalogs.
- Musica doesn't update itself yet.
- A change to an audio effect's settings is heard after about a second (the
  music is decoded ahead).
- Not there yet: installers, a macOS build.
- The Linux build links against the system Qt (6.5+) and FFmpeg; it is built
  and tested on Arch only.
- Windows: the build isn't code-signed (SmartScreen warns on first start), and
  Win+Left/Right don't snap the window to half the screen.

## [0.3.0-dev.1] - 2026-12-08

Third dev build: plugins. Lua plugins can control playback, go online, add
settings and side panels, change the library and the sound; Lyrics comes
built in. Expect rough edges.

### Features

**Plugins**
- Lua plugin engine: plugins are folders dropped onto options › plugins or
  into the plugins folder, start off, and show their permissions (internet,
  library, sound) before they're turned on ([c2b9ecb], [aa45438])
- Each plugin runs sandboxed with memory and time limits; one that breaks is
  stopped and turned off with an "oops!" popup, and the rest of Musica
  carries on ([c2b9ecb], [aa45438])
- Playback events and control, HTTP, JSON, settings and toasts for plugins
  ([2afa671], [5786332])
- Plugin settings under their row in options › plugins, and side panels
  opened from a new player bar button, built from widgets drawn with the
  theme ([b1d18ee], [5ca67df])
- Plugins can read the library, change songs' tags and albums' covers (kept
  in the database, the files are never written), make their own playlists
  and add songs to the queue ([c840bbb], [de7506b])
- Audio effects: a plugin's `effect.lua` processes the sound on the decoder
  thread ([3bc006a], [e447639])
- Built-in Lyrics plugin: the playing song's lyrics in a side panel from
  LRCLIB, following along when synced, with settings for how they look
  ([44704db])

**Library**
- Folder changes are checked for every 5 seconds, paused while the window is
  hidden in the tray, with one catch-up scan when it comes back ([915a3c0],
  [666945d])

**Interface**
- The volume slider shows vertically on hovering the speaker icon when the
  player bar is too narrow for it ([622206e])

### Bug fixes
- **ui:** the album page refreshes when a plugin changes the library
  ([49b33fa])

### Build and CI
- Lua 5.4.9 bundled in `third_party/lua/` and compiled as C++ ([55a4773])

### Documentation
- Plans for the plugin engine ([5987fd2], [6cc8a33]) and the watcher
  ([71524ef])
- `docs/plugins.md`: the guide for writing plugins ([d85f841], [660881f],
  [539f95b], [b2ab326], [b43bd8f], [96a2c49])
- The progress page and `AGENTS.md` brought up to date ([3a50a99],
  [96a2c49])

### Known limitations
- Plugins can't be installed from a zip yet, nor downloaded from the app.
- A change to an audio effect's settings is heard after about a second (the
  music is decoded ahead).
- No translations yet: the app is English only until the first language is
  added.
- Not there yet: options › updates, installers, a macOS build.
- The Linux build links against the system Qt (6.5+) and FFmpeg; it is built
  and tested on Arch only.
- Windows: the build isn't code-signed (SmartScreen warns on first start), and
  Win+Left/Right don't snap the window to half the screen.

## [0.2.0-dev.1] - 2026-12-08

Second dev build: sound options, themes, the tray, media keys, a first-run
setup and translation support. Expect rough edges.

### Features

**Playback**
- ReplayGain from the songs' tags (ID3, Vorbis comments, MP4, Matroska, Opus
  R128) and a 10-band equalizer with presets ([77a6d27]), in options › audio
  ([73b091b])
- Songs without ReplayGain tags are measured in the background (EBU R128),
  and the result is stored in the library ([ebae844], [0a61f58], [d47768e])
- "global" ReplayGain: album gain while an album plays in order, track gain
  when the queue mixes songs ([378cdfe], [7b5cc1d])
- ReplayGain is off by default; songs play at their own loudness until a mode
  is picked ([47df555])

**Themes**
- Theme engine: themes are JSON files, four built in (dark, light, oled,
  material expressive) plus your own, from a file or a folder with its own
  icons and font ([f0d6df4])
- Every colour and icon comes from the theme ([8c5dbf3])
- Theme picker in options › themes, with a preview card per theme
  ([2f9c1c2], [b14d373])
- The whole layout can be themed: sizes, spacing, radii and animation
  lengths ([973cac5], [78ef01a]); material expressive uses it for rounder
  shapes ([fc4e5a9])

**Library**
- The library's folders are watched: added, removed and renamed songs show
  up a moment later ([53e7394])
- F5 refreshes the library by hand ([52c0ceb])
- The playlists folder can be chosen, in options › files or in the setup
  ([76a8bce])

**Integrations**
- System tray icon with the current song, previous / play / next, show or
  hide, quit; optional "close to tray" ([92025dc])
- System-wide media keys and the desktop's now-playing controls: MPRIS on
  Linux, System Media Transport Controls on Windows ([cab5a88])

**Interface**
- First-run setup on a new install: albums and playlists folders, close to
  tray, hotkeys ([1b11542]); existing installs skip it ([148c9b1])
- Translation support: every UI string can be translated, one Qt Linguist
  file per language, with a language choice in options › general and at the
  start of the setup that switches at once ([a1852f0], [05e2f1f], [c2de97f],
  [53d5dda])
- Shorter texts in options › audio ([399c662])

### Build and CI
- Qt Widgets linked for the tray menu where the system has no native one
  ([a39f861])
- Translations are compiled into the app when `i18n/` has any; without them
  the build doesn't need Qt Linguist ([a1852f0])

### Refactoring
- A file each for the themes, plugins and updates tabs ([83f8270])

### Documentation
- Plans for the equalizer and ReplayGain, the tray, media keys, watching
  folders and the first-run setup ([74b9fa1], [d664fb7], [6c21604],
  [eaecc88], [efdf640], [a51e630])
- `docs/themes.md` and `docs/theme-details.md`: how themes work and every
  layout key ([6f571ad], [d608aaf])
- `docs/translations.md`: adding a language ([6f97377])
- `AGENTS.md` and the progress page brought up to date ([a0c261b], [9dab885])

### Known limitations
- No translations yet: the app is English only until the first language is
  added.
- The tray and media keys are built for Windows but haven't been tried on a
  real Windows machine yet.
- Not there yet: options › plugins and updates, installers, a macOS build.
- The Linux build links against the system Qt (6.5+) and FFmpeg; it is built
  and tested on Arch only.
- Windows: the build isn't code-signed (SmartScreen warns on first start), and
  Win+Left/Right don't snap the window to half the screen.

## [0.1.0-dev.1] - 2026-12-06

First dev build: a native Qt Quick music player for Windows and Linux.
Expect rough edges.

### Features

**Library**
- First window with the album grid and basic playback ([227d64f])
- Album page, singles, list view and the options screen ([1433394])
- Scan mkv files and read Matroska attachment covers ([7b04075])
- Playlists stored as `.m3u8` files in the playlists folder, readable by other
  players ([717437f])
- One `Musica` folder per OS for the database, cover cache and `settings.ini`
  (Windows: `%LOCALAPPDATA%`, not Roaming); files from earlier builds are
  moved over on first start ([2fe127d])

**Playback**
- Gapless playback, crossfade, global volume and output device choice ([9cb169c])
- Play next, add to queue, jump, remove and clear ([f229e16])
- Seek by a step and toggle mute, for the hotkeys ([92a8815])
- Elapsed and remaining time beside the progress bar ([4ebd62e])
- Shuffle that can be undone, and repeat the queue or one song ([a6b5abb])

**Playlists**
- Playlists grid and playlist page ([05e22b0])
- New playlist button and the empty state from the Figma ([b32a05c])
- Add songs to playlists, and a playlist list view ([6db52ed])
- Save the queue as a playlist from the queue panel ([5866db2])
- Rename, change or remove the picture, delete (to the trash), drag to
  reorder and remove songs; "delete playlist" in the right-click menu ([3cdb24a])
- Playlist pictures from an `#EXTIMG` line, from anywhere on disk ([633e060])

**Interface**
- Queue panel, right-click menu and song action buttons ([9fa53d8])
- "show metadata" popup in the right-click menu ([a4f19c8])
- Bundled Neutral Sans font ([6246cfb])
- Credits tab in options ([cf3df33])
- Audio options tab and a volume slider in the player bar ([be5d3ba])
- Hotkeys tab with rebindable shortcuts ([5ca0354])
- Musica app icon ([fe61afb])

### Bug fixes
- **library:** scan webm and other audio containers ([bb5b075])
- **audio:** the player-bar volume is a share of the global app volume ([76931b6])
- **ui:** grid tiles that grow on hover are no longer cut off ([4b0c2d4])
- **audio:** seeking in `.webm`/`.mkv` files no longer floods the terminal with
  AV1 decoder errors ([8233bf0])
- **playlists:** no "show metadata" when right-clicking a one-song playlist ([aeb24fb])
- **linux:** the launcher starts Musica by its full path, so it works when
  `~/.local/bin` isn't on the desktop's `PATH` ([ebe1d4e])
- **library:** grid tiles are named after the album, and singles are told
  apart from albums ([da729ed])
- **library:** embedded covers no longer vanish after the move to the new
  data folders ([6ac463d])
- **ui:** the window's corners square up when Win+Up maximizes it on
  Windows ([b2bd8b0])
- **windows:** link swresample, which Qt's FFmpeg lookup missed ([0a3b4dc]);
  install to an absolute prefix, as Qt's deploy step requires ([326b4fc])

### Build and CI
- Install rules for the binary, launcher entry and icon ([bb631c8])
- Windows: FFmpeg from vcpkg (LGPL, as DLLs), CMake presets and a CI build
  that uploads a runnable zip ([5d34d43])
- Windows CI installs Qt 6.10.2, the newest version its installer can read ([0e815e9])
- Windows: leave out Qt Multimedia's own FFmpeg, 169 to 150 MB ([04ae871])
- `LICENSE` and `CREDITS.md` ship with the app ([b13c4ef]), and
  `platform/linux/package.sh` packs the Linux tarball ([d701040])
- API docs generated with Doxygen and published to GitHub Pages ([098cf47], [4671752])

### Style
- Rounded, Apple-like corners on the app icon ([72127d6], [a2268eb])
- Credits signature shortened to "made with <3" ([8ee2939])

### Documentation and housekeeping
- MIT license ([c51869f]), `CLAUDE.md` with the project decisions ([e535d28])
- `CREDITS.md` and `TODO.md` ([1848ca5]), a progress page ([129661f]),
  TODO updates ([b47616f], [153813f])
- Placeholder icons for the playlist screens ([26d7953])
- Repository links point at musica-org/musica ([b1c7bcb])
- Contribution guidelines in `CONTRIBUTING.md` ([9c7a18e])
- README with screenshots, install and build instructions

### Known limitations
- Not there yet: equalizer, ReplayGain, watched folders, system-wide media
  keys, tray, mini player, themes, installers, a macOS build.
- The Linux build links against the system Qt (6.5+) and FFmpeg; it is built
  and tested on Arch only, and runs on distributions that ship the same or
  newer versions.
- Windows: the build isn't code-signed (SmartScreen warns on first start), and
  Win+Left/Right don't snap the window to half the screen.

[0.4.1-dev.1]: https://github.com/musica-org/musica/releases/tag/v0.4.1-dev.1
[0.4.0-dev.1]: https://github.com/musica-org/musica/releases/tag/v0.4.0-dev.1
[0.3.0-dev.1]: https://github.com/musica-org/musica/releases/tag/v0.3.0-dev.1
[0.2.0-dev.1]: https://github.com/musica-org/musica/releases/tag/v0.2.0-dev.1
[0.1.0-dev.1]: https://github.com/musica-org/musica/releases/tag/v0.1.0-dev.1

[6455bb8]: https://github.com/musica-org/musica/commit/6455bb8
[eb5621d]: https://github.com/musica-org/musica/commit/eb5621d
[a2ad268]: https://github.com/musica-org/musica/commit/a2ad268
[2a6482c]: https://github.com/musica-org/musica/commit/2a6482c
[5971bd1]: https://github.com/musica-org/musica/commit/5971bd1
[e535d28]: https://github.com/musica-org/musica/commit/e535d28
[c51869f]: https://github.com/musica-org/musica/commit/c51869f
[227d64f]: https://github.com/musica-org/musica/commit/227d64f
[bb5b075]: https://github.com/musica-org/musica/commit/bb5b075
[1433394]: https://github.com/musica-org/musica/commit/1433394
[7b04075]: https://github.com/musica-org/musica/commit/7b04075
[f229e16]: https://github.com/musica-org/musica/commit/f229e16
[9fa53d8]: https://github.com/musica-org/musica/commit/9fa53d8
[a4f19c8]: https://github.com/musica-org/musica/commit/a4f19c8
[6246cfb]: https://github.com/musica-org/musica/commit/6246cfb
[1848ca5]: https://github.com/musica-org/musica/commit/1848ca5
[cf3df33]: https://github.com/musica-org/musica/commit/cf3df33
[fe61afb]: https://github.com/musica-org/musica/commit/fe61afb
[bb631c8]: https://github.com/musica-org/musica/commit/bb631c8
[717437f]: https://github.com/musica-org/musica/commit/717437f
[9cb169c]: https://github.com/musica-org/musica/commit/9cb169c
[be5d3ba]: https://github.com/musica-org/musica/commit/be5d3ba
[72127d6]: https://github.com/musica-org/musica/commit/72127d6
[26d7953]: https://github.com/musica-org/musica/commit/26d7953
[92a8815]: https://github.com/musica-org/musica/commit/92a8815
[5ca0354]: https://github.com/musica-org/musica/commit/5ca0354
[76931b6]: https://github.com/musica-org/musica/commit/76931b6
[05e22b0]: https://github.com/musica-org/musica/commit/05e22b0
[b32a05c]: https://github.com/musica-org/musica/commit/b32a05c
[a2268eb]: https://github.com/musica-org/musica/commit/a2268eb
[4b0c2d4]: https://github.com/musica-org/musica/commit/4b0c2d4
[6db52ed]: https://github.com/musica-org/musica/commit/6db52ed
[8ee2939]: https://github.com/musica-org/musica/commit/8ee2939
[b47616f]: https://github.com/musica-org/musica/commit/b47616f
[098cf47]: https://github.com/musica-org/musica/commit/098cf47
[b1c7bcb]: https://github.com/musica-org/musica/commit/b1c7bcb
[4671752]: https://github.com/musica-org/musica/commit/4671752
[129661f]: https://github.com/musica-org/musica/commit/129661f
[5866db2]: https://github.com/musica-org/musica/commit/5866db2
[4ebd62e]: https://github.com/musica-org/musica/commit/4ebd62e
[8233bf0]: https://github.com/musica-org/musica/commit/8233bf0
[3cdb24a]: https://github.com/musica-org/musica/commit/3cdb24a
[aeb24fb]: https://github.com/musica-org/musica/commit/aeb24fb
[153813f]: https://github.com/musica-org/musica/commit/153813f
[5d34d43]: https://github.com/musica-org/musica/commit/5d34d43
[ebe1d4e]: https://github.com/musica-org/musica/commit/ebe1d4e
[0e815e9]: https://github.com/musica-org/musica/commit/0e815e9
[a6b5abb]: https://github.com/musica-org/musica/commit/a6b5abb
[da729ed]: https://github.com/musica-org/musica/commit/da729ed
[633e060]: https://github.com/musica-org/musica/commit/633e060
[0a3b4dc]: https://github.com/musica-org/musica/commit/0a3b4dc
[9c7a18e]: https://github.com/musica-org/musica/commit/9c7a18e
[326b4fc]: https://github.com/musica-org/musica/commit/326b4fc
[2fe127d]: https://github.com/musica-org/musica/commit/2fe127d
[04ae871]: https://github.com/musica-org/musica/commit/04ae871
[b2bd8b0]: https://github.com/musica-org/musica/commit/b2bd8b0
[6ac463d]: https://github.com/musica-org/musica/commit/6ac463d
[b13c4ef]: https://github.com/musica-org/musica/commit/b13c4ef
[d701040]: https://github.com/musica-org/musica/commit/d701040
[77a6d27]: https://github.com/musica-org/musica/commit/77a6d27
[73b091b]: https://github.com/musica-org/musica/commit/73b091b
[ebae844]: https://github.com/musica-org/musica/commit/ebae844
[0a61f58]: https://github.com/musica-org/musica/commit/0a61f58
[d47768e]: https://github.com/musica-org/musica/commit/d47768e
[378cdfe]: https://github.com/musica-org/musica/commit/378cdfe
[7b5cc1d]: https://github.com/musica-org/musica/commit/7b5cc1d
[47df555]: https://github.com/musica-org/musica/commit/47df555
[f0d6df4]: https://github.com/musica-org/musica/commit/f0d6df4
[8c5dbf3]: https://github.com/musica-org/musica/commit/8c5dbf3
[2f9c1c2]: https://github.com/musica-org/musica/commit/2f9c1c2
[b14d373]: https://github.com/musica-org/musica/commit/b14d373
[973cac5]: https://github.com/musica-org/musica/commit/973cac5
[78ef01a]: https://github.com/musica-org/musica/commit/78ef01a
[fc4e5a9]: https://github.com/musica-org/musica/commit/fc4e5a9
[53e7394]: https://github.com/musica-org/musica/commit/53e7394
[52c0ceb]: https://github.com/musica-org/musica/commit/52c0ceb
[76a8bce]: https://github.com/musica-org/musica/commit/76a8bce
[92025dc]: https://github.com/musica-org/musica/commit/92025dc
[cab5a88]: https://github.com/musica-org/musica/commit/cab5a88
[1b11542]: https://github.com/musica-org/musica/commit/1b11542
[148c9b1]: https://github.com/musica-org/musica/commit/148c9b1
[a1852f0]: https://github.com/musica-org/musica/commit/a1852f0
[05e2f1f]: https://github.com/musica-org/musica/commit/05e2f1f
[c2de97f]: https://github.com/musica-org/musica/commit/c2de97f
[53d5dda]: https://github.com/musica-org/musica/commit/53d5dda
[399c662]: https://github.com/musica-org/musica/commit/399c662
[a39f861]: https://github.com/musica-org/musica/commit/a39f861
[83f8270]: https://github.com/musica-org/musica/commit/83f8270
[74b9fa1]: https://github.com/musica-org/musica/commit/74b9fa1
[d664fb7]: https://github.com/musica-org/musica/commit/d664fb7
[6c21604]: https://github.com/musica-org/musica/commit/6c21604
[eaecc88]: https://github.com/musica-org/musica/commit/eaecc88
[efdf640]: https://github.com/musica-org/musica/commit/efdf640
[a51e630]: https://github.com/musica-org/musica/commit/a51e630
[6f571ad]: https://github.com/musica-org/musica/commit/6f571ad
[d608aaf]: https://github.com/musica-org/musica/commit/d608aaf
[6f97377]: https://github.com/musica-org/musica/commit/6f97377
[a0c261b]: https://github.com/musica-org/musica/commit/a0c261b
[9dab885]: https://github.com/musica-org/musica/commit/9dab885
[c2b9ecb]: https://github.com/musica-org/musica/commit/c2b9ecb
[aa45438]: https://github.com/musica-org/musica/commit/aa45438
[2afa671]: https://github.com/musica-org/musica/commit/2afa671
[5786332]: https://github.com/musica-org/musica/commit/5786332
[b1d18ee]: https://github.com/musica-org/musica/commit/b1d18ee
[5ca67df]: https://github.com/musica-org/musica/commit/5ca67df
[c840bbb]: https://github.com/musica-org/musica/commit/c840bbb
[de7506b]: https://github.com/musica-org/musica/commit/de7506b
[3bc006a]: https://github.com/musica-org/musica/commit/3bc006a
[e447639]: https://github.com/musica-org/musica/commit/e447639
[44704db]: https://github.com/musica-org/musica/commit/44704db
[915a3c0]: https://github.com/musica-org/musica/commit/915a3c0
[666945d]: https://github.com/musica-org/musica/commit/666945d
[622206e]: https://github.com/musica-org/musica/commit/622206e
[49b33fa]: https://github.com/musica-org/musica/commit/49b33fa
[55a4773]: https://github.com/musica-org/musica/commit/55a4773
[5987fd2]: https://github.com/musica-org/musica/commit/5987fd2
[6cc8a33]: https://github.com/musica-org/musica/commit/6cc8a33
[71524ef]: https://github.com/musica-org/musica/commit/71524ef
[d85f841]: https://github.com/musica-org/musica/commit/d85f841
[660881f]: https://github.com/musica-org/musica/commit/660881f
[539f95b]: https://github.com/musica-org/musica/commit/539f95b
[b2ab326]: https://github.com/musica-org/musica/commit/b2ab326
[b43bd8f]: https://github.com/musica-org/musica/commit/b43bd8f
[96a2c49]: https://github.com/musica-org/musica/commit/96a2c49
[3a50a99]: https://github.com/musica-org/musica/commit/3a50a99
[13af071]: https://github.com/musica-org/musica/commit/13af071
[ab90bec]: https://github.com/musica-org/musica/commit/ab90bec
[9f3e9f8]: https://github.com/musica-org/musica/commit/9f3e9f8
[c88d8b9]: https://github.com/musica-org/musica/commit/c88d8b9
[95876ed]: https://github.com/musica-org/musica/commit/95876ed
[54c73a3]: https://github.com/musica-org/musica/commit/54c73a3
[1dac3fe]: https://github.com/musica-org/musica/commit/1dac3fe
[52398b7]: https://github.com/musica-org/musica/commit/52398b7
[84202f1]: https://github.com/musica-org/musica/commit/84202f1
[0c7f2b2]: https://github.com/musica-org/musica/commit/0c7f2b2
[0e7b857]: https://github.com/musica-org/musica/commit/0e7b857
[dfef427]: https://github.com/musica-org/musica/commit/dfef427
[7b1eec1]: https://github.com/musica-org/musica/commit/7b1eec1
[f37d37f]: https://github.com/musica-org/musica/commit/f37d37f
[9082f44]: https://github.com/musica-org/musica/commit/9082f44
[92baddf]: https://github.com/musica-org/musica/commit/92baddf
[8cc21a5]: https://github.com/musica-org/musica/commit/8cc21a5
[0eaad56]: https://github.com/musica-org/musica/commit/0eaad56
[1ceacaf]: https://github.com/musica-org/musica/commit/1ceacaf
[21af3f3]: https://github.com/musica-org/musica/commit/21af3f3
[a48db07]: https://github.com/musica-org/musica/commit/a48db07
[53ff559]: https://github.com/musica-org/musica/commit/53ff559
[8b909c8]: https://github.com/musica-org/musica/commit/8b909c8
[07ee326]: https://github.com/musica-org/musica/commit/07ee326
[80cd00f]: https://github.com/musica-org/musica/commit/80cd00f
[baf547d]: https://github.com/musica-org/musica/commit/baf547d
[5f07204]: https://github.com/musica-org/musica/commit/5f07204
[f959533]: https://github.com/musica-org/musica/commit/f959533
[6e885d1]: https://github.com/musica-org/musica/commit/6e885d1
[fee9482]: https://github.com/musica-org/musica/commit/fee9482
[37f7097]: https://github.com/musica-org/musica/commit/37f7097
[66ff93f]: https://github.com/musica-org/musica/commit/66ff93f
[3e316ef]: https://github.com/musica-org/musica/commit/3e316ef
