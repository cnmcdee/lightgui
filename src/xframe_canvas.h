// xframe_canvas.h — the GTK side of the unified XFrame-native canvas.
//
// The canvas is a GtkDrawingArea placed in the designer canvas area (a
// GtkFixed child at 0,0, sized to the canvas). The pure-X11 core
// (xframe_canvas_core.h/.cpp) draws the placed XFrame widgets on the
// DrawingArea X window with raw Xlib, and the DrawingArea GTK signals
// (draw, button-press/release, motion, key-press) drive the core.
// The DrawingArea is double-buffered FALSE so GTK never paints over
// the core Xlib drawing with a Cairo copy.
//
// Why a DrawingArea and NOT a GtkSocket + raw X child window: the
// socket design was built first (Nov 29 2026) and worked for
// rendering and interaction, but it killed the app: closing any other
// toplevel (e.g. the code window, via xdotool windowclose) made the
// whole designer exit with an untrapped XInputExtension BadWindow
// error (GDK X error handler calls _exit(1)). The parent binary
// without the canvas survived the same close, and a socket with NO
// child window also survived, so the raw X child window was the
// trigger. Removing the foreign GdkWindow did not help (and broke
// event delivery: GDK drops events for a window it has no GdkWindow
// for), and neither did setting the event mask with raw XSelectInput
// instead of gdk_window_set_events, nor forwarding every canvas event
// to gtk_main_do_event. The DrawingArea keeps the canvas a normal
// GDK-managed window, so none of that machinery is involved at all.
// (Prototype /tmp/proto_da.c verified Nov 29 2026: Xlib drawing on a
// double-buffered-FALSE DrawingArea persists, and button/motion/key
// events arrive via normal GTK signals.)
//
// The canvas shares the GDK Display (gdk_x11_display_get_xdisplay),
// never a second Display connection. Rendering and interaction live
// in the pure-X11 core; this file owns the DrawingArea and the signal
// wiring.
#pragma once

#include <gtk/gtk.h>

#include <string>
#include <vector>

#include "xframe_canvas_core.h"

// Create the GtkDrawingArea that hosts the canvas. The caller puts it
// in the designer canvas area (gtk_fixed_put on g_canvas at 0,0) and
// sizes it with xframe_canvas_resize(). The core is created when the
// area realises (its X window then exists).
GtkWidget* xframe_canvas_new_widget();

// True once the area is realised and the core can place widgets.
bool xframe_canvas_ready();

// Palette -> canvas, in-process: the widget type to place on the next
// canvas click (-1 = none). Replaces the old selection-file write.
// name is the registry name (e.g. "GtkButton") for status reporting.
void xframe_canvas_set_selected_type(int index, const char* name);
int xframe_canvas_selected_type();
const char* xframe_canvas_selected_name();

// Border for widgets placed from here (Inspector XFrame border).
// color_hex is "#rrggbb" ("" = none).
void xframe_canvas_set_border(int width, const std::string& color_hex,
                              int radius);

// Resize the canvas area (and the core) to the project window size.
void xframe_canvas_resize(int w, int h);
int xframe_canvas_width();
int xframe_canvas_height();

// Direct placement / manipulation (self-test, later save/codegen).
int xframe_canvas_place(int type, int x, int y, int w, int h);
bool xframe_canvas_move(int id, int x, int y);
bool xframe_canvas_resize_widget(int id, int w, int h);
bool xframe_canvas_delete(int id);
bool xframe_canvas_select(int id);
int xframe_canvas_selected_id();
// Inspector live-apply (Fix 6): store name=value on the placed widget
// and apply it live when it has a matching setter. False when there is
// no such widget.
bool xframe_canvas_apply_prop(int id, const std::string& name,
                              const std::string& value);
bool xframe_canvas_set_signal(int id, const std::string& signal, bool on);
bool xframe_canvas_show_handles(int id);
int xframe_canvas_count();
std::vector<XFramePlacedInfo> xframe_canvas_placed();
void xframe_canvas_redraw();

// The state file the canvas rewrites after every mutation.
std::string xframe_canvas_state_path();

// Called when the user clicks empty canvas space with no placement
// pending, so the designer can clear its GTK selection.
void xframe_canvas_set_empty_click_callback(void (*cb)(void*), void* data);
// Called with the newly selected widget id, or -1 when deselected
// (Fix 6: the Inspector tracks canvas selection).
void xframe_canvas_set_selection_callback(void (*cb)(int id, void*),
                                          void* data);
// Called on canvas pointer motion (Fix 6: the Inspector geometry spins
// follow drags).
void xframe_canvas_set_motion_callback(void (*cb)(void*), void* data);
// Called with the id of a widget just placed by a canvas click, so the
// designer can refresh the code view (Lazarus-style sync).
void xframe_canvas_set_placed_callback(void (*cb)(int id, void*),
                                       void* data);
