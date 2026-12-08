# Plugins

Plugins add features to Musica. They are written in [Lua](https://www.lua.org)
5.4, and Musica runs them itself: there is nothing to build or install
besides the plugin's folder.

This page is for people writing plugins. It covers what the plugin API can
do today; it grows with each step of `docs/steps/13-plugins.md` (panels and
settings, the library and audio effects are coming).

## Installing a plugin

Drag the plugin's folder onto **Options › plugins**, or copy it into the
plugins folder:

| Windows | Linux | macOS |
|---|---|---|
| `%LOCALAPPDATA%\Musica\plugins` | `~/.local/share/Musica/plugins` | `~/Library/Application Support/Musica/plugins` |

New plugins start **off**: turn them on in Options › plugins. A plugin that
asks for permissions shows them first. Musica remembers which plugins are on
and starts them with the app.

The folder is watched: adding, changing or deleting a plugin's files shows up
at once, and a plugin that is on restarts when its files change, which makes
trying out changes quick.

## A plugin's folder

```
hello/
  plugin.json     what the plugin is (required)
  main.lua        runs when the plugin is turned on (required)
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
| `permissions` | optional | What the plugin may do beyond the basics: `network` (use the internet), `library` (change covers, tags and playlists), `audio` (change the sound). Only `network` has an API behind it so far (`musica.http`); using an API without its permission is an error. |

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
| `musica.id`, `musica.api`, `musica.version` | The plugin's id, the plugin API version Musica offers, and Musica's version (`"0.2.0"`). |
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
| `"queue"` | nothing | Songs added, removed, moved or shuffled; read it with `musica.player.current()` for now. |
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

Adding songs to the queue comes with the library API.

### musica.ui
| | |
|---|---|
| `musica.ui.toast(text)` | Shows `text` in the toast above the player bar, as "Plugin name: text" (cut to 120 characters). |

Panels and settings pages come next.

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
- it uses more than **64 MB** of memory.

The error is shown under the plugin in Options › plugins, and the full
message with its stack trace is in the log. Fix it and turn the plugin on
again.

Plugins share Musica's main thread, so keep every call short: wait with
timers rather than loops.
