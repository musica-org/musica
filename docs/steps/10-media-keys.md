# Step 10 — System-wide media keys

The keyboard's media keys, and the desktop's own "now playing" controls,
control Musica even when its window is in the background or hidden in the
tray. The in-app hotkeys (`06-hotkeys.md`) still only work while the window
has focus.

`platform/MediaKeys.h` is one class with one implementation per OS, created
in `main.cpp` once the window exists.

## Linux: MPRIS
`platform/linux/MediaKeys.cpp`. Musica registers
`org.mpris.MediaPlayer2.musica` on the session bus. KDE and GNOME route the
media keys to it, their media widgets show it, and `playerctl` works with it.
A second copy running at the same time registers as `…musica.instance<pid>`.

| MPRIS | Musica |
|---|---|
| Play, Pause, PlayPause, Stop | play / pause (Stop pauses: Musica has no stop) |
| Next, Previous | next / previous song |
| Seek, SetPosition | seeking (`Seeked` is sent when the position jumps, from anywhere) |
| Metadata | title, artist, album, length, file, cover (`mpris:artUrl`, from the library) |
| Volume | the player-bar volume |
| Shuffle, LoopStatus | shuffle; repeat off / queue (`Playlist`) / song (`Track`) |
| Raise, Quit | show the window (also from the tray); quit |

There's no track list and no OpenUri, and the rate is always 1.

Qt D-Bus needs one adaptor class per D-Bus interface, so there are two:
`MprisRoot` and `MprisPlayer`. They live in the `.cpp`, not in a header.

## Windows: System Media Transport Controls
`platform/windows/MediaKeys.cpp`, through C++/WinRT from the Windows SDK
(linked with `windowsapp`). The controls are tied to the main window
(`ISystemMediaTransportControlsInterop::GetForWindow`). Hiding the window in
the tray keeps them working.

- Play, pause, stop (pauses), next, previous.
- Shows the title, artist, album and the cover in the volume flyout's media
  panel and on the lock screen. The cover loads asynchronously and is dropped
  if the song changed meanwhile.
- Button presses arrive on a WinRT thread and are handed to the Player's
  thread.

## macOS
Not yet: `platform/MediaKeys.cpp` is an empty stub. The plan is
`MPRemoteCommandCenter` and `MPNowPlayingInfoCenter`, once there is a macOS
build.
