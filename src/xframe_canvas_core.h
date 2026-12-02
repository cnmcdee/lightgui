// xframe_canvas_core.h — the X11 side of the unified XFrame-native canvas.
//
// This file (and xframe_canvas_core.cpp) deliberately include NO GTK
// headers: the XFrame widget classes (widgets/common/registry.h) are
// named GtkButton, GtkLabel, ... in the GLOBAL namespace, which collide
// with GTK own GtkButton/GtkLabel typedefs in any translation unit
// that includes <gtk/gtk.h>. So the widget/render/interaction core lives
// here in a pure-X11 TU, and the GTK side (xframe_canvas.h/.cpp) talks
// to it through this plain API, passing the shared Display and the
// canvas Window created under the GtkSocket.
//
// The interaction logic is ported from widgets/layout/main_layout.cpp
// (which is NOT modified): the same Placed vector, 16px handles with an
// 8px hit pad, dashed selection outline, 450 ms double-click rule with
// an 8px drag threshold, and the same one-line-per-widget state file.
// Differences from the standalone layout: no status bar (the designer
// has its own GTK status bar), no script mode, no s save / q quit
// keys (Delete/BackSpace and Escape only).
#pragma once

#include <map>
#include <string>
#include <vector>

// NOTE: this header deliberately does NOT include <X11/Xlib.h>.
// Xlib.h defines `Bool` as a macro for `int`, which breaks any GTK
// translation unit that includes this header (PropKind::Bool in
// src/main.cpp fails to compile). The X11 types in the API below are
// therefore spelled with their underlying declarations: Display is
// struct _XDisplay, and Window / KeySym are unsigned long. A TU that
// includes <X11/Xlib.h> sees the identical types (Display is a typedef
// for struct _XDisplay, Window and KeySym are typedefs for unsigned
// long), so the definitions in xframe_canvas_core.cpp match.
struct _XDisplay;

// One placed widget, for save/codegen (steps 4-5) and for tests.
struct XFramePlacedInfo {
    int id = -1;
    int type = -1;  // registry index into lg::kWidgetNames
    std::string name;  // e.g. "GtkButton"
    int x = 0, y = 0, w = 0, h = 0;
    int border_width = 0;
    std::string border_color;  // "#rrggbb" or "" for none
    int border_radius = 0;
    // Inspector edits, stored per widget so they survive re-selection
    // and reach codegen via snapshot_project() (Fix 6).
    std::map<std::string, std::string> props;
    std::vector<std::string> signals;  // connected GTK signals
    bool selected = false;
    bool handles_on = false;
};

struct XFrameCanvasCore;

// Create the core for an already-mapped X11 window of size w x h.
// The core creates its own GC, font and SStyle_Manager on that window.
// Returns nullptr only when the display/window are unusable.
XFrameCanvasCore* xframe_core_create(struct _XDisplay* dpy, int screen,
                                     unsigned long win, int w, int h);
void xframe_core_destroy(XFrameCanvasCore* core);

// The canvas size changed (ConfigureNotify from the socket resize).
void xframe_core_resize(XFrameCanvasCore* core, int w, int h);
void xframe_core_redraw(XFrameCanvasCore* core);

// Input, in canvas-window coordinates. button_press returns:
//   0 = consumed (selected / started a drag / placed a widget / handle)
//   1 = empty click: nothing was hit and no widget was placed (the
//       caller should clear the designer GTK selection).
// button is the X button number (only 1 is acted on).
int xframe_core_button_press(XFrameCanvasCore* core, int x, int y,
                             unsigned int button);
void xframe_core_button_release(XFrameCanvasCore* core, int x, int y,
                                unsigned int button);
void xframe_core_motion(XFrameCanvasCore* core, int x, int y);
// KeySym as unsigned long (XK_Delete / XK_BackSpace / XK_Escape are
// acted on).
void xframe_core_key(XFrameCanvasCore* core, unsigned long key);

// Palette -> canvas, in-process: the widget type to place on the next
// click on empty canvas space (-1 = none). Single-placement: placing
// one widget clears the type, and Escape clears it too, so placement
// mode never sticks.
void xframe_core_set_selected_type(XFrameCanvasCore* core, int index);
int xframe_core_selected_type(XFrameCanvasCore* core);
int xframe_core_selected_id(XFrameCanvasCore* core);
// Inspector live-apply (Fix 6, extended Phase 1): store name=value on
// the placed widget, then apply it live when the widget has a matching
// setter -- text/label/caption, enabled, visible, the full generic set
// (background/foreground/border/font via a per-widget style, plus the
// type-specific setters), autosize and constraints. Names with no live
// setter are stored only (anchors, tab order, cursor, tag, margins,
// hints, font underline/strikeout). False when there is no such widget.
bool xframe_core_apply_prop(XFrameCanvasCore* core, int id,
                            const std::string& name,
                            const std::string& value);
// Connect/disconnect one GTK signal on a placed widget (Fix 6: the
// Inspector Events pane). Stored so snapshot_project() carries it.
bool xframe_core_set_signal(XFrameCanvasCore* core, int id,
                            const std::string& signal, bool on);

// Border for widgets placed from here (Inspector XFrame border).
void xframe_core_set_border(XFrameCanvasCore* core, int width,
                            const std::string& color_hex, int radius);

// Direct placement / manipulation (self-test, later save/codegen).
// place() centres when x/y < 0 and uses the registry default w/h when
// w/h <= 0. Returns the new widget id, or -1.
int xframe_core_place(XFrameCanvasCore* core, int type, int x, int y,
                      int w, int h);
bool xframe_core_move(XFrameCanvasCore* core, int id, int x, int y);
bool xframe_core_resize_widget(XFrameCanvasCore* core, int id, int w, int h);
bool xframe_core_delete(XFrameCanvasCore* core, int id);
bool xframe_core_select(XFrameCanvasCore* core, int id);
bool xframe_core_show_handles(XFrameCanvasCore* core, int id);
int xframe_core_count(XFrameCanvasCore* core);
std::vector<XFramePlacedInfo> xframe_core_placed(XFrameCanvasCore* core);

// The state file the core rewrites after every mutation (same
// one-line-per-widget format as the old layout state file).
// $LIGHTGUI_XFRAME_STATE, else /tmp/lightgui-xframe-canvas-state.txt.
std::string xframe_core_state_path();
