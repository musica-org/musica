  <p align="center">
  <img src="ui/assets/images/musica.svg" width="128" alt="Musica logo">
</p>

<h1 align="center">MUSICA</h1>

<p align="center">
  The music player for the people
</p>

<p align="center">
  <a href="https://github.com/musica-org/musica/actions/workflows/windows.yml"><img src="https://github.com/musica-org/musica/actions/workflows/windows.yml/badge.svg" alt="Windows build"></a>
  <a href="https://musica-org.github.io/musica/"><img src="https://img.shields.io/badge/docs-online-blue" alt="Docs"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/musica-org/musica" alt="License"></a>
  <br>
  <img src="https://img.shields.io/badge/Claude%20Code-%23D97757.svg?style=for-the-badge&logo=claudecode&logoColor=white" alt="Claude Code">
  <img src="https://img.shields.io/badge/c%2B%2B-%2300599C.svg?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++">
  <img src="https://img.shields.io/badge/Qt-%23217346.svg?style=for-the-badge&logo=Qt&logoColor=white" alt="Qt">
  <img src="https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white" alt="CMake">
</p>

<p align="center">
  <a href="#installation">Install</a> ·
  <a href="#features">Features</a> ·
  <a href="https://musica-org.github.io/musica/">Docs</a> ·
  <a href="#contributing">Contributing</a>
</p>

![The albums grid](docs/images/library.png)

---

