# Current progress {#progress}

Where Musica stands, as of 4 December 2026. Update this page when a feature
lands. The detailed plans are under `docs/steps/`, and the short-term to-do
list is `TODO.md`.

## Done
| Area | What works | Plan |
|------|------------|------|
| Window and library | Album grid and list views, album page, singles, empty state | `01-first-window.md`, `02-views-and-options.md` |
| Library scanning | Scans folders into SQLite and reads tags and covers, including webm and mkv (Matroska attachment covers) | `01-first-window.md` |
| Playback | FFmpeg decoding, `QAudioSink` output, play / pause / seek, elapsed and remaining time beside the progress bar | `01-first-window.md` |
| Queue | Queue panel, play next, add to queue, jump, remove, clear, right-click menu, "show metadata" popup | `03-queue.md` |
| Audio options | Gapless playback, crossfade, global volume, output device | `05-audio-options.md` |
| Hotkeys | In-app shortcuts that you can rebind in Options › hotkeys | `06-hotkeys.md` |
| Playlists | m3u8 storage, playlists grid and list, playlist page, new playlist, add songs to a playlist, save the queue as a playlist, rename, picture, delete, reorder and remove songs | `04-playlists.md` |
| Options | Files, audio, hotkeys and credits tabs | `02-views-and-options.md` |
| App icon and font | Musica icon on all three platforms, bundled Neutral Sans | n/a |
| Docs | Doxygen API docs, published to GitHub Pages on every push to `master` | n/a |

## In progress
- **Windows port** (`docs/windows.md`): builds with MSVC, FFmpeg from vcpkg,
  CI zip on every push. Not yet run on a real Windows machine.

## Not started
- **Playback:** shuffle, repeat, equalizer, ReplayGain
- **Library:** watching folders for changes (today the library is scanned, not watched)
- **Integrations:** system-wide media keys, system tray, mini player
- **Options:** themes, plugins and updates tabs
- **Packaging:** only dev builds for now

## Known issues
- The Linux launcher fails with "could not find the program musica" when
  `~/.local/bin` isn't on the desktop's `PATH` (`Exec=musica` in
  `platform/linux/musica.desktop`).
