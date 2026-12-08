-- Lyrics: the playing song's lyrics in a panel, from LRCLIB
-- (https://lrclib.net). Synced lyrics follow the song, with the full lyrics
-- below a line. LRCLIB gets the song's title, artist, album and length,
-- nothing else.

local MAX_AFTER = 3 -- most lines shown after the current one

-- --- Settings --------------------------------------------------------------

local function setting(key, default) return musica.settings.get(key, default) end

local render -- below; every setting redraws with it
local function redraw() render() end

musica.ui.settings{
  { type = "toggle", text = "Follow along when the lyrics are synced", setting = "follow", value = true, onChange = redraw },
  { type = "toggle", text = "Show the full lyrics below the synced ones", setting = "full", value = true, onChange = redraw },
  { type = "dropdown", text = "Size of the current line", setting = "size", value = "heading", onChange = redraw,
    options = { { value = "body", label = "normal" }, { value = "heading", label = "large" }, { value = "title", label = "larger" } } },
  { type = "toggle", text = "Highlight the current line", setting = "highlight", value = true, onChange = redraw },
  { type = "toggle", text = "Show the line before the current one", setting = "previous", value = false, onChange = redraw },
  { type = "slider", text = "Lines shown after the current one", min = 0, max = MAX_AFTER, step = 1, value = 1,
    setting = "after", onChange = redraw },
  { type = "slider", text = "Timing (ms): raise it if the lines come late, lower it if they come early",
    min = -2000, max = 2000, step = 250, value = 0, setting = "offset", onChange = redraw },
}

-- --- The panel --------------------------------------------------------------

local content = {
  { type = "text", id = "status", style = "secondary", text = "play a song to see its lyrics" },
  { type = "text", id = "previous", style = "secondary", text = "", visible = false },
  { type = "text", id = "current", text = "", visible = false },
}
for i = 1, MAX_AFTER do
  content[#content + 1] = { type = "text", id = "after" .. i, style = "secondary", text = "", visible = false }
end
content[#content + 1] = { type = "divider", id = "divider", visible = false }
content[#content + 1] = { type = "text", id = "full", text = "", visible = false }
musica.ui.panel{ id = "lyrics", title = "Lyrics", content = content }

local function show(id, text, more)
  local props = more or {}
  props.text = text or ""
  props.visible = text ~= nil
  musica.ui.update(id, props)
end

-- --- State ------------------------------------------------------------------

local status = "play a song to see its lyrics"
local lines = {}   -- synced lines: { ms, text }
local plain = ""   -- the full lyrics
local current = 0  -- index in `lines` of the line being sung (0: before the first)

local function lineText(i)
  local line = lines[i]
  if not line then return nil end
  return line.text ~= "" and line.text or "♪" -- an instrumental break
end

render = function()
  show("status", status ~= "" and status or nil)
  local synced = #lines > 0 and setting("follow", true)

  if synced then
    show("previous", setting("previous", false) and current > 1 and lineText(current - 1) or nil)
    show("current", current > 0 and lineText(current) or "...",
         { style = setting("size", "heading"), accent = setting("highlight", true) })
    local after = setting("after", 1)
    for i = 1, MAX_AFTER do
      show("after" .. i, i <= after and lineText(current + i) or nil)
    end
  else
    show("previous"); show("current")
    for i = 1, MAX_AFTER do show("after" .. i) end
  end

  -- The full lyrics: always when there are no synced ones to follow.
  local full = plain ~= "" and (not synced or setting("full", true))
  show("divider", synced and full and "" or nil)
  show("full", full and plain or nil)
end

-- Moves to the line sung at `ms`; redraws only when it changed.
local function follow(ms)
  if #lines == 0 or not setting("follow", true) then return end
  ms = ms + setting("offset", 0)
  local i = 0
  for k, line in ipairs(lines) do
    if line.ms <= ms then i = k else break end
  end
  if i ~= current then
    current = i
    render()
  end
end

local function parseSynced(text)
  for line in text:gmatch("[^\n]+") do
    local m, s, words = line:match("^%[(%d+):(%d+%.?%d*)%]%s*(.*)$")
    if m then lines[#lines + 1] = { ms = (tonumber(m) * 60 + tonumber(s)) * 1000, text = words } end
  end
end

-- --- Looking up -------------------------------------------------------------

local function encode(s)
  return (s:gsub("[^%w%-_%.~]", function(c) return string.format("%%%02X", c:byte()) end))
end

local request = 0 -- answers for an earlier song are dropped

local function load(track)
  lines, plain, current = {}, "", 0
  request = request + 1
  local mine = request
  if not track then
    status = "play a song to see its lyrics"
    return render()
  end
  if track.title == "" or track.artist == "" then
    status = "this song has no title or artist tag"
    return render()
  end
  status = "looking up lyrics..."
  render()

  local url = "https://lrclib.net/api/get?track_name=" .. encode(track.title)
           .. "&artist_name=" .. encode(track.artist)
  if track.album ~= "" then url = url .. "&album_name=" .. encode(track.album) end
  if track.duration > 0 then url = url .. "&duration=" .. (track.duration // 1000) end

  musica.http.get(url, function(r)
    if mine ~= request then return end
    local data = r.ok and musica.json.decode(r.body)
    if r.error then status = "couldn't reach LRCLIB: " .. r.error
    elseif r.status == 404 then status = "no lyrics found for this song"
    elseif not r.ok then status = "LRCLIB answered " .. r.status
    elseif not data then status = "LRCLIB's answer wasn't readable"
    elseif data.instrumental then status = "instrumental"
    else
      if data.syncedLyrics then parseSynced(data.syncedLyrics) end
      plain = data.plainLyrics or ""
      status = ""
    end
    render()
    follow(musica.player.position())
  end)
end

musica.on("track", load)
-- Four times a second, so synced lines change close to when they're sung.
musica.timer.every(250, function()
  if musica.player.state() == "playing" then follow(musica.player.position()) end
end)
load(musica.player.current())
