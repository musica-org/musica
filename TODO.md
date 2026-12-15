# TODO

## Next time

### Playlists (see `docs/steps/04-playlists.md`)
- [x] Save the queue as a playlist ("save" in the queue panel)
- [x] Rename a playlist
- [x] Change or remove a playlist's picture
- [x] Delete a playlist (to the trash, with confirmation)
- [x] Drag to reorder songs
- [x] Remove a song from a playlist (button and right-click)

### Windows port (see `docs/windows.md`)
- [x] FFmpeg from vcpkg, CMake presets, MSVC /utf-8, deploy step, CI zip
- [x] First green run of the `windows` workflow (2026-12-04, run 47407207336,
      zip `musica-windows-x64` in its Artifacts). Took two fixes:
  - [x] Link swresample: Qt's FindFFMPEG.cmake only finds avcodec, avformat
        and avutil, so FFmpeg's libraries are looked up directly (`0a3b4dc`)
  - [x] `cmake --install` needs an absolute `--prefix`: Qt's deploy script
        refuses a relative one ("Given qt.conf path is not an absolute path");
        fixed in the workflow and `docs/windows.md` (`326b4fc`)
- [ ] CI warning: `ilammy/msvc-dev-cmd@v1` targets Node 20 (deprecated, forced
      onto Node 24); bump or replace it when a newer version is out
- [ ] Move CI to Qt 6.12 once aqtinstall can read the new download layout
      (pinned to 6.10.2 in `windows.yml`, see the comment there)
- [x] Local Windows build setup: VS 2022 Build Tools, Ninja, Qt 6.10.2 +
      qtmultimedia (aqtinstall, `C:\Qt`), vcpkg 2026.10.16
- [x] Build and run on the Windows partition: `windows-release` builds,
      installs to `dist\musica` and the window opens (2026-12-05)
- [x] Go through the app on Windows (frameless window, fonts, playback,
      playlists, trash, hotkeys): all fine (2026-12-06)
- [ ] Low priority: Win+Left/Right don't snap the frameless window to half
      the screen (Win+Up/Down maximize and minimize fine). Probably needs the
      native `WS_THICKFRAME` / `WS_MAXIMIZEBOX` styles kept on the window
      under `platform/windows/`
- [x] Default paths per OS (`app/Paths.h`): one `Musica` folder instead of
      `Musica/Musica`, Windows data in Local (not Roaming), settings.ini on
      every OS, old files moved over on first start (checked on Windows)
- [x] Check that move on Linux (`~/.local/share/Musica/Musica`,
      `~/.config/Musica/Musica.conf`) with the real library (2026-12-06):
      library and settings fine; embedded covers vanished because tracks kept
      the old absolute `cover_path`, fixed by schema v4 in `Database.cpp`
- [x] Drop Qt Multimedia's own FFmpeg from the deploy (`ffmpegmediaplugin.dll`,
      avcodec-61, avformat-61, avutil-59, swresample-5, swscale-8; avutil-61 is
      ours): playback fine on `windowsmediaplugin`, 169 -> 150 MB (2026-12-06)
- [ ] Try the tray and media keys on Windows (both built, untried there)
- [x] Windows installer

### Still waiting from earlier
- [x] Fix the launcher's "could not find the program musica" error
      (`Exec=musica` isn't found when `~/.local/bin` isn't on the desktop's PATH)
- [x] Shuffle / repeat
- [x] Media keys (system-wide): MPRIS on Linux, SMTC on Windows
      (`docs/steps/10-media-keys.md`)
- [ ] Media keys: try them on Windows (keyboard keys, the volume flyout's
      media panel with the cover, with the window hidden in the tray)
- [ ] Media keys on macOS, once there is a macOS build
- [x] Watching folders, and F5 to refresh the library
      (`docs/steps/11-watching-folders.md`)
- [x] Watcher: look for new album entries every 5 seconds, only while the
      app isn't hidden in the tray (minimized, maximized, background or
      foreground); one scan catches up when the window comes back
      (`docs/steps/11-watching-folders.md`)
- [x] System tray: icon with the current song, previous / play / next,
      show or hide, quit; "close to tray" in Options › general, off by default
      (`docs/steps/09-tray.md`)
- [x] First boot: a first-run setup that asks the things worth asking up
      front: albums and playlists folders, close to tray, hotkeys
      (`docs/steps/12-first-run.md`)
- [x] Options › themes: theme engine, four built-in themes (`docs/themes.md`)
- [x] Themes: make the layout themeable (sizes, spacing, radii, motion)
- [x] Options › plugins (comes with the plugin engine, see 0.3.0 below)
- [x] Options › updates

### Now: equalizer and ReplayGain
- [x] Equalizer (`docs/steps/08-equalizer-replaygain.md`)
- [x] ReplayGain
- [x] Measure the loudness of songs without ReplayGain tags (EBU R128, in the
      background after a scan; stored in the library, files untouched)

