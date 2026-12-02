// InstLampTestButton -- minimal XFrame example (C++).
// Build: g++ -std=c++17 -I/opt/lightgui/widgets/components -I/opt/lightgui/widgets InstLampTestButton.cpp -lX11 -o InstLampTestButton
// Run under Xvfb (or a real X server); close the window to quit.
// Setup mirrors the widget's own demo in widgets/components/InstLampTestButton/main_InstLampTestButton.cpp.
#include "InstLampTestButton/InstLampTestButton.h"
#include "InstPanelLampRed/InstPanelLampRed.h"
#include "InstPanelLampGreen/InstPanelLampGreen.h"

#include <cstdio>

int main() {
    Display* display = XOpenDisplay(nullptr);
    if (!display) { return 1; }
    int screen = DefaultScreen(display);
    Window window = XCreateSimpleWindow(display, RootWindow(display, screen), 100, 100, 800, 600, 1, BlackPixel(display, screen), WhitePixel(display, screen));
    XStoreName(display, window, "InstLampTestButton - XFrame demo");
    XSelectInput(display, window, ExposureMask | KeyPressMask | StructureNotifyMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
    Atom deleteWindowMessage = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &deleteWindowMessage, 1);
    XMapWindow(display, window);
    GC gc = DefaultGC(display, screen);
    SStyle_Manager styles(display, window, screen, gc);
    styles.add_style_ex("default", Srgb{225, 225, 225}, Srgb{120, 120, 120}, Srgb{60, 60, 60}, Srgb{20, 20, 20}, 6, 1, "-misc-fixed-medium-r-normal--13-*");
    styles.add_style_ex("dark", Srgb{45, 45, 48}, Srgb{20, 20, 22}, Srgb{200, 200, 200}, Srgb{240, 240, 240}, 6, 1, "-misc-fixed-medium-r-normal--13-*");
    styles.set_active_style_byName("default");
    InstPanelLampRed lamp_r(display, screen, window, gc, &styles, 20, 20, 200, 200);
    InstPanelLampGreen lamp_g(display, screen, window, gc, &styles, 240, 20, 200, 200);
    InstLampTestButton widget(display, screen, window, gc, &styles, 20, 260, 200, 200);
    widget.add_lamp([&](bool v) { lamp_r.set_on(v); }, [&]() { return lamp_r.is_on(); });
    widget.add_lamp([&](bool v) { lamp_g.set_on(v); }, [&]() { return lamp_g.is_on(); });
    widget.set_on_test([](bool testing) { (void)testing; });
    auto draw_all = [&]() { lamp_r.draw(); lamp_g.draw(); widget.draw(); };
    draw_all();
    XFlush(display);
    bool running = true;
    while (running) {
        XEvent event;
        XNextEvent(display, &event);
        bool handled = false;
        switch (event.type) {
        case Expose:
            handled = true;
            break;
        case ButtonPress:
            handled = widget.on_button_press(event.xbutton.x, event.xbutton.y, event.xbutton.button);
            if (!handled) handled = lamp_r.on_button_press(event.xbutton.x, event.xbutton.y, event.xbutton.button);
            if (!handled) handled = lamp_g.on_button_press(event.xbutton.x, event.xbutton.y, event.xbutton.button);
            break;
        case ButtonRelease:
            handled = widget.on_button_release(event.xbutton.x, event.xbutton.y, event.xbutton.button);
            if (!handled) handled = lamp_r.on_button_release(event.xbutton.x, event.xbutton.y, event.xbutton.button);
            if (!handled) handled = lamp_g.on_button_release(event.xbutton.x, event.xbutton.y, event.xbutton.button);
            break;
        case MotionNotify:
            handled = widget.on_motion(event.xmotion.x, event.xmotion.y);
            lamp_r.on_motion(event.xmotion.x, event.xmotion.y);
            lamp_g.on_motion(event.xmotion.x, event.xmotion.y);
            break;
        case KeyPress: {
            char buffer[32];
            KeySym key = 0;
            int n = XLookupString(&event.xkey, buffer, (int)sizeof(buffer) - 1, &key, nullptr);
            buffer[n] = 0;
            handled = widget.on_key(key, buffer);
            break;
        }
        case ClientMessage:
            if ((Atom)event.xclient.data.l[0] == deleteWindowMessage) {
                running = false;
            }
            break;
        }
        if (handled) {
            XClearWindow(display, window);
            draw_all();
            XFlush(display);
        }
    }
    XCloseDisplay(display);
    return 0;
}
