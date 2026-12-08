# Step 13 — Plugin engine (0.3.0)

Plugins are written in Lua. They can react to playback and control the
player, add UI, read and enrich the library, and process the sound. They are
installed by dropping them in; downloading them from inside the app comes
later.

Figma: Options › plugins only has the empty state ("404 - nothing found…",
"tip: download plugins from github!", Desktop - 16), and the notifications
frame has the crash popup ("oops!", "[plugin] encountered an error and
crashed!"). The list of installed plugins isn't designed: it follows
Options › themes.

## A plugin
A folder in the plugins folder (`Paths`: `<data>/plugins/`, beside
`themes/`):

```
listenbrainz/
  plugin.json     manifest
  main.lua        runs when the plugin is turned on
  effect.lua      optional: audio effect (see "Audio effects")
  icon.png        optional
  *.lua           other files, loaded with require()
```

`plugin.json`:
```json
{
  "id": "listenbrainz",
  "name": "ListenBrainz",
  "version": "1.0.0",
  "author": "someone",
  "description": "Sends what you listen to to ListenBrainz.",
  "api": 1,
  "permissions": ["network"]
}
```
- `api`: the plugin API version it was written for. A plugin asking for a
  newer one than Musica has isn't loaded (shown as "needs a newer Musica").
- `permissions`: `network` (HTTP), `library` (change covers, tags and
  playlists), `audio` (an audio effect). Reading the player and the library
  needs none. They are shown before the plugin is turned on.

## Installing
- **Drop in**: drag a plugin folder onto Options › plugins (or onto the
  window while that tab shows) and it is copied into the plugins folder. Or
  copy it there by hand; "open plugins folder" opens it. Zips aren't
  unpacked yet (Qt has no public zip reader): that comes with downloading.
- New plugins start **off**. Turning one on shows its permissions first.
- The folder is watched like the playlists folder: plugins added, changed or
  removed by hand show up without restarting. A changed plugin that is on is
  restarted.
- **Remove** moves the folder to the trash, like deleting a playlist.
- Later: download from a GitHub link or a list, with updates.

## Lua
- Lua 5.4 (5.4.9, MIT), vendored as source in `third_party/lua/` and built
  as a static library by CMake, so every OS gets the same version without a
  pkg-config or vcpkg package. Recorded in `CREDITS.md`.
- Compiled as **C++**, which Lua supports: its errors are then C++
  exceptions, which unwind through Musica's C++ API functions and run their
  destructors (with `longjmp` they would skip them).
- Each plugin's memory goes through its own allocator, capped at 64 MB.
- One `lua_State` per plugin, on the main thread. Its own files are loaded
  with `require`, and nothing else.
- **Sandbox**: base library without `dofile`/`loadfile` and with `load` for
  text only; `string`, `table`, `math`, `utf8`, `coroutine`; from `os` only
  `time`, `clock`, `date` and `difftime`. No `io`, no `package`, no native
  modules: a plugin can't touch files or run programs except through the
  `musica` API.
- **Crashes**: every call into a plugin goes through `lua_pcall`. An error,
  or a call that runs too long (an instruction-count hook stops it after
  about a second), stops the plugin: the "oops!" popup from the Figma shows
  with its name, the message goes to the log and to its row in
  Options › plugins, and it stays off until turned on again. The plugins
  that are on are remembered (`plugins/enabled`), so a crash doesn't stop
  Musica from starting.

## The API (`musica`, version 1)
All of it is asynchronous where it waits on anything: plugins pass callbacks
and never block the main thread.

- **Events**: `musica.on(name, fn)`
  - `track` (the new current song, as a table: path, title, artist, album,
    duration, cover), `state` (`playing`, `paused`, `stopped`), `position`
    (once a second while playing), `queue`, `volume`, `library` (after a
    scan), `shutdown`.
- **Player**: `musica.player.current()`, `state()`, `position()`,
  `play()`, `pause()`, `toggle()`, `next()`, `previous()`, `seek(ms)`,
  `volume()`, `setVolume(v)`. `enqueue(paths)` moves to step 4: the queue
  needs each song's tags, which come from the library.
- Events are delivered queued, after the change and never in the middle of a
  call into the plugin, so a plugin changing playback from a handler doesn't
  re-enter itself.
- Musica keeps `LC_NUMERIC` at "C" (set in `main.cpp`): with the system's
  locale, Lua printed and parsed numbers as `2,5` in Italian, for example.
- **Library** (reading): `musica.library.albums()`, `album(key)` (with its
  songs), `track(path)`. With `library`: `setCover(albumKey, imageBytes)`,
  `setTags(path, {title=…, …})`, `playlist(name, paths)` (creates or
  replaces an `.m3u8` owned by the plugin, for "smart" playlists).
- **HTTP** (`network`): `musica.http.request{url=…, method=…, headers=…,
  body=…, timeout=…}` and `musica.http.get(url, fn)`, with a callback getting
  status, ok, headers, body and error. Through `QNetworkAccessManager` (adds
  Qt Network). http and https only, 16 requests at once, 16 MB responses,
  cancelled when the plugin stops.
- **JSON**: `musica.json.encode(value)`, `musica.json.decode(text)`.
- **Timers**: `musica.timer.after(ms, fn)`, `musica.timer.every(ms, fn)`
  (returns a handle with `:stop()`).
- **Settings**: `musica.settings.get(key, default)`, `set(key, value)`,
  stored in Musica's settings under `plugins/<id>/`, as JSON text so
  numbers, booleans and tables come back with their types.
- **UI**: see below.
- **Other**: `musica.log(...)`, `musica.language` (the UI language code),
  `musica.version`, `musica.api`.

### Changes to the library stay in Musica's database
`setTags` and `setCover` don't write the files, the same as the measured
loudness. Built in step 4 (schema v6, v5 being the loudness):
- `overrides` (per song: title, artist, album, album artist, and the plugin)
  and `album_overrides` (per album key: a cover) hold the changes, and a
  `library` view lays them over `tracks`. Everything that shows songs reads
  the view (album model, album page, playlists, ReplayGain's album
  loudness); only the scanner writes `tracks`, so a rescan keeps them.
- A changed album or album artist stores the song's new album key, computed
  with the scanner's rule (`Library::albumKey`); after each scan it's
  computed again, for when the file's other tag changed.
- Covers go to the cover cache as `plugin-<sha1 of the image>`: a new cover
  is a new URL, which QML doesn't serve from its cache. Unused ones are
  deleted.
- Removing a plugin, or its `reset()`, drops its changes. Refreshes are
  batched (`Library::contentsChanged`, once per burst), so a plugin fixing
  hundreds of albums in a loop doesn't reload the album list each time.
- `musica.player.enqueue(paths, { next })` takes library songs only.
- Playlists: `playlist(name, paths)` and `removePlaylist(name)`. Ownership is
  a `#MUSICA-PLUGIN:<id>` line in the `.m3u8` (no table to keep in step with
  renames); a hand edit through Playlists drops it, so the plugin never
  overwrites the user's changes. Removing the plugin keeps them.

## UI
Lua doesn't draw QML. Plugins describe their UI as tables, and Musica draws
it with its own components, so it follows the theme, translations and the
no-hard-coded-values rule without plugins knowing about any of it.

- **Widgets**: `text`, `image`, `button`, `toggle`, `slider`, `field`
  (text input), `dropdown`, `list` (rows with a title, subtitle, image, and
  a click callback), `row` and `column` to arrange them.
- **Where they go**:
  - `musica.ui.settings{…}`: the plugin's settings, under its row in
    Options › plugins (opened with a chevron).
  - `musica.ui.panel{id=…, title=…, icon=…, content={…}}`: a side panel
    like the queue panel, opened from a button beside the queue button
    (one per panel; a menu if there are many). For lyrics, info, etc.
  - `musica.ui.toast(text)`: the short toast used by "refreshing the
    library", as "Plugin name: text", so a plugin can't pass itself off as
    Musica (done in step 2).
- Widgets with an `id` can be changed later: `musica.ui.update(id, {…})`.
  Callbacks (`onClick`, `onChange`) run in the plugin, through the same
  crash handling.
- No new pages or tabs in 0.3.0: panels and settings cover lyrics, scrobbler
  settings, sleep timers and so on, and keep the Figma's layout intact.
- Built in step 3:
  - `ui/PluginUi.qml` draws one widget (rows and columns load their children
    as PluginUi again). Trees come from `Plugins.ui`, and `Plugins.uiState`
    holds what `update()` and the user changed since, so an update changes
    one widget instead of drawing the tree anew.
  - Lua functions in a tree become callback ids; QML calls
    `Plugins.invoke(plugin, id, value)`. Replacing a tree frees its callbacks.
  - `setting = "key"` ties an input to a `musica.settings` value: loaded when
    the tree is built, saved by `invoke()` before the plugin's `onChange`.
  - Images: files in the plugin's folder, or http(s) with `network` (QML
    would otherwise fetch from the internet for a plugin without it).
  - Panels: `ui/PluginPanel.qml`, in the queue panel's place (opening one
    closes the other), opened from a puzzle-piece button beside the queue
    button (Material Symbols `extension`), a menu when there are several.
  - Settings: an arrow on the plugin's row in Options › plugins opens them
    below it.

