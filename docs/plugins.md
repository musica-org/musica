# Plugins

Plugins add features to Musica. They are written in [Lua](https://www.lua.org)
5.4, and Musica runs them itself: there is nothing to build or install
besides the plugin's folder.

This page is for people writing plugins: it covers the whole plugin API,
version 1. The built-in Lyrics plugin (`plugins/lyrics/`) is a complete
example: a panel, settings, events and HTTP.

## Installing a plugin

**From the catalog:** Options › plugins › **get new plugins** opens the
[plugin catalog](https://github.com/musica-org/plugins) on a page of its
own: search, a filter (all, installed, updates), a grid of plugins, and a
page for each with what it may do, its version and license, and buttons to
install, update, turn on or off, or remove it. A plugin that asks for
permissions shows them before it's installed; installed from the catalog, a
plugin is turned on at once. Each plugin's zip is checked against the
catalog's sha256 before it's unpacked. The list is fetched every time
the page opens, and in the background when Musica starts and every 30
minutes, to tell you when a plugin you installed from it has an update: a
dot on the settings button and on the plugins tab, a message the first time,
and a button at the top of Options › plugins that opens the updates. Nothing
is updated until you say so, and an update that asks for more permissions
shows them first. **Options › updates** turns the background checks off.
Musica's own plugins (Sleep Timer,
ListenBrainz, Cover Finder, Bass Boost, Widget Gallery, and Lyrics' source)
are in [musica-org/official-plugins](https://github.com/musica-org/official-plugins).
To share yours, see the catalog's README.

**By hand:** drag the plugin's folder, or a zip of it, onto
**Options › plugins**, or copy either into the plugins folder:

| Windows | Linux | macOS |
|---|---|---|
| `%LOCALAPPDATA%\Musica\plugins` | `~/.local/share/Musica/plugins` | `~/Library/Application Support/Musica/plugins` |

Plugins added by hand start **off**: turn them on in Options › plugins. A plugin that
asks for permissions shows them first. Musica remembers which plugins are on
and starts them with the app.

A zip is unpacked with the same checks as a catalog download (nothing outside
its folder, no links, 5 MB at most) and, if it was in the plugins folder,
moved to the trash. It may hold one plugin's files (the folder is named after
the zip), plugin folders, or either inside one more folder, as GitHub's
"download ZIP" makes them.

The folder is watched: adding, changing or deleting a plugin's files shows up
at once, and a plugin that is on restarts when its files change, which makes
trying out changes quick.

## Built-in plugins

Some plugins come with Musica. They are in Options › plugins like the rest,
off until you turn them on, and can't be removed. Their source is in
`plugins/` in Musica's repository, and they are good examples to start from.

| Plugin | |
|---|---|
| **Lyrics** | The playing song's lyrics in a panel, from [LRCLIB](https://lrclib.net), following the song when they are synced, with the full lyrics below. Settings: follow or not, show the full lyrics or not, size and highlight of the current line, the line before, lines after, and a timing offset. Sends LRCLIB the song's title, artist, album and length. |

A plugin you install with the id of a built-in one doesn't run ("another
plugin already uses the id"). The catalog lists Lyrics too, marked "built
in", without an install button.

## A plugin's folder

```
hello/
  plugin.json     what the plugin is (required)
  main.lua        runs when the plugin is turned on (required)
  effect.lua      an audio effect (optional, needs "audio"; see Audio effects)
  icon.png        shown in Options › plugins (optional, square)
  lib/util.lua    your other files, loaded with require("lib.util")
```

### plugin.json

```json
{
  "id": "hello",
  "name": "Hello",
  "version": "1.0.0",
  "author": "you",
  "description": "Says hello.",
  "api": 1,
  "permissions": []
}
```

| Key | | |
|---|---|---|
| `api` | required | The plugin API version you wrote it for. This page describes **1**. A plugin asking for a newer one than Musica has doesn't run ("needs a newer version of Musica"). |
| `id` | optional | Letters, digits, `.`, `-` and `_`. Defaults to the folder name. Your settings are stored under it, so keep it the same across versions. |
| `name` | optional | Defaults to the folder name. |
| `version`, `author`, `description` | optional | Shown in Options › plugins. |
| `permissions` | optional | What the plugin may do beyond the basics: `network` (use the internet), `library` (change covers, tags and playlists), `audio` (change the sound). Using an API without its permission is an error. |

## What a plugin can use

### Lua
The standard library without what could reach outside the plugin:

- `string`, `table`, `math`, `utf8`, `coroutine`, and the basics (`pairs`,
  `pcall`, `setmetatable`, `tostring`, …).
- `os.time`, `os.clock`, `os.date` and `os.difftime` only.
- `load` runs Lua text, not precompiled chunks.
- `require("name")` loads `name.lua` from the plugin's folder
  (`require("lib.util")` loads `lib/util.lua`), once.
- No `io`, `os.execute`, `dofile`, `loadfile`, `package`, `debug` or native
  modules: a plugin can't read files or run programs.
- `print(...)` is `musica.log(...)`.

### musica
| | |
|---|---|
| `musica.id`, `musica.api`, `musica.version` | The plugin's id, the plugin API version Musica offers, and Musica's version (a string such as `"0.2.0"`). |
| `musica.log(...)` | Writes to Musica's log, as `[id] values…`. Run Musica from a terminal to see it. |
| `musica.on(event, fn)` | Calls `fn` on an event (see **Events** below). An unknown name is an error, to catch typos. |
| `musica.timer.after(ms, fn)` | Calls `fn` once, `ms` milliseconds from now. Returns a timer. |
| `musica.timer.every(ms, fn)` | Calls `fn` every `ms` milliseconds (10 at least). Returns a timer. |
| `timer:stop()`, `timer:active()` | Stops it; whether it is still going. |
| `musica.settings.get(key, default)` | A value the plugin saved, or `default`. |
| `musica.settings.set(key, value)` | Saves a value: a string, number, boolean, or a table of those (lists, or tables with string keys). `nil` deletes it. Values come back as they went in. |

### Events
`musica.on(name, fn)`; a plugin can listen to the same event more than once.
Events arrive just after the change, never in the middle of a call into the
plugin: pausing in a `"state"` handler gives a new `"state"` event once the
handler has returned.

| Event | `fn` gets | When |
|---|---|---|
| `"track"` | the song (see below), or `nil` | Another song starts, or the queue ends. Not for the same song again (repeat one) or when shuffle moves it. |
| `"state"` | `"playing"`, `"paused"` or `"stopped"` | Playback starts, pauses, or stops (nothing loaded). |
| `"position"` | the position in ms | Once a second while playing. |
| `"queue"` | nothing | Songs added, removed, moved or shuffled. Plugins can't read the queue yet, only the current song (`musica.player.current()`). |
| `"volume"` | the volume, 0 to 1 | The player bar's volume changes. |
| `"library"` | nothing | A library scan finished (at startup, after changes in the folders, on F5). |
| `"shutdown"` | nothing | The plugin is turned off, changed, removed, or Musica quits. Save what you need here. |

A **song** is a table: `path`, `title`, `artist`, `album` (strings, maybe
empty), `duration` (ms, 0 when unknown) and `cover` (a `file://`
URL, or empty).

### musica.player
| | |
|---|---|
| `current()` | The current song, or `nil`. |
| `state()` | `"playing"`, `"paused"` or `"stopped"`. |
| `position()` | Where the current song is, in ms. |
| `play()`, `pause()`, `toggle()` | Play or pause the current song. |
| `next()`, `previous()` | Like the player bar's buttons. |
| `seek(ms)` | Jumps in the current song. |
| `volume()`, `setVolume(v)` | The player bar's volume, 0 to 1. |
| `enqueue(paths)`, `enqueue(paths, { next = true })` | Adds songs to the end of the queue, or after the current song. Only songs in the library; returns how many were added (10000 at most per call). |

### musica.library
Reading needs no permission:

| | |
|---|---|
| `albums()` | Every album, in the album list's order: `{ key, title, artist, cover, tracks, single }` (`tracks` is how many; `cover` a URL or `""`; a song without an album tag is a `single` of its own). |
| `album(key)` | One album with its songs, or `nil`: `{ key, title, artist, cover, single, duration, tracks = { { path, title, artist, album, duration, trackNo }, … } }`. |
| `track(path)` | One song, or `nil`: `{ path, title, artist, album, albumArtist, albumKey, duration, trackNo, discNo, cover }`. |

Durations are in ms. With the `library` permission, a plugin can change what
the library shows:

| | |
|---|---|
| `setTags(path, { title, artist, album, albumArtist })` | Changes a song's tags: give the ones to change, and the rest go back to the file's. A new album or album artist moves the song to that album (an empty `album` makes it a single). `nil` drops the change. |
| `setCover(albumKey, image)` | Gives an album a cover: `image` is the bytes of a JPEG, PNG or other picture (16 MB at most), e.g. an HTTP response's `body`. `nil` drops it. |
| `reset()` | Drops every tag and cover change the plugin made. |
| `playlist(name, paths)` | Creates a playlist, or replaces the songs of one the plugin made (its picture stays). Songs not in the library are left out. For "smart" playlists: recently added, most played, … |
| `removePlaylist(name)` | Moves a playlist the plugin made to the trash. |

These return `true`, or `nil` and a message when the song or album isn't in
the library, the image can't be read, or the playlist name is taken. Tag and
cover changes are kept in Musica's database, never written to the files, and
stay when the files are rescanned; removing the plugin drops them.

A plugin's playlist is an ordinary `.m3u8` in the playlists folder, marked
with a `#MUSICA-PLUGIN:<id>` line. A plugin can't touch playlists it didn't
make. Once the user edits one by hand (adds, removes or moves songs, renames
it), the mark goes and it's theirs: the plugin's next `playlist()` with that
name fails rather than undo their edit. Removing the plugin keeps its
playlists.

```lua
-- A cover for every album without one (with "network" and "library")
for _, album in ipairs(musica.library.albums()) do
    if album.cover == "" then
        musica.http.get(coverUrlFor(album), function(r)
            if r.ok then musica.library.setCover(album.key, r.body) end
        end)
    end
end
```

### musica.ui
Plugins describe their UI as tables of **widgets**, and Musica draws them
with its own controls, so they follow the theme and look like the rest of
the app.

| | |
|---|---|
| `musica.ui.toast(text)` | Shows `text` in the toast above the player bar, as "Plugin name: text" (cut to 120 characters). |
| `musica.ui.settings(widgets)` | The plugin's settings, under its row in Options › plugins (an arrow opens them). `nil` removes them. |
| `musica.ui.panel{ id = …, title = …, content = widgets }` | Adds a side panel, or replaces the one with that `id`. A button with a puzzle piece appears in the player bar to open it (a menu when there are several). `title` defaults to the plugin's name. 8 panels at most. |
| `musica.ui.removePanel(id)` | Removes a panel. |
| `musica.ui.update(id, { … })` | Changes properties of the widget with that `id`, e.g. `{ text = "…" }` or `{ visible = false }`. |

```lua
musica.ui.settings{
    { type = "text", text = "Find your token on example.org.", style = "secondary" },
    { type = "field", text = "Token", setting = "token", secret = true },
    { type = "toggle", text = "Show a toast for each song", setting = "toasts", value = true },
}

musica.ui.panel{ id = "info", title = "Song info", content = {
    { type = "text", id = "title", style = "title", text = "" },
    { type = "button", text = "refresh", onClick = function() refresh() end },
} }
musica.ui.update("title", { text = "Hello" })
```

#### Widgets
Every widget is a table with a `type`. Any widget can have an `id` (to
`update` it; unique, not starting with `_`) and `visible` (`true` by
default). A table without a `type` is a column of the widgets in it.

| `type` | Properties | Calls |
|---|---|---|
| `text` | `text`; `style`: `"body"` (default), `"title"`, `"heading"`, `"secondary"`; `accent` (in the theme's accent colour) | |
| `divider` | a thin line across | |
| `image` | `source`: a file in the plugin's folder (`"art.png"`) or an `https://` URL (needs `network`); `width`, `height` | |
| `button` | `text`, `enabled` | `onClick()` |
| `toggle` | `text`, `value` (true/false) | `onChange(value)` |
| `slider` | `text`, `min` (0), `max` (100), `step` (1), `value` | `onChange(value)`, once let go |
| `field` | `text` (label), `value`, `placeholder`, `secret` (hides what's typed) | `onChange(value)`, on Enter or leaving the field |
| `dropdown` | `text`, `options` (`"a"` or `{ value = …, label = … }`), `value` | `onChange(value)` |
| `list` | `items`: `{ title, subtitle, image }` | `onClick(number)`, the item's number from 1 |
| `row` | the widgets in it, side by side (wrapping when there's no room); `spacing` | |
| `column` | the widgets in it, one below the other; `spacing` | |

**Settings without code:** give a toggle, slider, field or dropdown a
`setting = "key"`, and it shows that `musica.settings` value and saves
whatever the user picks; `value` is then only the default until something is
saved. An `onChange` is still called after saving.

### musica.http (permission `network`)
```lua
musica.http.get("https://example.org/data.json", function(response)
    if response.ok then
        local data = musica.json.decode(response.body)
    end
end)

musica.http.request({
    url = "https://example.org/api",
    method = "POST",                -- GET by default
    headers = { ["Content-Type"] = "application/json" },
    body = musica.json.encode({ hello = "world" }),
    timeout = 10000,                -- ms; 30 s by default, 1 to 120 s
}, function(response) end)
```
The callback gets `status` (the HTTP status, 0 when there was no answer),
`ok` (a 2xx status), `headers` (names in lower case), `body` (a string) and
`error` (why there was no answer: no connection, a timeout, a response over
16 MB; `nil` otherwise). `http://` and `https://` only; at most 16 requests
at once. Requests carry `User-Agent: Musica/<version> (plugin <id>)` unless
you set your own. Turning the plugin off cancels them.

### musica.json
| | |
|---|---|
| `musica.json.encode(value)` | A string, number, boolean or table (lists, or tables with string keys) as JSON text. |
| `musica.json.decode(text)` | The value, or `nil` and a message when `text` isn't JSON. JSON `null` becomes `nil`. |

### Audio effects (permission `audio`)
An `effect.lua` next to `main.lua` changes the sound. It returns a function
that Musica calls with each block of music as it's decoded:

```lua
-- effect.lua: half as loud, unless main.lua says otherwise
return function(block, params)
    local gain = params.gain or 0.5
    for i = 1, block.frames * 2 do
        block[i] = block[i] * gain
    end
end
```

- `block[1]`, `block[2]`, … are the samples, left and right taking turns
  (`block[1]` left, `block[2]` right, `block[3]` left…), as numbers around
  -1 to 1; change them in place. `block.frames` is how many of each,
  `block.rate` the sample rate (Hz), and `block.song` a number that changes
  for another song or after a seek: keep a filter's state per `block.song`,
  since the next song is decoded ahead in between the current one's blocks.
- `params` holds what `main.lua` set with `musica.audio.set(key, value)`
  (numbers, booleans and strings; `nil` removes one); `musica.audio.get(key)`
  reads it back.
- Effects of several plugins run one after the other, in the order of
  Options › plugins, before ReplayGain, crossfade, the equalizer and the
  volume.
- Music is decoded about a second ahead, so a change to `params` is heard
  after that second.

`effect.lua` runs apart from `main.lua`, on Musica's audio thread, so it has
no `musica` API (only `print`), no `require`, `load`, `pcall` or `os`, and
16 MB of memory. It shares nothing with `main.lua` except `params`. Samples
that aren't numbers become silence, and they're kept within ±8.

### Example

```lua
local runs = musica.settings.get("runs", 0) + 1
musica.settings.set("runs", runs)
print("started " .. runs .. " times")

local ticks = 0
local timer
timer = musica.timer.every(1000, function()
    ticks = ticks + 1
    if ticks == 5 then
        timer:stop()
    end
end)

musica.on("shutdown", function()
    print("bye after " .. ticks .. " seconds")
end)
```

## When a plugin goes wrong

Each plugin runs on its own, so a broken one doesn't take Musica or the
other plugins down. Musica stops a plugin, turns it off and shows "oops!"
when:

- it raises an error that nothing catches (in `main.lua`, a timer, an event…);
- a single call into it (running `main.lua`, one timer tick, one event) takes
  more than **1 second**. Catching that error with `pcall` doesn't help;
- it uses more than **64 MB** of memory;
- its `effect.lua` errors, uses more than 16 MB, or can't keep up with the
  music: a block may take as long as it plays (and at least 0.1 s), and
  over two seconds of music the effect may take 80% of the time. The song
  plays on without it.

The error is shown under the plugin in Options › plugins, and the full
message with its stack trace is in the log. Fix it and turn the plugin on
again.

Plugins share Musica's main thread, so keep every call short: wait with
timers rather than loops.
