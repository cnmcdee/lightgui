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

// Phase 4: props.h FIRST -- <X11/Xlib.h> #defines Bool as int (see
// xframe_canvas_core.h), which breaks the PropKind::Bool enumerator
// if props.h is parsed after it.
#include "props.h"

#include "xframe_canvas_core.h"

#include <X11/Xutil.h>
#include <tuple>
#include <X11/keysym.h>

#include <time.h>

#include <algorithm>
#include <cctype>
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
        // Per-widget style w{id}_style ("" = none yet; the widget then
        // uses its placement border style, or the active style).
        std::string style_name;
        // True when place() created a border_<id> style for this widget.
        bool has_border_style = false;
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

// --- Phase 1 live-apply helpers ----------------------------------------
// Prop accessors (Bool is "true"/"false", Int/Double are plain numbers).
// Colours arrive as the raw Inspector entry text, so accept everything the
// generator's parse_color() accepts: named colours, "#rgb"/"#rrggbb" and
// "rgb(r,g,b)" (the Phase 4 table defaults/display use the rgb(...) form;
// the Pick... chooser stores hex). Live-apply and generation must never
// disagree on a colour.
bool parse_hex_color(const std::string& s, Srgb& out) {
    auto clamp255 = [](int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); };
    std::string t;
    for (char c : s)
        if (!std::isspace((unsigned char)c)) t += c;
    if (t.empty()) return false;
    std::string low = t;
    for (char& c : low) c = (char)std::tolower((unsigned char)c);
    static const std::map<std::string, std::tuple<int, int, int>> kNamed = {
        {"black", {0, 0, 0}},     {"white", {255, 255, 255}},
        {"red", {255, 0, 0}},     {"green", {0, 128, 0}},
        {"blue", {0, 0, 255}},    {"yellow", {255, 255, 0}},
        {"cyan", {0, 255, 255}},  {"magenta", {255, 0, 255}},
        {"gray", {128, 128, 128}}, {"grey", {128, 128, 128}},
        {"orange", {255, 165, 0}}, {"purple", {128, 0, 128}},
    };
    auto ni = kNamed.find(low);
    if (ni != kNamed.end()) {
        std::tie(out.r, out.g, out.b) = ni->second;
        return true;
    }
    if (t[0] == '#') {
        std::string h = t.substr(1);
        if (h.size() == 3) h = {h[0], h[0], h[1], h[1], h[2], h[2]};
        if (h.size() != 6) return false;
        try {
            out.r = std::stoi(h.substr(0, 2), nullptr, 16);
            out.g = std::stoi(h.substr(2, 2), nullptr, 16);
            out.b = std::stoi(h.substr(4, 2), nullptr, 16);
        } catch (...) {
            return false;
        }
        return true;
    }
    if (low.rfind("rgb(", 0) == 0 && !t.empty() && t.back() == ')') {
        std::string inner = t.substr(4, t.size() - 5);
        std::vector<std::string> parts;
        size_t pos = 0;
        while (true) {
            size_t comma = inner.find(',', pos);
            parts.push_back(inner.substr(
                pos, comma == std::string::npos ? std::string::npos
                                                : comma - pos));
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        if (parts.size() < 3) return false;
        try {
            out.r = clamp255(std::stoi(parts[0]));
            out.g = clamp255(std::stoi(parts[1]));
            out.b = clamp255(std::stoi(parts[2]));
        } catch (...) {
            return false;
        }
        return true;
    }
    return false;
}

std::string prop_str(const XFrameCanvasCore::Placed* p,
                     const std::string& name, const std::string& def) {
    auto it = p->props.find(name);
    return it == p->props.end() ? def : it->second;
}

bool prop_bool(const XFrameCanvasCore::Placed* p, const std::string& name,
               bool def) {
    auto it = p->props.find(name);
    if (it == p->props.end()) return def;
    return it->second == "true" || it->second == "1";
}

int prop_int(const XFrameCanvasCore::Placed* p, const std::string& name,
             int def) {
    auto it = p->props.find(name);
    if (it == p->props.end()) return def;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return def;
    }
}

double prop_double(const XFrameCanvasCore::Placed* p,
                   const std::string& name, double def) {
    auto it = p->props.find(name);
    if (it == p->props.end()) return def;
    try {
        return std::stod(it->second);
    } catch (...) {
        return def;
    }
}