### 0.3.0: plugin engine
- [x] Build the plugin engine, the main feature of the 0.3.0 dev build,
      and fill Options › plugins with it (`docs/steps/13-plugins.md`):
  - [x] 1. Engine: Lua, sandbox, crashes, Options › plugins, drop in
  - [x] 2. Playback: events, player control, HTTP, toasts
  - [x] 3. UI: widgets, plugin settings, panels
  - [x] 4. Library and tags: overrides (schema v6), covers, playlists
  - [x] 5. Audio effects on the decoder thread
  - [x] 6. Docs (`docs/plugins.md`) and the 0.3.0 dev build

### Sharing themes and plugins (catalogs: `musica-org/themes`, `musica-org/plugins`)
- [x] Catalog repos: one entry per theme or plugin, checked by
  `tools/check.py` in CI, published as `index.json` on GitHub Pages
- [x] Browse and install themes from the catalog (options › themes)
- [x] Browse and install plugins, with their permissions shown before install
- [x] Update notices for installed themes and plugins
- [ ] Plugin publisher: packs a plugin's folder as the zip, fills in its
  catalog entry (sha256, version and permissions from `plugin.json`) and
  opens the pull request
- [ ] Theme creator: "share", the same for themes
- [ ] Link the catalogs from `docs/themes.md` and `docs/plugins.md`

### Translations
- [x] Translation engine: one Qt Linguist `.ts` file per language
      (`i18n/musica_<code>.ts`), compiled into the app, and a language choice
      in Options › general that switches at once (`docs/translations.md`)
- [x] Every UI string through `qsTr()` / `tr()`
- [x] Language choice as the first screen of the setup (when there are
      translations)
- [x] A first language (Italian)

### 0.4.1-dev.1 (draft release "Emergency Update 0.4.1", not published)
- [x] Tray right-click menu on Windows (`5971bd1`), version 0.4.1, changelog
- [x] Windows zip and `-setup.exe` (run 49353880285, on 774d79a) attached to
      the draft
- [x] Linux tarball attached too (run 49500030790, on 6455bb8): it crashed on
      X11 because it carried an old `libxkbcommon-x11` with the system's newer
      `libxkbcommon`; both are bundled now (`6455bb8`)
- [x] The draft's text has a "Downloads" section, like 0.4.0's
- [x] Published 15 December 2026, tag on `13161b1`

### 1.0: the first major release
Scope not settled yet: the core is a stable Windows and Linux release;
macOS and code signing are in or out depending on a Mac and SignPath.
- [ ] Flatpak building in CI (see "Linux packages for 0.5" below)
- [ ] Try the tray and media keys on Windows
- [ ] `ThemeThumbnail.qml` warnings at startup (see "Small things" below)
- [ ] Musica updating itself (the updates tab only covers themes and plugins)
- [ ] Tests and a code style (open question in `AGENTS.md`)
- [ ] Plugin publisher and theme creator "share", catalogs linked from
      `docs/themes.md` and `docs/plugins.md` (see "Sharing" above)
- [ ] Flathub
- [ ] Windows code signing (SignPath Foundation first)
- [ ] macOS build, and media keys there
- [ ] Win+Left/Right snapping (low priority)

### Linux packages for 0.5
- [x] Tarball segfaults on start in the `try` job (fixed in `6455bb8`); the
      AppImage starts too
- [ ] Flatpak doesn't build in CI: `bwrap ... rofiles ... Permission denied`
      on the FFmpeg module (try `flatpak-builder --disable-rofiles-fuse`)
- [ ] AppImage and Flatpak ship from 0.5, not 0.4.1; the README already
      lists them as downloads

### Small things seen on the way
- [ ] `ThemeThumbnail.qml:37-39`: "Unable to assign [undefined] to QColor"
      at startup on Windows (theme previews in options › themes)
- [ ] `dist\musica` on the Windows partition is a stale Dec 5 build; make it
      again from `windows-release` before using it

### Packaging (later)
- [x] Package Qt and FFmpeg inside Musica (`docs/linux.md`)
- [x] Linux: AppImage
- [x] Linux: Flatpak
- [ ] Linux: put the Flatpak on Flathub
- [x] Windows: installer (`platform/windows/installer.iss`); try it on the
  Windows partition
- [ ] Windows: portable version (keeps its settings and library next to the
      exe instead of `%LOCALAPPDATA%`)
- [ ] Windows code signing, so SmartScreen stops warning: look at SignPath
      Foundation (free for open-source projects) before paying for a
      certificate

## Reminders
- [ ] Check whether "show metadata" also shows up when albums are put on the
      player (right-click on an album, e.g. a one-song album, in the albums
      grid/list)
- [ ] Stylize the shit out of the Doxygen docs (custom CSS, header and footer,
      Neutral Sans, Musica colors and icon, so they look like the app)
- [X] Thank Barry Shawn for the Neutral Sans font: https://barryshawn.com/
- [X] Confirm Neutral Sans's license (the font files carry none)
