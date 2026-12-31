#include "../Source/FxNativeWindow.h"
#include <X11/Xlib.h>
#include <cassert>
int main() {
    Display* d = XOpenDisplay(nullptr);
    assert(d);
    Window w = XCreateSimpleWindow(d,DefaultRootWindow(d),0,0,1068,814,0,0,0);
    auto id = reinterpret_cast<void*>(w);
    XMapWindow(d,w);
    XSync(d,False);
    GranularLab::FxNativeWindow guard;
    assert(!guard.poll(id,1000,800));
    XResizeWindow(d,w,8,34);
    XSync(d,False);
    assert(!guard.poll(id,1000,800));
    assert(guard.poll(id,1000,800));
    assert(!guard.poll(id,1000,800));
    XWindowAttributes attr{};
    assert(XGetWindowAttributes(d,w,&attr));
    assert(attr.width==1068 && attr.height==814);
    XDestroyWindow(d,w);
    XCloseDisplay(d);
}
