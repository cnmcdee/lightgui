// xframe_canvas.cpp — the GTK side of the unified XFrame-native canvas.
//
// The canvas is a GtkDrawingArea (double-buffered FALSE) in the
// designer canvas area. The pure-X11 core draws the placed XFrame
// widgets on the DrawingArea X window with raw Xlib; the DrawingArea
// GTK signals drive the core. See xframe_canvas.h for why this is a
// DrawingArea and not a GtkSocket + raw X child window (the socket
// design killed the app with an untrapped XInputExtension BadWindow
// error whenever another toplevel was closed).
//
// The canvas shares the GDK Display (gdk_x11_display_get_xdisplay),
// never a second Display connection.

#include "xframe_canvas.h"

#include <gdk/gdkx.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <cstdio>
#include <string>

namespace {

GtkWidget* s_area = nullptr;
XFrameCanvasCore* s_core = nullptr;
Display* s_dpy = nullptr;
Window s_win = 0;
int s_width = 800, s_height = 600;

// Palette selection, mirrored here so it is available before the
// area realises (palette clicks happen after show, but the self-test
// must not depend on realise order).
int s_sel_type = -1;
std::string s_sel_name;
int s_border_width = 0;
std::string s_border_color;
int s_border_radius = 0;

void (*s_empty_click_cb)(void*) = nullptr;
void* s_empty_click_data = nullptr;

void (*s_selection_cb)(int, void*) = nullptr;
void* s_selection_data = nullptr;
void (*s_placed_cb)(int, void*) = nullptr;
void* s_placed_data = nullptr;
int s_last_notified_sel = -1;
void (*s_motion_cb)(void*) = nullptr;
void* s_motion_data = nullptr;

// Sync the palette-selection mirror from the core (the core clears
// the pending type when a widget is placed or Escape is pressed).
void sync_sel_type_from_core() {
    if (!s_core) return;
    int t = xframe_core_selected_type(s_core);
    if (t == s_sel_type) return;
    s_sel_type = t;
    if (t < 0) s_sel_name.clear();
}

// Fix 6: tell the designer when the canvas selection changed (and only
// then) so the Inspector can follow it.
void maybe_notify_selection() {
    if (!s_core || !s_selection_cb) return;
    int id = xframe_core_selected_id(s_core);
    if (id == s_last_notified_sel) return;
    s_last_notified_sel = id;
    s_selection_cb(id, s_selection_data);
}

void on_area_realize(GtkWidget* area, gpointer) {
    if (s_core) return;  // realise fires once; never rebuild the core
    GdkDisplay* gd = gdk_display_get_default();
    s_dpy = gdk_x11_display_get_xdisplay(gd);
    if (!s_dpy) {
        std::fprintf(stderr, "xframe_canvas: no X display from GDK\n");
        return;
    }
    GdkWindow* gw = gtk_widget_get_window(area);
    if (!gw) {
        std::fprintf(stderr, "xframe_canvas: area has no GdkWindow\n");
        return;
    }
    s_win = gdk_x11_window_get_xid(gw);
    if (!s_win) {
        std::fprintf(stderr, "xframe_canvas: area has no XID\n");
        return;
    }
    int screen = DefaultScreen(s_dpy);
    GtkAllocation alloc;
    gtk_widget_get_allocation(area, &alloc);
    int w = alloc.width > 0 ? alloc.width : s_width;
    int h = alloc.height > 0 ? alloc.height : s_height;
    s_core = xframe_core_create(s_dpy, screen, s_win, w, h);
    if (!s_core) {
        std::fprintf(stderr, "xframe_canvas: core creation failed\n");
        return;
    }
    s_width = w;
    s_height = h;
    // Push the palette selection / border picked before realise.
    xframe_core_set_selected_type(s_core, s_sel_type);
    xframe_core_set_border(s_core, s_border_width, s_border_color,
                           s_border_radius);
}

// The core draws with raw Xlib; with double-buffering off GTK does
// not paint over it. Return TRUE so GTK does no painting of its own.
gboolean on_area_draw(GtkWidget*, cairo_t*, gpointer) {
    if (s_core) xframe_core_redraw(s_core);
    return TRUE;
}

void on_area_size_allocate(GtkWidget*, GtkAllocation* alloc, gpointer) {
    if (!s_core || !alloc) return;
    if (alloc->width != s_width || alloc->height != s_height) {
        s_width = alloc->width;
        s_height = alloc->height;
        xframe_core_resize(s_core, s_width, s_height);
        xframe_core_redraw(s_core);
    }
}

gboolean on_area_button_press(GtkWidget* area, GdkEventButton* ev,
                              gpointer) {
    if (!s_core) return FALSE;
    // Take keyboard focus so Delete/Escape reach the canvas (same as
    // the standalone layout window).
    gtk_widget_grab_focus(area);
    int before = xframe_core_count(s_core);
    int rc = xframe_core_button_press(s_core, (int)ev->x, (int)ev->y,
                                      ev->button);
    maybe_notify_selection();
    // A placement happened: tell the designer (code-view sync) and
    // drop the armed palette type (single-placement).
    if (xframe_core_count(s_core) > before) {
        if (s_placed_cb)
            s_placed_cb(xframe_core_selected_id(s_core), s_placed_data);
    }
    sync_sel_type_from_core();
    if (rc == 1 && s_empty_click_cb)
        s_empty_click_cb(s_empty_click_data);
    return TRUE;  // do not let the GtkFixed also see the click
}

gboolean on_area_button_release(GtkWidget*, GdkEventButton* ev, gpointer) {
    if (s_core)
        xframe_core_button_release(s_core, (int)ev->x, (int)ev->y,
                                   ev->button);
    return TRUE;
}

gboolean on_area_motion(GtkWidget*, GdkEventMotion* ev, gpointer) {
    if (s_core) xframe_core_motion(s_core, (int)ev->x, (int)ev->y);
    if (s_motion_cb) s_motion_cb(s_motion_data);
    return TRUE;
}

gboolean on_area_key_press(GtkWidget*, GdkEventKey* ev, gpointer) {
    // The core handles Delete/BackSpace/Escape only; every other key
    // (Ctrl+E, Ctrl+S, ...) must propagate to the main window.
    if (ev->keyval == GDK_KEY_Delete || ev->keyval == GDK_KEY_BackSpace ||
        ev->keyval == GDK_KEY_Escape) {
        if (s_core) {
            xframe_core_key(s_core, (KeySym)ev->keyval);
            maybe_notify_selection();
            sync_sel_type_from_core();
        }
        return TRUE;
    }
    return FALSE;
}

gboolean on_area_key_release(GtkWidget*, GdkEventKey*, gpointer) {
    return FALSE;  // nothing canvas-side to do; let it propagate
}

}  // namespace

