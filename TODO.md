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
- [ ] First green run of the `windows` workflow
- [ ] Build and run on the Windows partition; go through the app
      (frameless window, fonts, playback, playlists, trash, hotkeys)
- [ ] Windows-specific bits still to do: media keys, tray, installer

### Still waiting from earlier
- [ ] Fix the launcher's "could not find the program musica" error
      (`Exec=musica` isn't found when `~/.local/bin` isn't on the desktop's PATH)
- [ ] Shuffle / repeat
- [ ] Media keys (system-wide)
- [ ] Options tabs: themes, plugins, updates

## Reminders
- [ ] Check whether "show metadata" also shows up when albums are put on the
      player (right-click on an album, e.g. a one-song album, in the albums
      grid/list)
- [ ] Stylize the shit out of the Doxygen docs (custom CSS, header and footer,
      Neutral Sans, Musica colors and icon, so they look like the app)
- [X] Thank Barry Shawn for the Neutral Sans font: https://barryshawn.com/
- [X] Confirm Neutral Sans's license (the font files carry none)