## Audio effects
The equalizer runs inside the audio callback (`AudioEngine::readPcm`), where
a pause (Lua's garbage collector, a slow script) means a skip in the sound.
So Lua effects run on the **decoder thread** instead, on each song's decoded
blocks before they are buffered:

- `effect.lua` returns a `process(block, params)` function; `block` holds
  interleaved stereo floats at the device rate (`block.frames`,
  `block.rate`, `block[i]` read and write).
- It runs in its own `lua_State` on the decoder thread, with only the
  sandboxed standard library: no `musica` API there. The plugin's
  `main.lua` sets its parameters with `musica.audio.set(key, value)`
  (copied under a lock; the effect sees them as `params`).
- Order: decode → plugin effects (in plugin order) → buffer → ReplayGain and
  crossfade → equalizer → output.
- Changes to the parameters are heard after the audio already buffered
  ahead (the decoder's lead); this is noted in `docs/plugins.md`.
- An error, or an effect that can't keep up (a block taking longer than it
  plays), stops it with the "oops!" popup; the song keeps playing without
  it.
- Built in step 5 (`app/PluginEffects.cpp`): `AudioEngine::setEffects()`
  takes plain functions (`audio/` knows nothing of Lua), copied under their
  own mutex for each decoded block, which they change in place before it's
  buffered. Each effect is a `shared_ptr` held by the plugin and the engine,
  so turning a plugin off mid-block is safe: the state closes when the
  decoder thread lets go of it.
- The effect's state has no `pcall` (it could catch the deadline), `load`,
  `require`, `collectgarbage` or `os`; 16 MB. A block may take its own
  length (at least 100 ms, for the scheduler and the garbage collector), and
  over two seconds of audio at most 80% of the time. Samples are clamped to
  ±8 and non-numbers become 0.
- `block.song` (an id per slot and epoch) lets filters keep a state per
  song: the next song's blocks come in between during preloading.
- Effects run before ReplayGain, crossfade and the equalizer (the plan's
  order). Test plugin: a bass boost (low shelf, with headroom).

## Options › plugins
Laid out like Options › themes:
- Empty: the Figma's "404 - nothing found…" and "tip: download plugins from
  github!", plus the two buttons below (not in the Figma: without them
  there would be no way to find the folder).
