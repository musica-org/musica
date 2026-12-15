#pragma once

class QWindow;

/// Lets the system snap Musica's frameless window like a framed one.
///
/// One implementation per OS:
/// - Windows (`windows/WindowSnap.cpp`): a frameless window has none of the
///   styles Windows wants before it snaps a window (Win+Left/Right, dragging
///   to a screen edge, the snap layouts). They are put back, and the frame
///   they bring is kept out of sight.
/// - Linux and macOS: nothing (`WindowSnap.cpp`); the window manager snaps
///   frameless windows, or doesn't, on its own.
namespace WindowSnap {

/// Turns snapping on for `window` (the main window). Call it once the
/// window exists; nullptr is ignored.
void enable(QWindow *window);

} // namespace WindowSnap
