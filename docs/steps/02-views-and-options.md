# Step 02 — List view, empty state, options screen

## Goal
Build more of the Figma screens on top of step 01, and show song titles.

## Done
- **Now-playing text:** the player bar shows the song title (accent), with
  "album · artist" on a smaller line underneath. When a file has no title tag,
  the title is its file name, without a trailing yt-dlp `[video id]`.
- **Grid captions:** each cover in the grid has two lines underneath: the
  album's name (a single's song name), then the artist. (It used to start with
  the album's first song, which read as if the album were called that.)
  Albums without art get a grey tile with ♪.
- **List view** (Figma `Desktop - 3`): the grid/list icon switches views and the
  choice is saved. Rows have a 142px cover, the album title at 40px and the
  artist at 24px.
- **Empty state** (Figma `Desktop - 24`): "you're out of music!". Clicking
  "settings" opens options › files.
- **Options screen** (Figma `Desktop - 12…19`): opened with ⚙, closed with the
  back chevron or Esc. It has 8 tabs.
  - *general:* the language dropdown (english only) and the startup window
    (albums/playlists, saved).
  - *files:* **Default folders.** Albums is the system Music folder by default;
    click it to change it. Playlists is shown but not used yet. **Custom
    folders** have a remove button on hover and an "Add a folder" row.
  - The other tabs show "coming soon".
- The logo now reads "MUSICA" (no umlaut).
- **Singles:** a song without an album tag gets its own tile, labelled
  "single". Before this, every untagged file merged into one "Unknown album"
  tile, which only showed its first song. Existing libraries are re-read once
  (DB migration to `user_version` 2).
- **Album or single** (`AlbumModel::isSingle`), checked in this order:
  1. no album tag: single;
  2. a release-type tag (`RELEASETYPE` / "MusicBrainz Album Type", as Picard
     writes it): single if it says so, album otherwise;
  3. more than one of its songs in the library, or a track total above one
     ("3/12", `TRACKTOTAL`): album;
  4. one song with the same title as its album: single (how stores tag them);
  5. otherwise an album you only have one song of.

  A lone title track without tags 2 and 3 can't be told apart from a single;
  it looks the same either way, labelled "single". The scanner also drops a
  downloader's "Album - " prefix from album tags. Existing libraries are re-read
  once (`user_version` 3).
- **Album page:** clicking any album or single opens it; there's no Figma frame
  for it yet. It has a back chevron, a 220px cover, the kind (album/single),
  the title, artist, song count and total length, and a purple **play** pill.
  The track list sits in a rounded #272727 panel with number, title (plus the
  artist when it differs from the album artist) and duration. The playing track
  is shown in purple with ♪. Clicking a song plays the album from that song.
  Esc or the chevron goes back.

## Decisions
- The default Albums folder is always scanned. A custom folder that matches it
  is removed from the custom list, and folders nested inside another scanned
  folder aren't scanned twice.
- UI preferences (startup tab, grid/list) are stored with QtCore `Settings`
  under `[ui]`. The albums folder is stored under `[library]`.
- Clicking an album opens its page instead of playing it straight away.

## Not yet
Folder filter for the library ("all folders ▾"), notification popups (Figma
`Frame 12/13`), queue side panel (☰), playlists, full-screen now-playing view, audio, hotkeys
and themes tabs, welcome flow.
