// xframe_canvas_core.cpp — the X11 side of the unified XFrame-native
// canvas. Ported from widgets/layout/main_layout.cpp (NOT modified):
// the same rendering, handles, drag/double-click interaction and state
// file. Differences: no status bar, no script mode, no s/q keys, and
// the canvas Window is owned by the GTK side (created under a
// GtkSocket), not by this file.
//
// Event delivery note: this core never polls XPending itself. The GTK
// side installs a GDK event handler and forwards the translated events
// here. Polling was tried first (prototypes, Nov 29 2026) and cannot
// work: GDK drains the shared X connection in its own main-loop source,
// so a GLib timeout calling XPending always sees an empty queue and
// every canvas event — including Expose — is consumed by GDK first.
// The GDK handler is the only path that receives them.

#include "xframe_canvas_core.h"

#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <time.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "common/ico.h"
#include "common/registry.h"

namespace {

// --- handles ------------------------------------------------------------
// Handles are drawn 16px and the hit test pads them by 8px on every side
// (a 32x32 grab target): 12px proved too small to grab reliably.
// (Same constants as the standalone layout; the 30px DPI-scaled size
// from the cancelled handles subagent is NOT used.)
enum { H_NW = 0, H_N, H_NE, H_E, H_SE, H_S, H_SW, H_W };
const int kHandleSize = 13;
const int kHandleHitPad = 8;

long now_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

}  // namespace

struct XFrameCanvasCore {
    Display* dpy = nullptr;
    int screen = 0;
    Window win = 0;
    GC gc = 0;
    XFontStruct* font = nullptr;
    int win_w = 800, win_h = 600;
    SStyle_Manager* styles = nullptr;

    struct Placed {
        int id;
        int type;  // index into lg::kWidgetNames
        int x, y, w, h;
        int border_width = 0;
        std::string border_color;  // "#rrggbb" or "" for none
        int border_radius = 0;
        std::unique_ptr<lg::IWidget> wdg;
        std::map<std::string, std::string> props;
        std::vector<std::string> signals;
    };
    std::vector<Placed> placed;
    int next_id = 1;
    int last_placed_id = -1;
    int selected_id = -1;
    bool handles_on = false;
    int sel_type = -1;  // type selected in the palette, -1 = none
    std::string sel_name;
    int border_width = 0;
    std::string border_color;
    int border_radius = 0;

    // Drag state (same as the standalone layout).
    bool dragging = false, handle_drag = false;
    int drag_handle = -1, grab_dx = 0, grab_dy = 0;
    int press_x = 0, press_y = 0;
    bool drag_active = false;
    int drag_start_x = 0, drag_start_y = 0;
    long last_press_ms = 0;
    int last_press_id = -1;

    unsigned long col_bg = 0, col_grid = 0, col_sel = 0, col_handle = 0,
                  col_handle_bdr = 0;
};

namespace {

XFrameCanvasCore::Placed* find_placed(XFrameCanvasCore* c, int id) {
    for (auto& p : c->placed)
        if (p.id == id) return &p;
    return nullptr;
}

void handle_rect(const XFrameCanvasCore::Placed& p, int h, int& hx,
                 int& hy) {
    int cx = p.x + p.w / 2, cy = p.y + p.h / 2;
    int xs[8] = {p.x, cx, p.x + p.w, p.x + p.w,
                 p.x + p.w, cx, p.x, p.x};
    int ys[8] = {p.y, p.y, p.y, cy,
                 p.y + p.h, p.y + p.h, p.y + p.h, cy};
    hx = xs[h] - kHandleSize / 2;
    hy = ys[h] - kHandleSize / 2;
}

int handle_at(XFrameCanvasCore* c, int mx, int my) {
    if (!c->handles_on || c->selected_id < 0) return -1;
    XFrameCanvasCore::Placed* p = find_placed(c, c->selected_id);
    if (!p) return -1;
    for (int h = 0; h < 8; ++h) {
        int hx, hy;
        handle_rect(*p, h, hx, hy);
        if (mx >= hx - kHandleHitPad &&
            mx <= hx + kHandleSize + kHandleHitPad &&
            my >= hy - kHandleHitPad &&
            my <= hy + kHandleSize + kHandleHitPad)
            return h;
    }
    return -1;
}

void apply_handle_drag(XFrameCanvasCore::Placed& p, int h, int dx, int dy) {
    int x = p.x, y = p.y, w = p.w, hh = p.h;
    switch (h) {
        case H_NW: x += dx; y += dy; w -= dx; hh -= dy; break;
        case H_N: y += dy; hh -= dy; break;
        case H_NE: y += dy; w += dx; hh -= dy; break;
        case H_E: w += dx; break;
        case H_SE: w += dx; hh += dy; break;
        case H_S: hh += dy; break;
        case H_SW: x += dx; w -= dx; hh += dy; break;
        case H_W: x += dx; w -= dx; break;
    }
    if (w < 24) w = 24;
    if (hh < 16) hh = 16;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    p.x = x;
    p.y = y;
    p.w = w;
    p.h = hh;
    p.wdg->set_bounds(x, y, w, hh);
}

void write_state(XFrameCanvasCore* c) {
    FILE* f = fopen(xframe_core_state_path().c_str(), "w");
    if (!f) return;
    for (const auto& p : c->placed) {
        fprintf(f, "%d %s %d %d %d %d selected=%d handles=%d border=%d %s %d\n",
                p.id, lg::kWidgetNames[p.type], p.x, p.y, p.w, p.h,
                p.id == c->selected_id ? 1 : 0,
                c->handles_on && p.id == c->selected_id ? 1 : 0,
                p.border_width,
                p.border_color.empty() ? "-" : p.border_color.c_str(),
                p.border_radius);
    }
    fclose(f);
}

}  // namespace

