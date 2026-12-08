# Step 12 — First-run setup

A new install opens on a short setup instead of the library (Figma: "First
boot", Desktop - 22/23/26/27/28). It asks the things worth asking up front.

## The screens
0. **Language** (not in the Figma): the language dropdown from
   Options › general, centred, and *ok*. The system's language is
   preselected when there is a translation for it; picking another switches
   the screen at once. Left out while the app has no translations
   (`docs/translations.md`).
1. **Welcome**: "welcome to MUSICA." with *ok* (start the setup) and
   *no thanks* (straight to the library, with the defaults).
2. **step 1/5, albums**: *add albums* picks the albums folder (the same as
   Options › files › Albums); *skip* keeps the OS Music folder.
3. **step 2/5, playlists**: *add playlists* picks the playlists folder;
   *skip* keeps `<albums folder>/Playlists`.
4. **step 3/5, close to tray**: *yes* / *no* sets "close to tray"
   (Options › general). Not in the Figma; it uses the same layout. Left out
   when the desktop has no system tray, which makes it "step x/4".
5. **step 4/5, hotkeys**: *edit hotkeys* ends the setup and opens
   Options › hotkeys; *skip* goes on.
6. **step 5/5, all set**: *start* opens the library.

Choosing a folder moves on to the next step; cancelling the folder dialog
stays on the step. The step counter takes the logo's place in the title bar,
and the tabs, divider and player bar are hidden while the setup shows. The
hotkeys that change page (options, go back, queue) are off during it.

The Figma's hotkeys button says "add playlists", copied from step 2; the app
says "edit hotkeys".

## When it shows
`ui/setupDone` in `settings.ini`, false until the setup ends (any of *no
thanks*, *edit hotkeys* or *start*). Quitting halfway shows it again next
time.

Installs from before this step already have a `settings.ini`: at startup,
`main.cpp` sets `setupDone` to true when the file exists without the key, so
they go straight to the library.

## Playlists folder
The playlists folder used to be fixed at `<albums folder>/Playlists`. It can
now be chosen, in the setup or by clicking "Playlists" in Options › files
(`Library::setPlaylistsFolder`, `library/playlistsFolder` in the settings).
Without a choice it still follows the albums folder.

## Code
- `ui/SetupPage.qml`: the screens; reports `finished(openHotkeys)`.
- `ui/LanguageDropdown.qml`: the language choice, shared with Options.
- `ui/Main.qml`: the `setup` page, the `setupDone` setting.
- `ui/TitleBar.qml`: `stepLabel` and `showLogo`.
- `library/Library.*`: `setPlaylistsFolder`.
