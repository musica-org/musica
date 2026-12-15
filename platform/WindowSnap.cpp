// Window snapping on systems where the window manager does it alone (Linux,
// macOS): nothing to do.
#include "platform/WindowSnap.h"

void WindowSnap::enable(QWindow *) {}