std::string xframe_core_state_path() {
    const char* e = getenv("LIGHTGUI_XFRAME_STATE");
    if (e && *e) return e;
    return "/tmp/lightgui-xframe-canvas-state.txt";
}

XFrameCanvasCore* xframe_core_create(Display* dpy, int screen, Window win,
                                     int w, int h) {
    if (!dpy || !win) return nullptr;
    auto* c = new XFrameCanvasCore();
    c->dpy = dpy;
    c->screen = screen;
    c->win = win;
    c->win_w = w > 0 ? w : 800;
    c->win_h = h > 0 ? h : 600;
    c->gc = XCreateGC(dpy, win, 0, nullptr);
    if (!c->gc) {
        delete c;
        return nullptr;
    }
    c->font = XLoadQueryFont(dpy, "-misc-fixed-medium-r-normal--13-*");
    if (!c->font) c->font = XLoadQueryFont(dpy, "fixed");
    // No status bar in the embedded canvas, so a missing font is not
    // fatal: the style manager takes a font NAME, not this struct.
    c->col_bg = WhitePixel(dpy, screen);
    c->col_grid = lg::alloc_color(dpy, screen, 225, 225, 228);
    c->col_sel = lg::alloc_color(dpy, screen, 37, 99, 235);
    c->col_handle = lg::alloc_color(dpy, screen, 255, 127, 0);
    c->col_handle_bdr = BlackPixel(dpy, screen);

    c->styles = new SStyle_Manager(dpy, win, screen, c->gc);
    c->styles->add_style_ex("default", Srgb{225, 225, 225},
                            Srgb{120, 120, 120}, Srgb{60, 60, 60},
                            Srgb{20, 20, 20}, 6, 1,
                            "-misc-fixed-medium-r-normal--13-*");
    c->styles->add_style_ex("dark", Srgb{45, 45, 48}, Srgb{20, 20, 22},
                            Srgb{200, 200, 200}, Srgb{240, 240, 240}, 6, 1,
                            "-misc-fixed-medium-r-normal--13-*");
    c->styles->set_active_style_byName("default");
    return c;
}

void xframe_core_destroy(XFrameCanvasCore* c) {
    if (!c) return;
    // Do NOT XFreeFont(c->font): process-lifetime resource, and the
    // display may already be closed at teardown (see the note in
    // widgets/core/xframe_core.h about XFreeFont corrupting the heap).
    delete c->styles;
    if (c->gc) XFreeGC(c->dpy, c->gc);
    delete c;
}

void xframe_core_resize(XFrameCanvasCore* c, int w, int h) {
    if (!c) return;
    if (w > 0) c->win_w = w;
    if (h > 0) c->win_h = h;
}

