// Window snapping on Windows. Qt makes a frameless window a plain popup
// (WS_POPUP), and Windows only snaps windows that can be resized and
// maximized: Win+Left/Right did nothing, while Win+Up/Down still worked.
// The window gets the styles of a framed one back (resizable frame, caption,
// minimize and maximize boxes), and WM_NCCALCSIZE gives the whole window to
// the client area, so the frame those styles bring is never drawn.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "platform/WindowSnap.h"

#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#include <QWindow>

namespace {

constexpr LONG_PTR kSnapStyles = WS_THICKFRAME | WS_CAPTION | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;

// Puts the styles back where Qt took them away (Qt resets a window's
// styles when its state changes, e.g. to and from full screen).
void addStyles(HWND hwnd)
{
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if ((style & kSnapStyles) == kSnapStyles)
        return;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style | kSnapStyles);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

class FrameFilter : public QAbstractNativeEventFilter
{
public:
    explicit FrameFilter(HWND hwnd) : m_hwnd(hwnd) {}

    bool nativeEventFilter(const QByteArray &, void *message, qintptr *result) override
    {
        const MSG *msg = static_cast<const MSG *>(message);
        if (msg->hwnd != m_hwnd || msg->message != WM_NCCALCSIZE || !msg->wParam)
            return false;
        // A maximized window hangs over the screen's edges by its frame:
        // keep it on the work area instead (the taskbar stays visible).
        if (IsZoomed(m_hwnd)) {
            auto *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam);
            MONITORINFO info{};
            info.cbSize = sizeof(info);
            if (GetMonitorInfoW(MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST), &info))
                params->rgrc[0] = info.rcWork;
        }
        *result = 0; // the client area is the whole (proposed) window
        return true;
    }

private:
    HWND m_hwnd;
};

} // namespace

void WindowSnap::enable(QWindow *window)
{
    if (!window)
        return;
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    // Installed first, so the styles' frame never shows, not even once.
    QCoreApplication::instance()->installNativeEventFilter(new FrameFilter(hwnd));
    addStyles(hwnd);
    QObject::connect(window, &QWindow::windowStateChanged, window, [hwnd] { addStyles(hwnd); },
                     Qt::QueuedConnection);
}
