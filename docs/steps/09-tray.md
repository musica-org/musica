# Step 09 — System tray

Figma has no design for the tray, and there is no mini player.

## Icon
`ui/assets/images/musica-tray.svg`: the logo in a single colour, drawn for
the tray. It is the same on every theme and every panel colour. Hovering it
shows the current song ("Artist — Title"), or "Musica" when nothing is
loaded.

## Clicks
- Left click: show the window, or hide it if it is showing. A minimized
  window gets shown and raised.
- Right click: the menu.

## Menu
The system's own menu, so it follows the system's look rather than the
theme.

| entry | |
|---|---|
| Artist — Title | greyed out, only while a song is loaded |
| previous / play or pause / next | greyed out with no song |
| show musica / hide musica | |
| quit | |

## Close to tray
Options › general › "close to tray", off by default (`ui/closeToTray` in
`settings.ini`). When it's on, the close button hides the window and the music
keeps playing. Quit from the tray menu. On a desktop with no tray, the close
button quits as usual.

## How
`Qt.labs.platform`'s `SystemTrayIcon` and `Menu`, in `Main.qml`, so there is
no new C++ class. Where the platform has no native tray menu (Linux without a
StatusNotifier host) Qt falls back to a widgets `QMenu`, so the app is a
`QApplication` and links Qt Widgets.

On Windows it has to be a plain `QGuiApplication`. With a `QApplication`, Qt
turns its native menus off and makes a `QMenu` there too, but the tray icon of
`Qt.labs.platform` never opens it: right click did nothing up to 0.4.0-dev.1.
