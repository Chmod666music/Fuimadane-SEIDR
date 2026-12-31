#include "FxNativeWindow.h"
#include <X11/Xlib.h>
namespace GranularLab {
FxNativeWindow::~FxNativeWindow() {
    if (connection) XCloseDisplay(static_cast<Display*>(connection));
}
bool FxNativeWindow::poll(void* handle, int fallbackW, int fallbackH) {
    if (!handle) return false;
    if (!connection) connection = XOpenDisplay(nullptr);
    auto* display = static_cast<Display*>(connection);
    if (!display) return false;
    const auto id = reinterpret_cast<Window>(handle);
    if (observed != id) {
        observed = id;
        lastW = lastH = tiny = retries = stable = 0;
    }
    XWindowAttributes attr{};
    if (!XGetWindowAttributes(display, id, &attr) || attr.map_state != IsViewable) {
        tiny = 0;
        return false;
    }
    // Server coordinates are physical pixels. Preserve the last real size, including
    // borders, scale and JUCE's optional input notification bar.
    if (attr.width >= 480 && attr.height >= 360) {
        lastW = attr.width;
        lastH = attr.height;
        tiny = 0;
        if (stable < 4 && ++stable == 4) retries = 0;
        return false;
    }
    stable = 0;
    if (retries >= 3 || ++tiny < 2) return false;
    ++retries;
    tiny = 0;
    XResizeWindow(display, id, lastW ? lastW : fallbackW, lastH ? lastH : fallbackH);
    XFlush(display);
    return true;
}
}
