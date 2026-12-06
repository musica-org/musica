# Changelog

All notable changes to Musica. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), entries come from the
[Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/) history,
and versions follow [Semantic Versioning](https://semver.org/) (dev builds are
`-dev.N` pre-releases).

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

[0.1.0-dev.1]: https://github.com/musica-org/musica/releases/tag/v0.1.0-dev.1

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
