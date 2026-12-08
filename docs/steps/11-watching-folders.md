# Step 11 — Watching folders

The library's folders (the albums folder and the custom folders) are
watched while Musica runs, so songs show up without restarting.

## What triggers a rescan
- A song or folder added, removed or renamed anywhere in the library.
- F5, the "refresh the library" hotkey (rebindable in Options › hotkeys),
  for anything the watcher misses (see below). It shows a short "refreshing
  the library" toast. The usual scanning indicator shows while it runs.

Changes come in bursts (copying an album writes many files), so they aren't
scanned one by one: the first change starts a 5-second wait, and the rescan
at the end of it covers everything seen meanwhile. Later changes don't push
the wait back, so a long copy shows up every 5 seconds as it goes instead of
only at the end. A change during a scan queues another scan after it, as
before.

This runs while the window is shown, minimized, maximized, in the background
or in front. While it is hidden in the tray, changes are only noted; when the
window comes back, one rescan catches up with them (none if nothing changed).
QML tells `Library` through its `watching` property, bound to the window's
`visible`.

The rescan is the normal incremental scan: only new and changed files (by
modification time) have their tags read again, and gone files are dropped.

## How
`Library` keeps a `QFileSystemWatcher` on every folder of the library.
It doesn't look into subfolders by itself, so the scan also lists all
folders, and after each scan the watch list is brought up to date (new folders
added, gone ones removed). A folder that was empty when it appeared is
watched from then on, so songs copied into it later are found.

The playlists folder is left out: `Playlists` watches it already.

## Limits
- A file changed in place without a rename (some tag editors do this) doesn't
  change its folder on Linux, so the watcher doesn't see it: F5 picks it up.
- Changes made while Musica isn't running are found by the scan at startup,
  as before.
- Each watched folder uses one inotify watch on Linux (the default limit is
  in the tens of thousands per user) and one change handle on Windows.