void xframe_core_redraw(XFrameCanvasCore* c) {
    if (!c) return;
    Display* dpy = c->dpy;
    Window win = c->win;
    GC gc = c->gc;
    XSetForeground(dpy, gc, c->col_bg);
    XFillRectangle(dpy, win, gc, 0, 0, (unsigned)c->win_w,
                   (unsigned)c->win_h);
    // Dotted canvas grid.
    XSetForeground(dpy, gc, c->col_grid);
    for (int gx = 24; gx < c->win_w; gx += 24)
        for (int gy = 24; gy < c->win_h; gy += 24)
            XDrawPoint(dpy, win, gc, gx, gy);
    for (auto& p : c->placed) p.wdg->draw();
    // Selection outline + handles.
    if (c->selected_id >= 0) {
        XFrameCanvasCore::Placed* p = find_placed(c, c->selected_id);
        if (p) {
            XSetForeground(dpy, gc, c->col_sel);
            XSetLineAttributes(dpy, gc, 1, LineOnOffDash, CapButt,
                               JoinMiter);
            XDrawRectangle(dpy, win, gc, p->x - 2, p->y - 2,
                           (unsigned)(p->w + 4), (unsigned)(p->h + 4));
            XSetLineAttributes(dpy, gc, 1, LineSolid, CapButt, JoinMiter);
            if (c->handles_on) {
                for (int h = 0; h < 8; ++h) {
                    int hx, hy;
                    handle_rect(*p, h, hx, hy);
                    XSetForeground(dpy, gc, c->col_handle);
                    XFillRectangle(dpy, win, gc, hx, hy, kHandleSize,
                                   kHandleSize);
                    XSetForeground(dpy, gc, c->col_handle_bdr);
                    XDrawRectangle(dpy, win, gc, hx, hy, kHandleSize - 1,
                                   kHandleSize - 1);
                }
            }
        }
    }
    XFlush(dpy);
}

int xframe_core_place(XFrameCanvasCore* c, int type, int x, int y, int w,
                      int h) {
    if (!c) return -1;
    if (type < 0 || type >= lg::kWidgetCount) return -1;
    if (w <= 0) w = lg::kWidgetDefaultW[type];
    if (h <= 0) h = lg::kWidgetDefaultH[type];
    if (x < 0) x = (c->win_w - w) / 2;
    if (y < 0) y = (c->win_h - h) / 2;
    auto wdg = lg::create_widget(type, c->dpy, c->screen, c->win, c->gc,
                                 c->styles, x, y, w, h);
    if (!wdg) return -1;
    // Per-widget border: clone the active style, override the border
    // fields that are set, and point this widget at the clone, so its
    // own draw_polished() draws the rounded border (fill + outline).
    if (c->border_width > 0 || !c->border_color.empty() ||
        c->border_radius > 0) {
        Srgb lc{0, 0, 0};
        bool has_color = false;
        if (c->border_color.size() == 7 && c->border_color[0] == '#') {
            lc.r = std::stoi(c->border_color.substr(1, 2), nullptr, 16);
            lc.g = std::stoi(c->border_color.substr(3, 2), nullptr, 16);
            lc.b = std::stoi(c->border_color.substr(5, 2), nullptr, 16);
            has_color = true;
        }
        std::string sname = "border_" + std::to_string(c->next_id);
        c->styles->add_border_style("", sname, lc, has_color,
                                    c->border_radius, c->border_width);
        wdg->set_style_name(sname);
    }
    int id = c->next_id++;
    c->last_placed_id = id;
    c->placed.push_back({id, type, x, y, w, h, c->border_width,
                         c->border_color, c->border_radius,
                         std::move(wdg), {}, {}});
    c->selected_id = id;
    c->handles_on = false;
    write_state(c);
    return id;
}

bool xframe_core_move(XFrameCanvasCore* c, int id, int x, int y) {
    if (!c) return false;
    XFrameCanvasCore::Placed* p = find_placed(c, id);
    if (!p) return false;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    p->x = x;
    p->y = y;
    p->wdg->set_bounds(p->x, p->y, p->w, p->h);
    write_state(c);
    return true;
}

bool xframe_core_resize_widget(XFrameCanvasCore* c, int id, int w, int h) {
    if (!c) return false;
    XFrameCanvasCore::Placed* p = find_placed(c, id);
    if (!p) return false;
    if (w < 24) w = 24;
    if (h < 16) h = 16;
    p->w = w;
    p->h = h;
    p->wdg->set_bounds(p->x, p->y, w, h);
    write_state(c);
    return true;
}

