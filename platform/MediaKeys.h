#pragma once

#include <QObject>

#include <memory>

class Player;
class QWindow;

/// System-wide media keys and the desktop's "now playing" controls, so
/// Musica can be controlled while it is in the background or hidden in the
/// tray. Shows the current song and forwards play / pause / next / previous
/// (and more, where the system offers it) to the Player.
///
/// One implementation per OS:
/// - Linux: MPRIS over D-Bus (`linux/MediaKeys.cpp`), which media keys,
///   desktop media widgets and `playerctl` all use.
/// - Windows: System Media Transport Controls (`windows/MediaKeys.cpp`),
///   the media keys and the volume flyout's media panel.
/// - macOS: nothing yet (`MediaKeys.cpp`).
class MediaKeys : public QObject
{
    Q_OBJECT

public:
    /// `window`: the main window (Windows ties the controls to it; Linux
    /// raises it when asked).
    MediaKeys(Player *player, QWindow *window, QObject *parent = nullptr);
    ~MediaKeys() override;

private:
    struct Private;
    std::unique_ptr<Private> d;
};
