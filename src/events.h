// LightGUI event table — the natural signal(s) for every widget type.
//
// Every palette type is listed here exactly once: either with the signals
// a user can connect (each gets a generated stub handler, connected via
// the widget's std::function callback in the generated code) or with an
// explicit "no events" note saying why it has none. NONE is left unexamined.
// The table drives three things: the designer's Events pane (main.cpp),
// the code generator (generator.cpp), and the event tests.
//
// Phase 2, Flag 10 (Lazarus event names): the Inspector shows the Lazarus
// Object Inspector name for each event (OnClick, OnChange, OnKeyPress,
// OnMouseDown, ...) — the `lazarus` field — while the stored key stays the
// GTK-era signal name, so saved projects and generated stub names are
// unchanged. The five raw events (button-press / button-release / motion /
// key-press / double-click) are the same for every widget type: they are
// wired through the Holder (registry.h IWidget callbacks), not through a
// per-class member, so they work for all 547 classes. The generated X
// event loop dispatches ButtonPress to the topmost widget only, and
// ButtonRelease / MotionNotify / KeyPress to every widget; the Holder
// gates the callbacks accordingly (release only after a press on the same
// widget, motion only inside the widget, key only when the widget handled
// it), and double-click is two presses within 450 ms on the same widget
// (the same rule as the designer canvas).
//
// Signal kinds (how the generator wires each one):
//   Simple        — void on_x(); widget std::function callback
//   SwitchPage    — void on_x(guint page); notebook "switch-page"
//   RowActivated  — void on_x(GtkTreePath* path); tree "row-activated"
//   RowSelected   — void on_x(); trampoline (GtkListBox*, GtkListBoxRow*, gpointer)
//   BufferChanged — void on_x(); connected to the TextView's GtkTextBuffer
//   DeleteEvent   — bool on_x(); trampoline (GtkWidget*, GdkEvent*, gpointer)
//   Draw          — static gboolean on_draw(GtkWidget*, cairo_t*, gpointer)
//   ItemClicked   — ToolBar: one void on_<item>_clicked() per tool button
//   ItemActivate  — MenuBar: one void on_<item>_activate() per menu item
//   CellChanged   — Spreadsheet: void on_x() on every cell entry
// A builtin event is already wired by the generator for other reasons
// (Shape/Plot/StockChart draw); the table documents it and the generator
// must not connect it a second time.

#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "model.h"

enum class EventKind {
    Simple,
    SwitchPage,
    RowActivated,
    RowSelected,
    BufferChanged,
    DeleteEvent,
    Draw,
    ItemClicked,
    ItemActivate,
    CellChanged,
};

struct EventDef {
    const char* signal;   // GTK signal name, e.g. "clicked" (stored key)
    const char* handler;  // member handler name, e.g. "on_clicked"
    const char* label;    // short human label for the Events pane
    EventKind kind;
    bool builtin = false;  // already wired; document only, do not reconnect
    // Lazarus Object Inspector name, e.g. "OnClick" (Flag 10). Shown in
    // the Events pane; the stored key stays the GTK signal name.
    const char* lazarus = nullptr;
};