- One row per plugin: icon, name, version, author, description, permissions,
  a toggle; when stopped by a crash, the message and "turn on again". A
  chevron opens its settings (from `musica.ui.settings`).
- "open plugins folder" and "reload plugins" buttons, and the drop area.

## Code
CONTRIBUTING: no new classes unless needed. This needs one:
- `app/Plugins.{h,cpp}`: the QML singleton (like `Themes`): finds plugins,
  remembers which are on, owns their Lua states, runs events and callbacks,
  exposes the list and the plugins' UI trees to QML. The Lua bindings are
  free functions in `app/PluginsApi.cpp`, not classes.
- `audio/AudioEngine`: `setEffects(...)`, a chain called by the decoder
  thread.
- `library/Database`: schema v5 (overrides); `library/AlbumModel` and
  `Library` read them.
- `ui/OptionsPlugins.qml` (the tab), a `PluginUi.qml` that draws a UI table,
  a `PluginPanel.qml` beside `QueuePanel.qml`, and the crash popup (a
  `ConfirmPopup` with one button, the Figma's red heading).
- `docs/plugins.md`: the reference for plugin authors (manifest, API,
  widgets, examples), like `docs/themes.md`.

## Built-in plugins
Plugins in `plugins/<id>/` in the repo are compiled into the app
(`:/qt/qml/Musica/plugins/`) and found before the user's, so a user's plugin
can't take their ids. They show "built into Musica", start off like any
other, and can't be removed. The first is **Lyrics** (from the step 3 test
plugin, refined: a divider between the synced and full lyrics, and settings
for following, the full lyrics, the current line's size and highlight, the
lines around it and a timing offset). Step 3 also added the `divider`
widget and `accent` text for it. The other test plugins stay out of the
repo.

## Order of work
Each step ends with something usable and committed:
1. **Engine**: vendored Lua, `Plugins`, sandbox, crash handling and popup,
   Options › plugins (list, toggle, drop in, folder, remove), settings, log,
   timers. Tested with throwaway plugins (timers, settings, `require`, an
   endless loop, one hiding it in `pcall`, a memory hog, sandbox escapes,
   bad manifests).
2. **Playback**: events, player control, HTTP, and `musica.ui.toast()`
   (moved here from step 3, so plugins can show something in the app from
   the start). Test plugins: a sleep timer (moved here from step 1: it
   needs player control) and a ListenBrainz scrobbler.
3. **UI**: widgets, settings in Options › plugins, panels. Test plugins:
   lyrics in a panel (from LRCLIB), the ListenBrainz scrobbler (moved here
   from step 2: its token needs settings), the sleep timer with settings
   and a panel, and a gallery of every widget.
4. **Library and tags**: reading, overrides (schema v6), covers, playlists.
   Test plugin: missing covers from MusicBrainz and the Cover Art Archive.
5. **Audio effects**: decoder-thread chain. Test plugin: a bass boost.
6. **Docs** (`docs/plugins.md`, progress, changelog) and the 0.3.0 dev build.

## Open questions
- [x] Ship the test plugins in the repo as samples? No: they stay private;
  only Lyrics is in the repo, as a built-in plugin.
- Zips: unpack them on drop (needs a zip library, e.g. miniz) already in
  0.3.0, or wait for downloading?