bool xframe_core_delete(XFrameCanvasCore* c, int id) {
    if (!c) return false;
    for (size_t i = 0; i < c->placed.size(); ++i) {
        if (c->placed[i].id == id) {
            c->placed.erase(c->placed.begin() + (long)i);
            if (c->selected_id == id) {
                c->selected_id = -1;
                c->handles_on = false;
            }
            if (c->last_placed_id == id)
                c->last_placed_id =
                    c->placed.empty() ? -1 : c->placed.back().id;
            write_state(c);
            return true;
        }
    }
    return false;
}

bool xframe_core_select(XFrameCanvasCore* c, int id) {
    if (!c) return false;
    if (!find_placed(c, id)) return false;
    c->selected_id = id;
    c->handles_on = false;
    write_state(c);
    return true;
}

bool xframe_core_show_handles(XFrameCanvasCore* c, int id) {
    if (!c) return false;
    if (!find_placed(c, id)) return false;
    c->selected_id = id;
    c->handles_on = true;
    write_state(c);
    return true;
}

int xframe_core_count(XFrameCanvasCore* c) {
    if (!c) return 0;
    return (int)c->placed.size();
}

std::vector<XFramePlacedInfo> xframe_core_placed(XFrameCanvasCore* c) {
    std::vector<XFramePlacedInfo> out;
    if (!c) return out;
    for (const auto& p : c->placed) {
        XFramePlacedInfo info;
        info.id = p.id;
        info.type = p.type;
        info.name = lg::kWidgetNames[p.type];
        info.x = p.x;
        info.y = p.y;
        info.w = p.w;
        info.h = p.h;
        info.border_width = p.border_width;
        info.border_color = p.border_color;
        info.border_radius = p.border_radius;
        info.props = p.props;
        info.signals = p.signals;
        info.selected = (p.id == c->selected_id);
        info.handles_on = c->handles_on && p.id == c->selected_id;
        out.push_back(info);
    }
    return out;
}

void xframe_core_set_selected_type(XFrameCanvasCore* c, int index) {
    if (!c) return;
    c->sel_type = index;
    c->sel_name =
        (index >= 0 && index < lg::kWidgetCount)
            ? lg::kWidgetNames[index]
            : std::string();
}

int xframe_core_selected_type(XFrameCanvasCore* c) {
    if (!c) return -1;
    return c->sel_type;
}

int xframe_core_selected_id(XFrameCanvasCore* c) {
    if (!c) return -1;
    return c->selected_id;
}

bool xframe_core_apply_prop(XFrameCanvasCore* c, int id,
                            const std::string& name,
                            const std::string& value) {
    if (!c) return false;
    XFrameCanvasCore::Placed* p = find_placed(c, id);
    if (!p) return false;
    p->props[name] = value;
    if (name == "text" || name == "label" || name == "caption")
        return p->wdg->set_text(value);
    if (name == "enabled") return p->wdg->set_enabled(value == "true");
    if (name == "visible") return p->wdg->set_visible(value == "true");
    return true;  // stored only; live-apply for other props is later work
}

bool xframe_core_set_signal(XFrameCanvasCore* c, int id,
                            const std::string& signal, bool on) {
    if (!c) return false;
    XFrameCanvasCore::Placed* p = find_placed(c, id);
    if (!p) return false;
    auto it = std::find(p->signals.begin(), p->signals.end(), signal);
    if (on) {
        if (it == p->signals.end()) p->signals.push_back(signal);
    } else if (it != p->signals.end()) {
        p->signals.erase(it);
    }
    return true;
}

void xframe_core_set_border(XFrameCanvasCore* c, int width,
                            const std::string& color_hex, int radius) {
    if (!c) return;
    c->border_width = width;
    c->border_color = color_hex;
    c->border_radius = radius;
}

// --- input ---------------------------------------------------------------