bool parse_int_strict(const std::string& s, int& out) {
    try {
        size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos != s.size()) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_double_strict(const std::string& s, double& out) {
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size()) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

// Clamp w/h to the widget's min/max constraints (Phase 1, section 1).
// A 0 constraint means unset.
void clamp_to_constraints(const XFrameCanvasCore::Placed* p, int& w,
                          int& h) {
    int minw = prop_int(p, "min-width", 0);
    int minh = prop_int(p, "min-height", 0);
    int maxw = prop_int(p, "max-width", 0);
    int maxh = prop_int(p, "max-height", 0);
    if (minw > 0 && w < minw) w = minw;
    if (minh > 0 && h < minh) h = minh;
    if (maxw > 0 && w > maxw) w = maxw;
    if (maxh > 0 && h > maxh) h = maxh;
}

// Build the XLFD for a per-widget font (Phase 1, Flag 2) and return the
// first candidate the X server actually has (XListFonts probe).
// family "" = "fixed"; size is clamped to 6..72. Chain: family/size/
// bold/italic, then oblique for italic, then plain, then fixed at the
// requested size, then the fixed 13 default. A family starting with
// '-' is a full XLFD pattern and is tried verbatim first.
// A wildcard pattern can match a two-byte font first (e.g. a JIS fixed
// font at size 16, which has no misc twin). XDrawString with 1-byte
// Latin text draws nothing with such a font, so every match is listed
// and the first SINGLE-BYTE font (min_byte1 == max_byte1 == 0) wins;
// its full XLFD name is returned, since the pattern itself would
// re-resolve to the two-byte font.
std::string font_xlfd_for(Display* dpy, const std::string& family,
                          int size, bool bold, bool italic) {
    if (size < 6) size = 6;
    if (size > 72) size = 72;
    std::string fam = family;
    for (char& ch : fam) ch = (char)std::tolower((unsigned char)ch);
    if (fam.empty()) fam = "fixed";
    std::string weight = bold ? "bold" : "medium";
    std::string slant = italic ? "i" : "r";
    std::string sz = std::to_string(size);
    std::vector<std::string> cands;
    if (!fam.empty() && fam[0] == '-') {
        cands.push_back(fam);
    } else {
        cands.push_back("-*-" + fam + "-" + weight + "-" + slant +
                        "-normal--" + sz + "-*");
        if (italic)
            cands.push_back("-*-" + fam + "-" + weight + "-o-normal--" +
                            sz + "-*");
        cands.push_back("-*-" + fam + "-medium-r-normal--" + sz + "-*");
    }
    cands.push_back("-*-fixed-" + weight + "-" + slant + "-normal--" +
                    sz + "-*");
    if (italic)
        cands.push_back("-*-fixed-" + weight + "-o-normal--" + sz + "-*");
    cands.push_back("-*-fixed-medium-r-normal--" + sz + "-*");
    cands.push_back("-misc-fixed-medium-r-normal--13-*");
    for (const auto& pat : cands) {
        int count = 0;
        char** list = XListFonts(dpy, pat.c_str(), 64, &count);
        if (!list) continue;
        for (int i = 0; i < count; ++i) {
            XFontStruct* f = XLoadQueryFont(dpy, list[i]);
            if (!f) continue;
            bool single_byte = (f->min_byte1 == 0 && f->max_byte1 == 0);
            XFreeFont(dpy, f);
            if (single_byte) {
                std::string hit = list[i];
                XFreeFontNames(list);
                return hit;
            }
        }
        XFreeFontNames(list);
    }
    return "-misc-fixed-medium-r-normal--13-*";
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
    clamp_to_constraints(&p, w, hh);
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

// Rebuild the per-widget style w{id}_style from the current props
// (Phase 1, section 3.2): background, foreground, border-width/
// border-color/border-radius and the per-widget font. The style is
// built on the placement border style when one exists, so a border
// set at place time survives a background/font edit. The w style
// always owns its font (add_widget_style loads it), so delete_style()
// is safe on it; the border_<id> style shares its font and is NEVER
// deleted. When no style-affecting prop is set any more, the w style
// is deleted and the widget goes back to its border style (or the
// active style).
void rebuild_widget_style(XFrameCanvasCore* c,
                          XFrameCanvasCore::Placed* p) {
    Srgb fill{}, text{}, line{};
    bool has_fill = parse_hex_color(prop_str(p, "background", ""), fill);
    bool has_text = parse_hex_color(prop_str(p, "foreground", ""), text);
    bool has_line = parse_hex_color(prop_str(p, "border-color", ""), line);
    bool has_bw = p->props.count("border-width") != 0;
    bool has_br = p->props.count("border-radius") != 0;
    int bw = has_bw ? prop_int(p, "border-width", 0) : p->border_width;
    int br = has_br ? prop_int(p, "border-radius", 0) : p->border_radius;
    bool has_bw_val = has_bw || p->border_width > 0;
    bool has_br_val = has_br || p->border_radius > 0;
    std::string fam = prop_str(p, "font-name", "");
    int fsize = prop_int(p, "font-size", 13);
    bool bold = prop_bool(p, "font-bold", false);
    bool italic = prop_bool(p, "font-italic", false);
    bool font_custom = !fam.empty() || p->props.count("font-size") != 0 ||
                       bold || italic;
    bool any = has_fill || has_text || has_line || has_bw_val ||
               has_br_val || font_custom;
    std::string wname = "w" + std::to_string(p->id) + "_style";
    if (!any) {
        if (!p->style_name.empty()) {
            c->styles->delete_style(p->style_name);
            p->style_name.clear();
            p->wdg->set_style_name(
                p->has_border_style ? "border_" + std::to_string(p->id)
                                    : "");
        }
        return;
    }
    std::string base = p->has_border_style
                           ? "border_" + std::to_string(p->id)
                           : "";
    std::string xlfd = font_xlfd_for(c->dpy, fam, fsize, bold, italic);
    if (!p->style_name.empty()) c->styles->delete_style(p->style_name);
    std::string made = c->styles->add_widget_style(
        base, wname, fill, has_fill, text, has_text, line, has_line,
        br, has_br_val, bw, has_bw_val, xlfd);
    if (made.empty()) {
        // No font loaded: keep the previous style (or none).
        p->style_name.clear();
        return;
    }
    p->style_name = made;
    p->wdg->set_style_name(made);
}

// Resize the widget to fit its caption/text (Phase 1, Flag 11).
// Text-bearing widgets only; get_text() returns "" for the rest.
// Measures the longest line with the widget's resolved style font.
void apply_autosize(XFrameCanvasCore* c, XFrameCanvasCore::Placed* p) {
    std::string text = p->wdg->get_text();
    if (text.empty()) return;
    SStyle st = c->styles->resolve(p->style_name);
    XFontStruct* f = st.font_ ? st.font_ : c->font;
    if (!f) return;
    size_t best_start = 0, best_len = 0, cur_start = 0;
    int lines = 1;
    for (size_t i = 0; i <= text.size(); ++i) {
        if (i == text.size() || text[i] == '\n') {
            size_t len = i - cur_start;
            if (len > best_len) {
                best_len = len;
                best_start = cur_start;
            }
            if (i != text.size()) {
                lines++;
                cur_start = i + 1;
            }
        }
    }
    int w = XTextWidth(f, text.c_str() + best_start, (int)best_len) + 16;
    int h = (f->ascent + f->descent) * lines + 8;
    clamp_to_constraints(p, w, h);
    if (w < 24) w = 24;
    if (h < 16) h = 16;
    if (w != p->w || h != p->h) {
        p->w = w;
        p->h = h;
        p->wdg->set_bounds(p->x, p->y, w, h);
        write_state(c);
    }
}

void maybe_autosize(XFrameCanvasCore* c, XFrameCanvasCore::Placed* p) {
    if (prop_bool(p, "autosize", false)) apply_autosize(c, p);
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
    bool had_border = c->border_width > 0 || !c->border_color.empty() ||
                      c->border_radius > 0;
    if (had_border) {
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
                         std::move(wdg), {}, {}, "", had_border});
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
    clamp_to_constraints(p, w, h);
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

// Full Inspector live-apply (Phase 1, section 3.2). The prop is
// always stored; it is also applied live when the widget has a
// matching setter. Returns false only when there is no such widget,
// or the named setter does not exist on this widget (the prop is
// still stored and the generator still emits it).
// Phase 2: recompute a Scale/TrackBar's tick marks from the model
// (tick-marks mode, frequency, minimum, maximum) and push them
// through set_marks.
static void refresh_scale_marks(XFrameCanvasCore::Placed* p) {
    int mode = prop_int(p, "tick-marks", 0);
    int freq = prop_int(p, "frequency", 10);
    double mn = prop_double(p, "minimum", 0.0);
    double mx = prop_double(p, "maximum", 100.0);
    std::vector<double> marks;
    if (mode != 0 && freq > 0 && mx > mn) {
        for (double v = mn; v <= mx; v += freq) marks.push_back(v);
        if (marks.empty() || marks.back() != mx) marks.push_back(mx);
    }
    p->wdg->set_marks(marks);
}

bool xframe_core_apply_prop(XFrameCanvasCore* c, int id,
                            const std::string& name,
                            const std::string& value) {
    if (!c) return false;
    XFrameCanvasCore::Placed* p = find_placed(c, id);
    if (!p) return false;
    p->props[name] = value;
    if (name == "text" || name == "label" || name == "caption") {
        bool ok = p->wdg->set_text(value);
        if (ok) maybe_autosize(c, p);
        return ok;
    }
    if (name == "enabled") return p->wdg->set_enabled(value == "true");
    if (name == "visible") return p->wdg->set_visible(value == "true");
    // Style-affecting props: rebuild the per-widget style. The border
    // props also keep the Placed border fields in sync (snapshot and
    // place-file round-trip read them).
    if (name == "background" || name == "foreground" ||
        name == "border-width" || name == "border-color" ||
        name == "border-radius" || name == "font-name" ||
        name == "font-size" || name == "font-bold" ||
        name == "font-italic") {
        if (name == "border-width") p->border_width = prop_int(p, name, 0);
        if (name == "border-color") p->border_color = value;
        if (name == "border-radius") p->border_radius = prop_int(p, name, 0);
        rebuild_widget_style(c, p);
        if (name == "background") {
            // Entry / TextView / Memo draw their body from their own
            // fill_color_, not the style fill: drive those directly.
            // (Label's fill_color_ is its selection highlight, not
            // its background, so it is deliberately not in this list.)
            Srgb f;
            if (parse_hex_color(value, f)) {
                const std::string& cls = lg::kWidgetNames[p->type];
                if (cls == "GtkEntry" || cls == "GtkTextView" ||
                    cls == "TMemo" || cls == "GtkPasswordEntry" ||
                    cls == "GtkSearchEntry")
                    p->wdg->set_fill_color(f);
                // Phase 4: Stock/Inst widgets draw their body from
                // bg_color_, not the style fill.
                if (cls.rfind("Stock", 0) == 0 || cls.rfind("Inst", 0) == 0)
                    p->wdg->set_named_color("bg-color", f);
            }
        }
        if (name == "font-name" || name == "font-size" ||
            name == "font-bold" || name == "font-italic")
            maybe_autosize(c, p);
        return true;
    }
    // Underline / strikeout have no X core-font rendering: stored
    // only, emitted by the generator as a comment (see props.h).
    if (name == "font-underline" || name == "font-strikeout")
        return true;
    // --- type-specific setters (via the C2 IWidget virtuals) ---
    // --- Phase 4 Stock/Instrumentation (proposal 2.22, Flag 12) ---
    // For Stock*/Inst* classes the Inspector props are the per-widget
    // tables in props.h; they live-apply through the named dispatch in
    // registry.h (one virtual per arg type, the Holder forwards to the
    // widget's real setter). This block runs first so the generic GTK
    // branches below (grid-color, color, fill-color, position, value)
    // keep their behaviour for every other class. When the named
    // dispatch has no setter for the prop, fall through to those
    // branches (autosize, min/max constraints, ...).
    {
        const std::string& cls = lg::kWidgetNames[p->type];
        if (cls.rfind("Stock", 0) == 0 || cls.rfind("Inst", 0) == 0) {
            // Pairs: one setter takes two values, so the two props are
            // applied together from the model (never a half-applied pair).
            if (name == "minimum" || name == "maximum") {
                double mn = prop_double(p, "minimum", 0.0);
                double mx = prop_double(p, "maximum", 100.0);
                if (p->wdg->set_range(mn, mx)) return true;
            }
            if (name == "y-min" || name == "y-max") {
                double lo = prop_double(p, "y-min", 0.0);
                double hi = prop_double(p, "y-max", 1.0);
                if (p->wdg->set_y_range(lo, hi)) return true;
            }
            if (name.rfind("anchor-", 0) == 0 && name.size() > 7 &&
                name[7] >= '1' && name[7] <= '3') {
                int n = name[7] - '0';
                std::string bar_key =
                    "anchor-" + std::to_string(n) + "-bar";
                std::string price_key =
                    "anchor-" + std::to_string(n) + "-price";
                int bar = prop_int(p, bar_key, (n - 1) * 10);
                double price = prop_double(p, price_key, 100.0);
                if (p->wdg->set_anchor(n - 1, bar, price)) return true;
            }
            const PropDef* d = find_prop(cls, name);
            if (d) {
                bool handled = false;
                if (d->kind == PropKind::Color) {
                    Srgb col;
                    if (parse_hex_color(value, col))
                        handled = p->wdg->set_named_color(name, col);
                } else if (d->kind == PropKind::Double) {
                    double v = 0;
                    if (parse_double_strict(value, v))
                        handled = p->wdg->set_named_double(name, v);
                } else if (d->kind == PropKind::Int) {
                    int v = 0;
                    if (parse_int_strict(value, v))
                        handled = p->wdg->set_named_int(name, v);
                } else if (d->kind == PropKind::Str) {
                    handled = p->wdg->set_named_string(name, value);
                } else if (d->kind == PropKind::Enum) {
                    // No Enum props in the Phase 4 tables; stored only.
                } else {
                    // Bool. PropKind::Bool cannot be named here: Xlib.h
                    // #defines Bool as int (see xframe_canvas_core.h),
                    // so the Bool case is the else (after Color/Double/
                    // Int/Str/Enum above).
                    handled = p->wdg->set_named_bool(name, value == "true");
                }
                if (handled) return true;
            }
        }
    }
    if (name == "value") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_value(v);
        // Phase 4: Seg displays take a string value (set_value(string));
        // the Phase 4 block above already handled it for Stock/Inst
        // classes, this is the same fallback for any other class.
        p->wdg->set_value_str(value);
        return true;
    }
    if (name == "minimum" || name == "maximum") {
        // set_range(min, max) -- but GtkScrollbar's set_range means
        // (upper, page), so gate by class name.
        const std::string& cls = lg::kWidgetNames[p->type];
        if (cls == "GtkScale" || cls == "GtkSpinButton") {
            double mn = prop_double(p, "minimum", 0.0);
            double mx = prop_double(p, "maximum", 100.0);
            bool ok = p->wdg->set_range(mn, mx);
            if (cls == "GtkScale") refresh_scale_marks(p);
            return ok;
        }
        if (cls == "GtkProgressBar") {
            double v = 0;
            if (parse_double_strict(value, v))
                return name == "minimum" ? p->wdg->set_min(v)
                                         : p->wdg->set_max(v);
            return true;
        }
        return true;
    }
    if (name == "step-increment") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_step(v);
        return true;
    }
    if (name == "page-increment") {
        double v = 0;
        if (parse_double_strict(value, v))
            return p->wdg->set_page_increment(v);
        return true;
    }
    if (name == "page-size") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_page_size(v);
        return true;
    }
    if (name == "lower") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_lower(v);
        return true;
    }
    if (name == "upper") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_upper(v);
        return true;
    }
    if (name == "fraction") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_fraction(v);
        return true;
    }
    if (name == "digits") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_digits(v);
        return true;
    }
    if (name == "active") {
        // Integer index first (ComboBox), else bool (CheckButton).
        int idx = 0;
        if (parse_int_strict(value, idx)) {
            if (p->wdg->set_active_index(idx)) {
                // Keep the model text in sync with the selected item
                // (ComboBox: text is the selected row's text). Only
                // the ComboBox carries a text prop for the selection;
                // other set_active_index widgets (CheckButton etc.)
                // must not gain a spurious one.
                const std::string& cls = lg::kWidgetNames[p->type];
                if (cls == "GtkComboBoxText")
                    p->props["text"] = p->wdg->get_text();
                return true;
            }
            return p->wdg->set_active(idx != 0);
        }
        return p->wdg->set_active(value == "true");
    }
    if (name == "items") return p->wdg->set_items(value);
    if (name == "password") return p->wdg->set_password(value == "true");
    if (name == "show-password")
        return p->wdg->set_show_password(value == "true");
    if (name == "direction") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_direction(v);
        return true;
    }
    if (name == "cursor-visible")
        return p->wdg->set_cursor_visible(value == "true");
    if (name == "selection-mode")
        return p->wdg->set_multi_select(value == "3");
    if (name == "orientation") {
        // GtkPaned takes an int orientation (its own setter); the rest
        // take the vertical flag.
        int v = 0;
        if (parse_int_strict(value, v)) {
            const std::string& cls = lg::kWidgetNames[p->type];
            if (cls == "GtkPaned") return p->wdg->set_orientation(v);
            return p->wdg->set_orientation_vertical(v != 0);
        }
        return true;
    }
    if (name == "draw-value")
        return p->wdg->set_draw_value(value == "true");
    if (name == "editable") return p->wdg->set_editable(value == "true");
    if (name == "max-length") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_max_length(v);
        return true;
    }
    if (name == "placeholder-text")
        return p->wdg->set_placeholder_text(value);
    if (name == "wrap") return p->wdg->set_wrap(value == "true");
    if (name == "wrap-mode") return p->wdg->set_wrap_mode(value != "0");
    if (name == "xalign") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_xalign(v);
        return true;
    }
    if (name == "selectable")
        return p->wdg->set_selectable(value == "true");
    if (name == "inconsistent")
        return p->wdg->set_inconsistent(value == "true");
    if (name == "show-heading")
        return p->wdg->set_show_heading(value == "true");
    if (name == "show-day-names")
        return p->wdg->set_show_day_names(value == "true");
    if (name == "color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "autosize") {
        if (value == "true") apply_autosize(c, p);
        return true;
    }
    if (name == "min-width" || name == "min-height" ||
        name == "max-width" || name == "max-height") {
        int w = p->w, h = p->h;
        clamp_to_constraints(p, w, h);
        if (w != p->w || h != p->h) {
            p->w = w;
            p->h = h;
            p->wdg->set_bounds(p->x, p->y, w, h);
        }
        return true;
    }
    // --- Phase 2 per-widget custom properties (proposal §2.1–§2.10) ---
    if (name == "default") return p->wdg->set_default(value == "true");
    if (name == "cancel") return p->wdg->set_cancel(value == "true");
    if (name == "kind") {
        int v = 0;
        if (parse_int_strict(value, v)) {
            bool ok = p->wdg->set_kind(v);
            // Kind sets the caption (and modal result): keep the model
            // in sync so the Inspector and snapshot show the real text.
            p->props["label"] = p->wdg->get_text();
            static const int kKindResults[] = {0, 1, 2, 6, 7, 8, 9, 4, 5, 3};
            if (v >= 1 && v <= 9)
                p->props["modal-result"] = std::to_string(kKindResults[v]);
            return ok;
        }
        return true;
    }
    if (name == "modal-result") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_modal_result(v);
        return true;
    }
    if (name == "layout") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_layout(v);
        return true;
    }
    if (name == "glyph") return true;  // model-only: no glyph rendering
    if (name == "yalign") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_yalign(v);
        return true;
    }
    if (name == "transparent")
        return p->wdg->set_transparent(value == "true");
    if (name == "show-accel-char")
        return p->wdg->set_show_accel_char(value == "true");
    if (name == "focus-control") return p->wdg->set_focus_control(value);
    if (name == "alignment") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_alignment(v);
        return true;
    }
    if (name == "char-case") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_char_case(v);
        return true;
    }
    if (name == "numbers-only")
        return p->wdg->set_numbers_only(value == "true");
    if (name == "hide-selection")
        return p->wdg->set_hide_selection(value == "true");
    if (name == "auto-select") return p->wdg->set_auto_select(value == "true");
    if (name == "allow-grayed")
        return p->wdg->set_allow_grayed(value == "true");
    if (name == "value-checked") return p->wdg->set_value_checked(value);
    if (name == "value-unchecked") return p->wdg->set_value_unchecked(value);
    if (name == "group") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_group_id(v);
        return true;
    }
    if (name == "style") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_style(v);
        return true;
    }
    if (name == "drop-down-count") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_drop_down_count(v);
        return true;
    }
    if (name == "drop-down-width") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_drop_down_width(v);
        return true;
    }
    if (name == "sorted") return p->wdg->set_sorted(value == "true");
    if (name == "read-only") return p->wdg->set_read_only(value == "true");
    if (name == "auto-complete")
        return p->wdg->set_auto_complete(value == "true");
    if (name == "item-index") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_selected_row(v);
        return true;
    }
    if (name == "item-height") {
        int v = 0;
        if (parse_int_strict(value, v) && v > 0)
            return p->wdg->set_row_height(v);
        return true;
    }
    if (name == "columns") {
        // StringGrid / Spreadsheet resize the grid; ListView has no
        // columns API, so its columns prop stays model-only.
        const std::string& cls = lg::kWidgetNames[p->type];
        if (cls == "TStringGrid" || cls == "XSpreadsheet") {
            int r = prop_int(p, "rows", 5);
            int cc = prop_int(p, "columns", 4);
            return p->wdg->set_size(cc, r);
        }
        return true;
    }
    if (name == "rows") {
        int r = prop_int(p, "rows", 5);
        int cc = prop_int(p, "columns", 4);
        return p->wdg->set_size(cc, r);
    }
    if (name == "integral-height") {
        // Snap the widget height to a whole number of rows.
        int ih = prop_int(p, "item-height", 0);
        const std::string& cls = lg::kWidgetNames[p->type];
        int rh = ih > 0 ? ih : (cls == "TCheckListBox" ? 18 : 24);
        if (value == "true") {
            int rows = std::max(1, (p->h - 4) / rh);
            p->h = rows * rh + 4;
            p->wdg->set_bounds(p->x, p->y, p->w, p->h);
        }
        return true;
    }
    if (name == "large-change") {
        double v = 0;
        if (parse_double_strict(value, v))
            return p->wdg->set_page_increment(v);
        return true;
    }
    if (name == "page-step") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_page_step(v);
        return true;
    }
    if (name == "tick-marks" || name == "frequency") {
        refresh_scale_marks(p);
        return true;
    }
    if (name == "show-sel-range")
        return p->wdg->set_show_sel_range(value == "true");
    if (name == "sel-start") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_sel_start(v);
        return true;
    }
    if (name == "sel-end") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_sel_end(v);
        return true;
    }
    if (name == "scroll-bars") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_scroll_bars(v);
        return true;
    }
    if (name == "want-tabs") return p->wdg->set_want_tabs(value == "true");
    if (name == "want-returns")
        return p->wdg->set_want_returns(value == "true");
    if (name == "checked-items") return p->wdg->set_checked_items(value);
    // --- Phase 3 per-widget custom properties (proposal §2.11–§2.22) ---
    if (name == "label-xalign") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_xalign(v);
        return true;
    }
    if (name == "inset") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_inset(v);
        return true;
    }
    if (name == "top-inset") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_top_inset(v);
        return true;
    }
    if (name == "stretch") return p->wdg->set_stretch(value == "true");
    if (name == "proportional")
        return p->wdg->set_proportional(value == "true");
    if (name == "center") return p->wdg->set_center(value == "true");
    if (name == "pixel-size") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_pixel_size(v);
        return true;
    }
    if (name == "file") return p->wdg->set_filename(value);
    if (name == "position") {
        // Splitter takes an int position; ProgressBar a double.
        const std::string& cls = lg::kWidgetNames[p->type];
        if (cls == "GtkPaned") {
            int v = 0;
            if (parse_int_strict(value, v)) return p->wdg->set_position(v);
            return true;
        }
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_position(v);
        return true;
    }
    if (name == "show-text") return p->wdg->set_show_text(value == "true");
    if (name == "pulsing") return p->wdg->set_pulsing(value == "true");
    if (name == "inverted") return p->wdg->set_inverted(value == "true");
    if (name == "step") {
        double v = 0;
        if (parse_double_strict(value, v)) return p->wdg->set_step(v);
        return true;
    }
    if (name == "bar-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_bar_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "trough-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_trough_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "show-week-numbers")
        return p->wdg->set_show_week_numbers(value == "true");
    if (name == "date") {
        int y = 0, m = 0, d = 0;
        if (std::sscanf(value.c_str(), "%d-%d-%d", &y, &m, &d) == 3)
            return p->wdg->set_date(y, m, d);
        return true;
    }
    if (name == "grid-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_grid_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "selected-fill-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_selected_fill_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "selected-text-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_selected_text_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "today-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_today_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "dim-text-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_dim_text_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "weekends-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_weekends_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "disabled-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_disabled_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "default-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_default_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "none-color") {
        Srgb col;
        if (parse_hex_color(value, col))
            return p->wdg->set_none_color_rgb(col.r, col.g, col.b);
        return true;
    }
    if (name == "view-style") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_view_style(v);
        return true;
    }
    if (name == "grid-lines")
        return p->wdg->set_grid_lines(value == "true");
    if (name == "row-select")
        return p->wdg->set_row_select(value == "true");
    if (name == "multi-select")
        return p->wdg->set_multi_select(value == "true");
    if (name == "sort-type") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_sort_type(v);
        return true;
    }
    if (name == "header-height") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_header_height(v);
        return true;
    }
    if (name == "headers-visible")
        return p->wdg->set_headers_visible(value == "true");
    if (name == "indent") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_indent(v);
        return true;
    }
    if (name == "show-buttons")
        return p->wdg->set_show_buttons(value == "true");
    if (name == "show-lines")
        return p->wdg->set_show_lines(value == "true");
    if (name == "show-root")
        return p->wdg->set_show_root(value == "true");
    if (name == "tab-height") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_tab_height(v);
        return true;
    }
    if (name == "tab-position") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_tab_position(v);
        return true;
    }
    if (name == "tab-width") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_tab_width(v);
        return true;
    }
    if (name == "pages") return p->wdg->set_items(value);
    if (name == "page") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_current_page(v);
        return true;
    }
    if (name == "group-index") {
        // Stored on the widget; the group behaviour itself is
        // model-only (no cross-widget coordination yet).
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_group_index(v);
        return true;
    }
    if (name == "allow-all-up")
        return p->wdg->set_allow_all_up(value == "true");
    if (name == "flat") return p->wdg->set_flat(value == "true");
    if (name == "min-size") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_min_size(v);
        return true;
    }
    if (name == "resize-style") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_resize_style(v);
        return true;
    }
    if (name == "auto-snap")
        return p->wdg->set_auto_snap(value == "true");
    if (name == "panels") return p->wdg->set_items(value);
    if (name == "size-grip")
        return p->wdg->set_size_grip(value == "true");
    if (name == "show-captions")
        return p->wdg->set_show_captions(value == "true");
    if (name == "button-width") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_button_width(v);
        return true;
    }
    if (name == "button-height") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_button_height(v);
        return true;
    }
    if (name == "menus") return p->wdg->set_items(value);
    if (name == "shape") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_shape(v);
        return true;
    }
    if (name == "fill-color") {
        Srgb col;
        if (parse_hex_color(value, col)) return p->wdg->set_fill_color(col);
        return true;
    }
    if (name == "pen-color") {
        Srgb col;
        if (parse_hex_color(value, col)) return p->wdg->set_pen_color(col);
        return true;
    }
    if (name == "pen-width") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_pen_width(v);
        return true;
    }
    if (name == "fixed-cols") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_frozen_cols(v);
        return true;
    }
    if (name == "fixed-rows") {
        int v = 0;
        if (parse_int_strict(value, v)) return p->wdg->set_frozen_rows(v);
        return true;
    }
    if (name == "default-col-width") {
        int v = 0;
        if (parse_int_strict(value, v))
            return p->wdg->set_default_col_width(v);
        return true;
    }
    if (name == "default-row-height") {
        int v = 0;
        if (parse_int_strict(value, v) && v > 0)
            return p->wdg->set_row_height(v);
        return true;
    }
    if (name == "grid-line-width") {
        int v = 0;
        if (parse_int_strict(value, v))
            return p->wdg->set_grid_line_width(v);
        return true;
    }
    if (name == "editor-enabled")
        return p->wdg->set_editable(value == "true");
    // Model-only (stored + emitted by the generator; no live setter):
    // anchor-top/left/right/bottom, align, tab-order, tab-stop,
    // cursor, tag, margin-*, show-hint, hint/tooltip-text.
    return true;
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
        if (id >= 0) {
            // Single-placement: placing one widget disarms placement
            // mode (the palette type is cleared), so the next click
            // does not place another fresh widget. Select a widget in
            // the palette again to place another.
            c->sel_type = -1;
            c->sel_name.clear();
            xframe_core_redraw(c);
        }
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
        // Escape also cancels an armed placement (same as clicking
        // the selected palette entry again).
        c->sel_type = -1;
        c->sel_name.clear();
        write_state(c);
        xframe_core_redraw(c);
    }
    // No s/q: the embedded canvas never saves or quits the designer.
}