GtkWidget* xframe_canvas_new_widget() {
    if (s_area) return s_area;
    s_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(s_area, s_width, s_height);
    // Raw Xlib drawing on the area window: GTK must not paint a Cairo
    // copy over it (gtk_widget_set_double_buffered is deprecated in
    // GTK 3.10+ but still the supported way to ask for this).
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    gtk_widget_set_double_buffered(s_area, FALSE);
    G_GNUC_END_IGNORE_DEPRECATIONS
    gtk_widget_set_can_focus(s_area, TRUE);
    gtk_widget_add_events(s_area, (GdkEventMask)(GDK_EXPOSURE_MASK |
                                                 GDK_BUTTON_PRESS_MASK |
                                                 GDK_BUTTON_RELEASE_MASK |
                                                 GDK_POINTER_MOTION_MASK |
                                                 GDK_KEY_PRESS_MASK |
                                                 GDK_KEY_RELEASE_MASK |
                                                 GDK_STRUCTURE_MASK |
                                                 GDK_ENTER_NOTIFY_MASK |
                                                 GDK_LEAVE_NOTIFY_MASK |
                                                 GDK_FOCUS_CHANGE_MASK));
    g_signal_connect(s_area, "realize", G_CALLBACK(on_area_realize),
                     nullptr);
    g_signal_connect(s_area, "draw", G_CALLBACK(on_area_draw), nullptr);
    g_signal_connect(s_area, "size-allocate",
                     G_CALLBACK(on_area_size_allocate), nullptr);
    g_signal_connect(s_area, "button-press-event",
                     G_CALLBACK(on_area_button_press), nullptr);
    g_signal_connect(s_area, "button-release-event",
                     G_CALLBACK(on_area_button_release), nullptr);
    g_signal_connect(s_area, "motion-notify-event",
                     G_CALLBACK(on_area_motion), nullptr);
    g_signal_connect(s_area, "key-press-event",
                     G_CALLBACK(on_area_key_press), nullptr);
    g_signal_connect(s_area, "key-release-event",
                     G_CALLBACK(on_area_key_release), nullptr);
    return s_area;
}