int xframe_core_button_press(XFrameCanvasCore* c, int x, int y,
                             unsigned int button) {
    if (!c) return 0;
    if (button != 1) return 0;
    int h = handle_at(c, x, y);
    if (h >= 0) {
        c->handle_drag = true;
        c->drag_handle = h;
        c->drag_start_x = x;
        c->drag_start_y = y;
        return 0;
    }
    // Topmost placed widget containing the point.
    XFrameCanvasCore::Placed* hit = nullptr;
    for (auto it = c->placed.rbegin(); it != c->placed.rend(); ++it) {
        if (x >= it->x && x <= it->x + it->w && y >= it->y &&
            y <= it->y + it->h) {
            hit = &(*it);
            break;
        }
    }
    long t = now_ms();
    if (hit) {
        // Double-click rule: two presses within 450 ms on the same
        // widget show the handles, regardless of a small jiggle
        // between them — a human double-click jiggles beyond the 8px
        // drag threshold, so the first press may drag the widget a
        // few px; the widget follows the pointer (grab offset is
        // fixed), so the second press still lands on it.
        bool dbl =
            (hit->id == c->last_press_id && t - c->last_press_ms < 450);
        c->last_press_ms = t;
        c->last_press_id = hit->id;
        if (dbl) {
            c->selected_id = hit->id;
            c->handles_on = true;
            write_state(c);
            xframe_core_redraw(c);
            return 0;
        }
        c->selected_id = hit->id;
        c->handles_on = false;
        c->dragging = true;
        c->drag_active = false;
        c->press_x = x;
        c->press_y = y;
        c->grab_dx = x - hit->x;
        c->grab_dy = y - hit->y;
        write_state(c);
        xframe_core_redraw(c);
        return 0;
    }
    c->last_press_ms = t;
    c->last_press_id = -1;
    if (c->handles_on || c->selected_id >= 0) {
        c->handles_on = false;
        c->selected_id = -1;
        write_state(c);
        xframe_core_redraw(c);
    }
    if (c->sel_type >= 0) {
        int w = lg::kWidgetDefaultW[c->sel_type];
        int hh = lg::kWidgetDefaultH[c->sel_type];
        int id = xframe_core_place(c, c->sel_type, x - w / 2, y - hh / 2,
                                   w, hh);
        if (id >= 0) xframe_core_redraw(c);
        return 0;
    }
    return 1;  // empty click, nothing pending
}

void xframe_core_button_release(XFrameCanvasCore* c, int x, int y,
                                unsigned int button) {
    if (!c) return;
    (void)button;
    if (c->handle_drag || c->dragging) {
        write_state(c);
        xframe_core_redraw(c);
    }
    // Forward release to the selected widget (click states).
    if (c->selected_id >= 0) {
        XFrameCanvasCore::Placed* p = find_placed(c, c->selected_id);
        if (p) p->wdg->on_button_release(x, y, 1);
    }
    c->dragging = false;
    c->handle_drag = false;
    c->drag_handle = -1;
}

void xframe_core_motion(XFrameCanvasCore* c, int x, int y) {
    if (!c) return;
    if (c->handle_drag && c->selected_id >= 0) {
        XFrameCanvasCore::Placed* p = find_placed(c, c->selected_id);
        if (p) {
            apply_handle_drag(*p, c->drag_handle, x - c->drag_start_x,
                              y - c->drag_start_y);
            c->drag_start_x = x;
            c->drag_start_y = y;
            write_state(c);
            xframe_core_redraw(c);
        }
    } else if (c->dragging && c->selected_id >= 0) {
        XFrameCanvasCore::Placed* p = find_placed(c, c->selected_id);
        if (p) {
            // Drag threshold: ignore sub-8px jitter so a double-click
            // does not shift the widget out from under the second press.
            if (!c->drag_active) {
                if (abs(x - c->press_x) <= 8 && abs(y - c->press_y) <= 8)
                    return;
                c->drag_active = true;
            }
            p->x = x - c->grab_dx;
            p->y = y - c->grab_dy;
            if (p->x < 0) p->x = 0;
            if (p->y < 0) p->y = 0;
            p->wdg->set_bounds(p->x, p->y, p->w, p->h);
            write_state(c);
            xframe_core_redraw(c);
        }
    } else {
        // Forward motion to the hovered widget (hover states).
        for (auto& p : c->placed) {
            if (p.wdg->contains(x, y)) p.wdg->on_motion(x, y);
        }
    }
}

void xframe_core_key(XFrameCanvasCore* c, KeySym key) {
    if (!c) return;
    if (key == XK_Delete || key == XK_BackSpace) {
        if (c->selected_id >= 0) {
            xframe_core_delete(c, c->selected_id);
            xframe_core_redraw(c);
        }
    } else if (key == XK_Escape) {
        c->handles_on = false;
        c->selected_id = -1;
        write_state(c);
        xframe_core_redraw(c);
    }
    // No s/q: the embedded canvas never saves or quits the designer.
}