## Table of contents
- [About](#about)
- [Features](#features)
- [Screenshots](#screenshots)
- [Installation](#installation)
- [Building from source](#building-from-source)
- [Usage](#usage)
- [Configuration](#configuration)
- [Keyboard shortcuts](#keyboard-shortcuts)
- [Supported formats](#supported-formats)
- [Roadmap](#roadmap)
- [FAQ](#faq)
- [Contributing](#contributing)
- [Documentation](#documentation)
- [Credits](#credits)
- [License](#license)

## About
Musica is a desktop music player for your own files, on Windows, macOS and
Linux. Point it at your music folder and it builds a library of your albums
and singles, with their covers, and plays them through FFmpeg, so just about
any audio file works.

It's built in C++ using Qt Quick, and your playlists are plain `.m3u8` files that other music players can open too. It works offline: Musica itself only goes online for the theme and plugin catalogs, when you browse them and to look for updates every 30 minutes (Options › updates turns that off). Plugins go online only if you allow it.

> [!NOTE]
> Early development: these are dev builds. Expect things to not work, be missing, be still in development, or straight up break.

## Features
### Library
- **Albums and singles**: your music folder becomes a grid (or list) of albums
  with their covers; songs without an album tag show up as singles
- **Covers from anywhere**: embedded art, Matroska attachments, or a `cover.jpg` / `folder.jpg` next to the files
- **Downloaded audio too**: webm, mkv and mp4 files with an audio track are picked up like any other song

### Playback
- **Gapless playback**: albums play with no silence between songs
- **Crossfade**: blend the end of one song into the next
- **Shuffle and repeat**: shuffle that can be undone, repeat the queue or one song
- **Queue**: play next, add to queue, jump, remove and clear
- **Output device and volume**: pick where the sound goes, with a global volume
- **ReplayGain**: songs (or whole albums) play at about the same loudness,
  using the gain your tagger wrote into the files, or measuring the songs
  that have none (in the background, without touching the files)
- **Equalizer**: 10 bands with presets

### Playlists
- **Plain files**: stored as `.m3u8`, readable by other players
- **Make them your own**: rename, give them a picture, drag songs to reorder
- **From the queue**: save whatever is playing as a new playlist

### Interface
- **Keyboard first**: shortcuts for everything, rebindable in Options › hotkeys
- **Song details**: "show metadata" from any right-click menu

## Screenshots
| Albums, list view | Playlists |
|---|---|
| ![The albums in the list view](docs/images/list.png) | ![The playlists grid](docs/images/playlists.png) |

(The albums and covers are made up for the screenshots.)

## Installation
Download the build for your system from
[Releases](https://github.com/musica-org/musica/releases).

From 0.5.0, releases are beta builds (before, dev builds): Musica has all its
main features and is ready to be used and tested, but it can still have bugs,
and things can change between versions.
Please report what you find in
[Issues](https://github.com/musica-org/musica/issues).

### Windows
Run `musica-<version>-windows-x64-setup.exe`: it installs Musica for your user,
without asking for an administrator, and updates the one you have.

Or, without installing, unzip `musica-<version>-windows-x64.zip` anywhere and
run `musica\bin\musica.exe`. Qt and FFmpeg come with both.

For a USB stick, or to keep Musica's files in one place, take
`musica-<version>-windows-x64-portable.zip`: it keeps its settings, library and
plugins in a `data` folder next to it, and leaves an installed Musica alone.

### macOS
No build yet (I don't have a Mac): see [Building from source](#building-from-source).

### Linux
Three packages, all with Qt and FFmpeg included:

- **AppImage**: make `musica-<version>-linux-x86_64.AppImage` executable and
  run it. One file, nothing to install.
- **Flatpak**: `flatpak install musica-<version>-linux-x86_64.flatpak`, with
  [Flathub](https://flathub.org/setup) set up (Qt comes from there). It shows
  up in the app menu.
- **Tarball**: unpack `musica-<version>-linux-x86_64.tar.gz` and run
  `musica/musica`.

The AppImage and the tarball need glibc 2.35 or newer: Ubuntu 22.04, Debian 12,
Fedora 36, or anything more recent.

## Building from source

### Requirements
- A C++20 compiler (GCC, Clang or MSVC 2022)
- CMake 3.21+ and Ninja
- Qt 6.5+ with the Quick, Multimedia, Sql, Concurrent and Svg modules
- FFmpeg (libavformat, libavcodec, libavutil, libswresample), as shared
  libraries; found with pkg-config on Linux and macOS, from vcpkg on Windows

<details>
<summary>Arch Linux</summary>

```sh
sudo pacman -S base-devel cmake ninja qt6-base qt6-declarative qt6-multimedia qt6-svg ffmpeg
```
</details>

<details>
<summary>Windows</summary>

MSVC, Qt and FFmpeg from vcpkg: see [docs/windows.md](docs/windows.md)
(`cmake --preset windows-release`).
</details>

### Build
```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/musica
```

- Add Musica to the app menu, with its icon (Linux):
  `cmake --install build --prefix ~/.local`
- Make the Linux packages (AppImage, tarball, Flatpak): see
  [docs/linux.md](docs/linux.md)
- API docs, if Doxygen is installed: `cmake --build build --target docs`

## Usage
1. Start Musica. It scans your Music folder (`~/Music`, or `Music` in your user
   folder on Windows) right away.
2. If your music lives elsewhere, open Options (the gear, or `Ctrl+,`) › files
   and change the albums folder, or add more folders.
3. Click an album to open it, then double-click a song to play it (or "play"
   for the whole album). Right-click
   anything for "play next", "add to queue", "add to playlist" and more.
4. The queue is behind the ☰ button in the player bar; save it as a playlist
   from there.

## Configuration
Settings are changed in the app (Options). This is where Musica keeps its files:

| What | Linux | macOS | Windows |
|---|---|---|---|
| Settings (`settings.ini`) | `~/.config/Musica/` | `~/Library/Preferences/Musica/` | `%LOCALAPPDATA%\Musica\` |
| Library database | `~/.local/share/Musica/` | `~/Library/Application Support/Musica/` | `%LOCALAPPDATA%\Musica\` |
| Cover cache | `~/.cache/Musica/` | `~/Library/Caches/Musica/` | `%LOCALAPPDATA%\Musica\cache\` |
| Playlists | `Playlists/` in your albums folder | same | same |

Linux follows `$XDG_CONFIG_HOME`, `$XDG_DATA_HOME` and `$XDG_CACHE_HOME`. The
Flatpak has its own, in `~/.var/app/io.github.musica_org.Musica/`.

## Keyboard shortcuts
| Action | Shortcut |
|---|---|
| Play / pause | `Space` |
| Next / previous song | `Ctrl+→` / `Ctrl+←` |
| Skip forward / back 5 s | `→` / `←` |
| Volume up / down | `Ctrl+↑` / `Ctrl+↓` |
| Mute | `M` |
| Shuffle on / off | `S` |
| Repeat: off / queue / song | `R` |
| Show / hide the queue | `Q` |
| Options | `Ctrl+,` |
| Go back | `Esc` |
| Refresh the library | `F5` |

Every shortcut can be changed in Options › hotkeys. They work while Musica's
window has focus. The keyboard's media keys (play/pause, next, previous) work
anywhere, also with the window hidden in the tray: on Linux through MPRIS,
on Windows through the system's media controls.

## Supported formats
- **Audio:** mp3, flac, ogg/oga, opus, m4a, aac, wav, aif/aiff, wma, ape, wv,
  mka, alac, mpc, tta, spx, ac3, caf, m4b, and the audio in webm/weba, mp4 and
  mkv files (anything FFmpeg can decode, among these extensions)
- **Tags:** whatever FFmpeg reads: ID3v2, Vorbis comments, MP4 and Matroska tags
- **Cover art:** embedded pictures, Matroska attachments, or `cover`, `folder`,
  `front` or `album` `.jpg`/`.png` in the album's folder
- **Playlists:** `.m3u8`, with an optional picture (`#EXTIMG`)

## Roadmap
- [x] Library with albums, singles and covers
- [x] Gapless playback, crossfade, queue, shuffle and repeat
- [x] Playlists
- [x] Rebindable shortcuts
- [x] Windows build
- [x] Equalizer and ReplayGain
- [x] Watching folders for changes
- [x] System-wide media keys (Linux, Windows) and system tray
- [x] Themes
- [x] Windows installer, AppImage and Flatpak
- [ ] macOS build

Full progress: [docs/progress.md](docs/progress.md).

## FAQ
<details>
<summary>Does it stream from Spotify, YouTube or anything online?</summary>

No. Musica plays files on your computer.
</details>

<details>
<summary>Why isn't my song showing up?</summary>

Check that its folder is in Options › files and that its extension is in
[Supported formats](#supported-formats). Files without an audio track are
skipped.
</details>

<details>
<summary>Windows says it protected my PC when I start Musica.</summary>

Dev builds aren't code-signed yet. Click "More info", then "Run anyway".
</details>

## Contributing
Bug reports and ideas are welcome as
[issues](https://github.com/musica-org/musica/issues), with steps to reproduce
for bugs. Before sending code, read [CONTRIBUTING.md](CONTRIBUTING.md):
Conventional Commits, one commit per area, every change has to work on
Windows, macOS and Linux, and AI agents sign their commits with their own name.

## Documentation
- API docs: https://musica-org.github.io/musica/
- Design (Figma): https://www.figma.com/design/46oWPbCtSe1vJM8KCuhLwm/Musica-template?node-id=0-1
- Progress: [docs/progress.md](docs/progress.md); step-by-step plans in [docs/steps/](docs/steps/)
- Windows build and installer: [docs/windows.md](docs/windows.md)
- Linux packages: [docs/linux.md](docs/linux.md)

## Credits
Font: [Neutral Sans](https://barryshawn.com/) by Barry Shawn. Icons: Material
Symbols by Google. Built on [Qt](https://www.qt.io/) and
[FFmpeg](https://ffmpeg.org/). Full list, with licenses, in
[CREDITS.md](CREDITS.md).

## License
MIT. See [LICENSE](LICENSE). Qt and FFmpeg are LGPL and dynamically linked.
