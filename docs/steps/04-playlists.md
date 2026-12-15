# Step 04 — Playlists

Status:
- **Back end:** done (`library/Playlists.{h,cpp}`, the `Playlists` QML singleton).
- **Stage 1, browse and play:** done. Playlists tab grid (`PlaylistGrid`,
  `PlaylistCover` with picture or mosaic), playlist page (`PlaylistPage`):
  play / play next / add to queue, song rows with buttons and right-click
  menu, missing songs dimmed and skipped. Empty state points to the
  playlists folder.
- **Creating:** done early (requested). A "+" button at the top right of the
  playlists tab (where the grid/list toggle sits on albums) and a
  "+ new playlist" tile at the end of the grid open a name popup (Figma
  notification style) that refuses taken names as you type, then open the new
  playlist. The empty state uses the Figma text (Desktop - 25).
- **Adding songs:** done. "add to playlist ›" submenu in every right-click
  menu (your playlists + "new playlist"), a 4th row button and a header
  button on album and playlist pages (`library_add`). Songs already in the
  playlist ask first ("add anyway", or "add all" / "skip duplicates"); a pill
  confirms "added N songs to …".
- **List view:** the playlists tab has the grid/list toggle too (saved
  separately as `ui/playlistView`), the + sits next to it.
- **Save queue as playlist:** done. A "save" link next to "clear" in the queue
  panel heading (not in the Figma, styled like "clear") asks for a name and
  saves the whole queue, played songs included; the pill confirms it.
- **Editing:** done. Not in the Figma, styled like the rest of the page.
  Header: a divider after the play buttons, then rename (`edit`), picture
  (`add_photo_alternate`) and delete (`delete`). Clicking the cover also opens
  the picture menu: "choose/change picture" (file dialog) and "remove
  picture". Delete asks first and moves the playlist and its picture to the
  trash. Rows: a "remove from playlist" button (`playlist_remove`) and
  right-click entry (missing songs get a menu with only that), and a drag
  handle (`drag_indicator`) in place of the number on hover; drop between
  rows, and the list scrolls near its edges. Every failed change shows in the
  pill (`Playlists.failed`).
- **Delete from the playlists tab:** right-click a playlist in the grid or
  list › "delete playlist" (after a divider; empty playlists get a menu with
  only that). Same confirmation as the page (`DeletePlaylistPopup`).
- **Labels:** menu entries don't end in "…" ("new playlist", "change
  picture"); only progress text does ("scanning…").

## Decisions
- **One `.m3u8` file per playlist** in the playlists folder
  (`<albums folder>/Playlists`). The files are the source of truth: other
  players can read them, and edits made elsewhere show up (the folder and files
  are watched). `.m3u` files are read too; an `.m3u` next to an `.m3u8` of the
  same name is ignored. Nothing about playlists is stored in the database.
- **Name = file name.** Names are unique ignoring case, so "Late Nights" and
  "late nights" can't both exist. `/ \ : * ? < > |`, double quotes and a
  leading dot are refused, so the folder can be synced to Windows.
- **Picture = an `#EXTIMG:` line** in the file's header, pointing at any jpg,
  jpeg, png or webp, wherever it is and whatever it's called. `#EXTIMG` is a
  de facto extended-M3U tag, so the file stays a normal `.m3u8` and other
  players just skip the line:
  ```
  #EXTM3U
  #EXTIMG:covers/late nights.png
  #EXTINF:254,Title Fight - Coxton Yard
  ../Shed/01 Coxton Yard.flac
  ```
  The path is relative to the playlist when the image is inside the playlists
  folder (so the folder can move as a whole), absolute otherwise; `file://`
  URLs are read too. "choose picture" points at the image in place, nothing is
  copied. If the image goes missing, the playlist shows the mosaic.
  - **Fallback:** without the line, an image beside the playlist with the same
    name (`late nights.jpg`), which is how earlier versions stored pictures
    and how some other apps do it. Setting or removing a picture trashes these
    same-name copies, since they'd otherwise come back as the fallback.
  - Without either, a Spotify-like **mosaic** of the first four different
    album covers; with fewer than four, the first cover.
- **Paths are written relative** to the playlist file, so moving the music
  drive keeps playlists working. Absolute paths and `file://` URLs are read.
- **Missing songs are kept** and shown dimmed as missing, since a later scan
  may find them again. Songs outside the library are allowed and still play.
- **Duplicate songs are allowed, with a warning** (`countDuplicates`), and can
  be skipped when adding (`addTracks(…, skipDuplicates)`).
- **Deleting moves to the system trash**, never a permanent delete. The
  playlist's same-name picture goes with it; an `#EXTIMG` picture is never
  deleted, replaced or trashed by Musica, because it's the user's file.
- No smart playlists.

## Back end API (`Playlists`)
`list` · `details(path)` · `checkName(name, ignorePath)` ·
`create(name, tracks, picture)` · `rename` · `setPicture` · `clearPicture` ·
`remove` · `countDuplicates` · `addTracks` · `removeAt` · `move` ·
`pathForName`; signals `listChanged`, `renamed`, `added(name, count)`.

## To do (screens)
1. Playlists tab: grid of playlists (picture or mosaic, name under it) with a
   "+ new playlist" tile; empty state.
2. Playlist page in the album-page style: play / play next / add to queue,
   rename, change or remove picture, delete; rows with drag-to-reorder and
   "remove from playlist"; missing songs dimmed.
3. "add to playlist ›" in every right-click menu, plus a 4th row button and an
   album-header button (`library_add` icon); duplicate warning popup.
4. "save" in the queue panel (save queue as playlist).
5. "added N songs to …" pill.

Icons for these (Material Symbols, recolored `#E7E0E8`, placeholders until
the Figma has its own) are in `ui/assets/icons/` and registered in
CMakeLists.txt: `library_add`, `playlist_remove`, `edit`,
`add_photo_alternate`, `delete`, `drag_indicator`, `add`.