// Map an XFrame class name ("GtkButton", "TButton", "GtkTextView") to the
// palette key props_for()/events_for() understand ("Button", "Text").
// Case-insensitive match over the palette keys, plus aliases where the
// names differ. "" when nothing matches (common props + no events only).
// Moved here from main.cpp (Fix 6) so the generator — which sees snapshot
// projects whose w.type IS the class name — normalises the same way the
// Inspector does. Palette keys map to themselves.
inline std::string xframe_type_key(const std::string& cls) {
    std::string s = cls;
    if (s.rfind("xframe::", 0) == 0) s = s.substr(8);
    if (s.rfind("Gtk", 0) == 0)
        s = s.substr(3);
    else if (s.rfind("T", 0) == 0 && s.size() > 1 && s[1] >= 'A' &&
             s[1] <= 'Z')
        s = s.substr(1);
    std::string l;
    for (char c : s)
        l += (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    if (l == "textview") return "Text";
    if (l == "spinbutton") return "SpinEdit";
    if (l == "comboboxtext") return "Combobox";
    if (l == "passwordentry" || l == "searchentry") return "Entry";
    if (l == "togglebutton" || l == "speedbutton") return "ToggleButton";
    if (l == "calendar") return "DateTimePicker";
    if (l == "colorbutton") return "ColorBox";
    if (l == "paned") return "Splitter";
    if (l == "xspreadsheet") return "Spreadsheet";
    if (l == "drawingarea") return "Canvas";
    if (l == "window") return "Toplevel";
    if (l == "stockcandlestickchart") return "StockChart";
    if (l == "scrolledwindow") return "ScrollBox";
    if (l == "xgraph") return "Plot";
    for (const TypeInfo& t : kTypes) {
        std::string k;
        for (const char* p = t.key; *p; ++p)
            k += (*p >= 'A' && *p <= 'Z') ? (char)(*p - 'A' + 'a') : *p;
        if (k == l) return t.key;
    }
    return "";
}

inline const std::vector<EventDef>& events_for(const std::string& type) {
    using K = EventKind;
    // Normalise XFrame class names to palette keys (Fix 6): the
    // generator and the Inspector both see class names from snapshot
    // projects, while this table is keyed by palette kind.
    std::string key = xframe_type_key(type);
    const std::string& t = key.empty() ? type : key;
    static const std::vector<EventDef> none;
    static const std::vector<EventDef> button = {
        {"clicked", "on_clicked", "Clicked", K::Simple, false, "OnClick"},
    };
    static const std::vector<EventDef> entry = {
        {"changed", "on_changed", "Text changed", K::Simple, false,
         "OnChange"},
        {"activate", "on_activate", "Enter pressed (activate)", K::Simple,
         false, "OnKeyPress"},
    };
    static const std::vector<EventDef> checkbutton = {
        {"toggled", "on_toggled", "Toggled", K::Simple, false, "OnClick"},
    };
    // Phase 3 (§2.21): ToggleButton/SpeedButton — same toggle event.
    static const std::vector<EventDef> togglebutton = {
        {"toggled", "on_toggled", "Toggled", K::Simple, false, "OnClick"},
    };
    static const std::vector<EventDef> radiobutton = {
        {"toggled", "on_toggled", "Toggled", K::Simple, false, "OnClick"},
    };
    static const std::vector<EventDef> combobox = {
        {"changed", "on_changed", "Selection changed", K::Simple, false,
         "OnChange"},
    };
    static const std::vector<EventDef> listbox = {
        {"row-selected", "on_row_selected", "Row selected", K::RowSelected,
         false, "OnClick"},
    };
    static const std::vector<EventDef> menubutton = {
        {"clicked", "on_clicked", "Clicked", K::Simple, false, "OnClick"},
    };
    static const std::vector<EventDef> canvas = {
        {"draw", "on_draw", "Draw (redraw)", K::Draw, false, "OnPaint"},
    };
    static const std::vector<EventDef> scale = {
        {"value-changed", "on_value_changed", "Value changed", K::Simple,
         false, "OnChange"},
    };
    static const std::vector<EventDef> scrollbar = {
        {"value-changed", "on_value_changed", "Value changed", K::Simple,
         false, "OnChange"},
    };
    static const std::vector<EventDef> text = {
        {"changed", "on_changed", "Text changed", K::BufferChanged, false,
         "OnChange"},
    };
    static const std::vector<EventDef> toplevel = {
        {"delete-event", "on_delete_event", "Window close (delete-event)",
         K::DeleteEvent, false, "OnClose"},
    };
    static const std::vector<EventDef> spreadsheet = {
        {"changed", "on_cell_changed", "Cell text changed", K::CellChanged,
         false, "OnChange"},
    };
    static const std::vector<EventDef> stockchart = {
        // Draw, wheel zoom, drag pan and the drawing tools are already
        // wired by the generator (on_draw, on_chart_scroll, on_chart_press,
        // on_chart_motion, on_chart_release, on_chart_key).
        {"draw", "on_draw", "Draw (redraw)", K::Draw, true, "OnPaint"},
    };
    static const std::vector<EventDef> memo = {
        {"changed", "on_changed", "Text changed", K::BufferChanged, false,
         "OnChange"},
    };
    static const std::vector<EventDef> shape = {
        {"draw", "on_draw", "Draw (redraw)", K::Draw, true, "OnPaint"},
    };
    static const std::vector<EventDef> notebook = {
        {"switch-page", "on_switch_page", "Page switched", K::SwitchPage,
         false, "OnChange"},
    };
    static const std::vector<EventDef> toolbar = {
        {"clicked", "on_clicked", "Tool button clicked", K::ItemClicked,
         false, "OnClick"},
    };
    static const std::vector<EventDef> menubar = {
        {"activate", "on_activate", "Menu item activated", K::ItemActivate,
         false, "OnClick"},
    };
    static const std::vector<EventDef> spinedit = {
        {"value-changed", "on_value_changed", "Value changed", K::Simple,
         false, "OnChange"},
    };
    static const std::vector<EventDef> trackbar = {
        {"value-changed", "on_value_changed", "Value changed", K::Simple,
         false, "OnChange"},
    };
    static const std::vector<EventDef> datetimepicker = {
        {"day-selected", "on_day_selected", "Day selected", K::Simple, false,
         "OnChange"},
        {"month-changed", "on_month_changed", "Month changed", K::Simple,
         false, "OnChange"},
    };
    static const std::vector<EventDef> colorbox = {
        {"color-set", "on_color_set", "Colour chosen", K::Simple, false,
         "OnChange"},
    };
    static const std::vector<EventDef> listview = {
        {"row-activated", "on_row_activated", "Row activated (double-click)",
         K::RowActivated, false, "OnDblClick"},
        {"cursor-changed", "on_cursor_changed", "Cursor moved", K::Simple,
         false, "OnSelectionChange"},
    };
    static const std::vector<EventDef> treeview = {
        {"row-activated", "on_row_activated", "Row activated (double-click)",
         K::RowActivated, false, "OnDblClick"},
        {"cursor-changed", "on_cursor_changed", "Cursor moved", K::Simple,
         false, "OnSelectionChange"},
    };
    static const std::vector<EventDef> stringgrid = {
        {"row-activated", "on_row_activated", "Row activated (double-click)",
         K::RowActivated, false, "OnDblClick"},
        {"cursor-changed", "on_cursor_changed", "Cursor moved", K::Simple,
         false, "OnSelectionChange"},
    };
    static const std::vector<EventDef> plot = {
        {"draw", "on_draw", "Draw (redraw)", K::Draw, true, "OnPaint"},
    };
    static const std::vector<EventDef> checklistbox = {
        {"row-selected", "on_row_selected", "Row selected", K::RowSelected,
         false, "OnClick"},
    };
    if (t == "Button") return button;
    if (t == "Entry") return entry;
    if (t == "Checkbutton") return checkbutton;
    if (t == "ToggleButton") return togglebutton;
    if (t == "Radiobutton") return radiobutton;
    if (t == "Combobox") return combobox;
    if (t == "Listbox") return listbox;
    if (t == "Menubutton") return menubutton;
    if (t == "Canvas") return canvas;
    if (t == "Scale") return scale;
    if (t == "Scrollbar") return scrollbar;
    if (t == "Text") return text;
    if (t == "Toplevel") return toplevel;
    if (t == "Spreadsheet") return spreadsheet;
    if (t == "StockChart") return stockchart;
    if (t == "Memo") return memo;
    if (t == "Shape") return shape;
    if (t == "Notebook") return notebook;
    if (t == "ToolBar") return toolbar;
    if (t == "MenuBar") return menubar;
    if (t == "SpinEdit") return spinedit;
    if (t == "TrackBar") return trackbar;
    if (t == "DateTimePicker") return datetimepicker;
    if (t == "ColorBox") return colorbox;
    if (t == "ListView") return listview;
    if (t == "TreeView") return treeview;
    if (t == "StringGrid") return stringgrid;
    if (t == "Plot") return plot;
    if (t == "CheckListBox") return checklistbox;
    return none;  // Label, Frame, GroupBox, Panel, Image, ScrollBox,
                  // Splitter, StatusBar, ProgressBar — see no_events_note()
}

// Raw pointer/keyboard events (Flag 10): the same five for every widget
// type except the Toplevel window, which is not a widget in generated
// code. Wired through the Holder callbacks (registry.h), so they need no
// per-class member. Listed separately from events_for() so the existing
// per-type tables — and the tests that enumerate them — are untouched.
inline const std::vector<EventDef>& raw_events_for(const std::string& type) {
    using K = EventKind;
    static const std::vector<EventDef> none;
    static const std::vector<EventDef> raw = {
        {"button-press", "on_button_press", "Mouse down", K::Simple, false,
         "OnMouseDown"},
        {"button-release", "on_button_release", "Mouse up", K::Simple, false,
         "OnMouseUp"},
        {"motion", "on_motion", "Mouse moved", K::Simple, false,
         "OnMouseMove"},
        {"key-press", "on_key_press", "Key pressed", K::Simple, false,
         "OnKeyPress"},
        {"double-click", "on_double_click", "Double-click", K::Simple, false,
         "OnDblClick"},
    };
    std::string key = xframe_type_key(type);
    const std::string& t = key.empty() ? type : key;
    if (t == "Toplevel") return none;
    return raw;
}

// Why a type with no events has none (shown in the Events pane so the
// absence is explicit, not an omission).
inline std::string no_events_note(const std::string& type) {
    if (type == "Label")
        return "Display-only: no widget-specific signal "
               "(mouse handlers still apply).";
    if (type == "Frame" || type == "GroupBox" || type == "Panel")
        return "Container: no widget-specific signal — connect the "
               "signals of the widgets placed inside it.";
    if (type == "Image")
        return "Display-only: no widget-specific signal "
               "(mouse handlers still apply).";
    if (type == "ScrollBox")
        return "Container: no widget-specific signal — connect the "
               "signals of the widgets placed inside it.";
    if (type == "Splitter")
        return "GTK 3 GtkPaned exposes no position signal: no "
               "widget-specific signal.";
    if (type == "StatusBar")
        return "Display-only: no widget-specific signal.";
    if (type == "ProgressBar")
        return "Display-only: no widget-specific signal — set its "
               "fraction from another widget's handler.";
    return "No widget-specific signal.";
}

// Find one event definition for a type by GTK signal name. Checks the
// per-type table first, then the raw events (Fix 6: the type is
// normalised, so a snapshot project's "GtkButton" finds Button's events).
inline const EventDef* find_event(const std::string& type,
                                  const std::string& signal) {
    for (const EventDef& d : events_for(type))
        if (signal == d.signal) return &d;
    for (const EventDef& d : raw_events_for(type))
        if (signal == d.signal) return &d;
    return nullptr;
}

// Connect/disconnect one signal on a widget model; false if the signal
// is not one of the type's events.
inline bool set_widget_signal(Widget& w, const std::string& signal,
                              bool connect) {
    if (!find_event(w.type, signal)) return false;
    auto it = std::find(w.signals.begin(), w.signals.end(), signal);
    if (connect) {
        if (it == w.signals.end()) w.signals.push_back(signal);
    } else if (it != w.signals.end()) {
        w.signals.erase(it);
    }
    return true;
}