bool xframe_canvas_ready() { return s_core != nullptr; }

void xframe_canvas_set_selected_type(int index, const char* name) {
    s_sel_type = index;
    s_sel_name = name ? name : "";
    if (s_core) xframe_core_set_selected_type(s_core, index);
}

int xframe_canvas_selected_type() { return s_sel_type; }

const char* xframe_canvas_selected_name() { return s_sel_name.c_str(); }

void xframe_canvas_set_border(int width, const std::string& color_hex,
                              int radius) {
    s_border_width = width;
    s_border_color = color_hex;
    s_border_radius = radius;
    if (s_core)
        xframe_core_set_border(s_core, width, color_hex, radius);
}

void xframe_canvas_resize(int w, int h) {
    if (w > 0) s_width = w;
    if (h > 0) s_height = h;
    if (s_area) gtk_widget_set_size_request(s_area, s_width, s_height);
    // Apply it directly too so the core size is right even before
    // the size-allocate event arrives.
    if (s_core) xframe_core_resize(s_core, s_width, s_height);
}

int xframe_canvas_width() { return s_width; }
int xframe_canvas_height() { return s_height; }

int xframe_canvas_place(int type, int x, int y, int w, int h) {
    if (!s_core) return -1;
    int id = xframe_core_place(s_core, type, x, y, w, h);
    if (id >= 0) {
        xframe_core_redraw(s_core);
        maybe_notify_selection();
    }
    return id;
}

bool xframe_canvas_move(int id, int x, int y) {
    if (!s_core) return false;
    if (!xframe_core_move(s_core, id, x, y)) return false;
    xframe_core_redraw(s_core);
    return true;
}

bool xframe_canvas_resize_widget(int id, int w, int h) {
    if (!s_core) return false;
    if (!xframe_core_resize_widget(s_core, id, w, h)) return false;
    xframe_core_redraw(s_core);
    return true;
}

bool xframe_canvas_delete(int id) {
    if (!s_core) return false;
    if (!xframe_core_delete(s_core, id)) return false;
    xframe_core_redraw(s_core);
    maybe_notify_selection();
    return true;
}

bool xframe_canvas_select(int id) {
    if (!s_core) return false;
    if (!xframe_core_select(s_core, id)) return false;
    xframe_core_redraw(s_core);
    maybe_notify_selection();
    return true;
}

bool xframe_canvas_show_handles(int id) {
    if (!s_core) return false;
    if (!xframe_core_show_handles(s_core, id)) return false;
    xframe_core_redraw(s_core);
    return true;
}

int xframe_canvas_count() {
    if (!s_core) return 0;
    return xframe_core_count(s_core);
}

std::vector<XFramePlacedInfo> xframe_canvas_placed() {
    if (!s_core) return {};
    return xframe_core_placed(s_core);
}

void xframe_canvas_redraw() {
    if (s_core) xframe_core_redraw(s_core);
}

std::string xframe_canvas_state_path() { return xframe_core_state_path(); }

void xframe_canvas_set_empty_click_callback(void (*cb)(void*),
                                            void* data) {
    s_empty_click_cb = cb;
    s_empty_click_data = data;
}

int xframe_canvas_selected_id() {
    if (!s_core) return -1;
    return xframe_core_selected_id(s_core);
}

bool xframe_canvas_apply_prop(int id, const std::string& name,
                              const std::string& value) {
    if (!s_core) return false;
    bool ok = xframe_core_apply_prop(s_core, id, name, value);
    // The value is stored even when the widget has no live setter;
    // redraw so an applied change shows immediately.
    xframe_core_redraw(s_core);
    return ok;
}

bool xframe_canvas_set_signal(int id, const std::string& signal, bool on) {
    if (!s_core) return false;
    return xframe_core_set_signal(s_core, id, signal, on);
}

void xframe_canvas_set_selection_callback(void (*cb)(int id, void*),
                                          void* data) {
    s_selection_cb = cb;
    s_selection_data = data;
}

void xframe_canvas_set_motion_callback(void (*cb)(void*), void* data) {
    s_motion_cb = cb;
    s_motion_data = data;
}

void xframe_canvas_set_placed_callback(void (*cb)(int id, void*),
                                       void* data) {
    s_placed_cb = cb;
    s_placed_data = data;
}
