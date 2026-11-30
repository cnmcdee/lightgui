// LightGUI property tables — the GTK counterpart of the original's
// per-widget parameter mapping (the Entry_001..019 tables in lightgui7.py).
// Each palette type lists the properties the designer can edit; values are
// stored in Widget.props as canonical strings and applied live with
// g_object_set (or, for the two pseudo-properties background/foreground,
// through a per-widget CSS provider — GTK's equivalent of Tk's bg/fg config).

#pragma once

#include <string>
#include <vector>

enum class PropKind { Str, Bool, Int, Double, Color, Enum };

struct PropDef {
    const char* name;          // GTK property name, or background/foreground
    PropKind kind;
    const char* def;           // default value (canonical string), "" = none
    double lo = 0, hi = 0;     // spin range for Int/Double
    const char* enum_labels = nullptr;  // Enum: "Label A|Label B|..."
    const int* enum_values = nullptr;   // Enum: value per label
};

// Enum value tables (GTK 3 constants, written out so this header stays
// independent of the GTK headers).
inline const int kReliefValues[] = {0, 1, 2};        // NORMAL, HALF, NONE
inline const int kShadowValues[] = {0, 1, 2, 3, 4};  // NONE, IN, OUT, ETCHED_IN, ETCHED_OUT
inline const int kSelModeValues[] = {0, 1, 2, 3};    // NONE, SINGLE, BROWSE, MULTIPLE
inline const int kArrowValues[] = {0, 1, 2, 3, 4};   // UP, DOWN, LEFT, RIGHT, NONE
inline const int kWrapValues[] = {0, 1, 2, 3};       // NONE, CHAR, WORD, WORD_CHAR
inline const int kScaleModeValues[] = {0, 1};        // PRICE, PERCENT
inline const int kOrientationValues[] = {0, 1};      // HORIZONTAL, VERTICAL
inline const int kToolbarStyleValues[] = {0, 1, 2, 3};  // ICONS, TEXT, BOTH, BOTH_HORIZ
inline const int kShapeValues[] = {0, 1, 2, 3};      // RECTANGLE, ELLIPSE, LINE, TRIANGLE
inline const int kAlignValues[] = {0, 1, 2, 3, 4, 5};  // NONE, TOP, BOTTOM, LEFT, RIGHT, CLIENT
inline const int kButtonKindValues[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};  // NONE, OK, CANCEL, YES, NO, CLOSE, HELP, RETRY, IGNORE, ABORT
inline const int kButtonLayoutValues[] = {0, 1, 2, 3};  // LEFT, RIGHT, TOP, BOTTOM
inline const int kTextAlignValues[] = {0, 1, 2};  // LEFT, CENTER, RIGHT
inline const int kCharCaseValues[] = {0, 1, 2};  // NORMAL, UPPER, LOWER
inline const int kComboStyleValues[] = {0, 1, 2};  // DROPDOWN, SIMPLE, DROPDOWNLIST
inline const int kTickMarksValues[] = {0, 1, 2, 3};  // NONE, TOPLEFT, BOTTOMRIGHT, BOTH
inline const int kScrollBarsValues[] = {0, 1, 2, 3};  // NONE, HORIZONTAL, VERTICAL, BOTH

// Properties every widget gets (the original configures bg/fg on nearly
// every widget type). Phase 1 (section 1): the generic set -- enabled /
// visible, per-widget font, hint, cursor, tab order/stop, min/max
// constraints, border spacing (margins), autosize, tag, anchors and
// align. Defaults are the no-op values, so the generator only emits a
// prop when it differs from its default.
inline const std::vector<PropDef>& common_props() {
    static const std::vector<PropDef> v = {
        {"background", PropKind::Color, ""},
        {"foreground", PropKind::Color, ""},
        {"border-width", PropKind::Int, "0", 0, 100},
        {"border-color", PropKind::Color, ""},
        {"border-radius", PropKind::Int, "0", 0, 1000},
        {"tooltip-text", PropKind::Str, ""},
        {"enabled", PropKind::Bool, "true"},
        {"visible", PropKind::Bool, "true"},
        {"font-name", PropKind::Str, ""},
        {"font-size", PropKind::Int, "13", 6, 72},
        {"font-bold", PropKind::Bool, "false"},
        {"font-italic", PropKind::Bool, "false"},
        {"font-underline", PropKind::Bool, "false"},
        {"font-strikeout", PropKind::Bool, "false"},
        {"hint", PropKind::Str, ""},
        {"show-hint", PropKind::Bool, "false"},
        {"cursor", PropKind::Str, ""},
        {"tab-order", PropKind::Int, "0", 0, 100000},
        {"tab-stop", PropKind::Bool, "true"},
        {"min-width", PropKind::Int, "0", 0, 100000},
        {"min-height", PropKind::Int, "0", 0, 100000},
        {"max-width", PropKind::Int, "0", 0, 100000},
        {"max-height", PropKind::Int, "0", 0, 100000},
        {"margin-left", PropKind::Int, "0", 0, 100000},
        {"margin-top", PropKind::Int, "0", 0, 100000},
        {"margin-right", PropKind::Int, "0", 0, 100000},
        {"margin-bottom", PropKind::Int, "0", 0, 100000},
        {"margin-around", PropKind::Int, "0", 0, 100000},
        {"autosize", PropKind::Bool, "false"},
        {"tag", PropKind::Int, "0", -1000000, 1000000},
        {"anchor-top", PropKind::Bool, "true"},
        {"anchor-left", PropKind::Bool, "true"},
        {"anchor-right", PropKind::Bool, "false"},
        {"anchor-bottom", PropKind::Bool, "false"},
        {"align", PropKind::Enum, "0", 0, 0, "None|Top|Bottom|Left|Right|Client",
         kAlignValues},
    };
    return v;
}

inline const std::vector<PropDef>& props_for(const std::string& type) {
    using K = PropKind;
    static const std::vector<PropDef> none;
    static const std::vector<PropDef> button = {
        {"label", K::Str, ""},
        {"relief", K::Enum, "0", 0, 0, "Normal|Half|None", kReliefValues},
        {"focus-on-click", K::Bool, "true"},
        {"default", K::Bool, "false"},
        {"cancel", K::Bool, "false"},
        {"kind", K::Enum, "0", 0, 0, "None|OK|Cancel|Yes|No|Close|Help|Retry|Ignore|Abort",
         kButtonKindValues},
        {"modal-result", K::Int, "0", 0, 100},
        {"layout", K::Enum, "0", 0, 0, "Left|Right|Top|Bottom", kButtonLayoutValues},
        {"glyph", K::Str, ""},
    };
    static const std::vector<PropDef> label = {
        {"label", K::Str, ""},
        {"xalign", K::Double, "0.5", 0.0, 1.0},
        {"yalign", K::Double, "0.5", 0.0, 1.0},
        {"selectable", K::Bool, "false"},
        {"wrap", K::Bool, "false"},
        {"transparent", K::Bool, "false"},
        {"show-accel-char", K::Bool, "true"},
        {"focus-control", K::Str, ""},
    };
    static const std::vector<PropDef> entry = {
        {"text", K::Str, ""},
        {"placeholder-text", K::Str, ""},
        {"max-length", K::Int, "0", 0, 100000},
        {"width-chars", K::Int, "-1", -1, 1000},
        {"editable", K::Bool, "true"},
        {"password", K::Bool, "false"},
        {"show-password", K::Bool, "false"},
        {"alignment", K::Enum, "0", 0, 0, "Left|Center|Right", kTextAlignValues},
        {"char-case", K::Enum, "0", 0, 0, "Normal|Upper|Lower", kCharCaseValues},
        {"numbers-only", K::Bool, "false"},
        {"hide-selection", K::Bool, "false"},
        {"auto-select", K::Bool, "false"},
    };
    static const std::vector<PropDef> checkbutton = {
        {"label", K::Str, ""},
        {"active", K::Bool, "false"},
        {"inconsistent", K::Bool, "false"},
        {"allow-grayed", K::Bool, "false"},
        {"alignment", K::Enum, "0", 0, 0, "Left|Right", kOrientationValues},
        {"value-checked", K::Str, ""},
        {"value-unchecked", K::Str, ""},
    };
    static const std::vector<PropDef> radiobutton = {
        {"label", K::Str, ""},
        {"active", K::Bool, "false"},
        {"group", K::Int, "0", 0, 100000},
    };
    static const std::vector<PropDef> frame = {
        {"label", K::Str, ""},
        {"shadow-type", K::Enum, "3", 0, 0, "None|In|Out|Etched in|Etched out",
         kShadowValues},
    };
    static const std::vector<PropDef> combobox = {
        {"items", K::Str, "Item 1|Item 2|Item 3"},
        {"active", K::Int, "0", -1, 1000},
        {"text", K::Str, ""},
        {"style", K::Enum, "0", 0, 0, "DropDown|Simple|DropDownList", kComboStyleValues},
        {"drop-down-count", K::Int, "8", 1, 100},
        {"drop-down-width", K::Int, "0", 0, 10000},
        {"sorted", K::Bool, "false"},
        {"read-only", K::Bool, "false"},
        {"max-length", K::Int, "0", 0, 100000},
        {"auto-complete", K::Bool, "false"},
        {"char-case", K::Enum, "0", 0, 0, "Normal|Upper|Lower", kCharCaseValues},
    };
    static const std::vector<PropDef> listbox = {
        {"items", K::Str, "Item 1|Item 2|Item 3"},
        {"selection-mode", K::Enum, "1", 0, 0, "None|Single|Browse|Multiple",
         kSelModeValues},
        {"item-index", K::Int, "-1", -1, 100000},
        {"sorted", K::Bool, "false"},
        {"columns", K::Int, "1", 1, 100},
        {"item-height", K::Int, "0", 0, 1000},
        {"integral-height", K::Bool, "false"},
    };
    static const std::vector<PropDef> menubutton = {
        {"label", K::Str, ""},
        {"direction", K::Enum, "1", 0, 0, "Up|Down|Left|Right|None",
         kArrowValues},
    };
    static const std::vector<PropDef> scale = {
        {"value", K::Double, "0", 0, 100},
        {"minimum", K::Double, "0", -1000000, 1000000},
        {"maximum", K::Double, "100", -1000000, 1000000},
        {"digits", K::Int, "1", -1, 10},
        {"draw-value", K::Bool, "true"},
        {"inverted", K::Bool, "false"},
        {"page-step", K::Double, "10", 0, 1000000},
        {"tick-marks", K::Enum, "0", 0, 0, "None|TopLeft|BottomRight|Both",
         kTickMarksValues},
        {"frequency", K::Int, "10", 1, 1000000},
        {"show-sel-range", K::Bool, "false"},
        {"sel-start", K::Double, "0", -1000000, 1000000},
        {"sel-end", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> scrollbar = {
        {"value", K::Double, "0", 0, 100},
        {"lower", K::Double, "0", -1000000, 1000000},
        {"upper", K::Double, "100", -1000000, 1000000},
        {"step-increment", K::Double, "1", 0, 1000000},
        {"page-increment", K::Double, "10", 0, 1000000},
        {"page-size", K::Double, "10", 0, 1000000},
        {"inverted", K::Bool, "false"},
        {"orientation", K::Enum, "0", 0, 0, "Horizontal|Vertical",
         kOrientationValues},
        {"large-change", K::Double, "10", 0, 1000000},
    };
    static const std::vector<PropDef> text = {
        {"text", K::Str, ""},
        {"editable", K::Bool, "true"},
        {"cursor-visible", K::Bool, "true"},
        {"wrap-mode", K::Enum, "0", 0, 0, "None|Char|Word|Word-char",
         kWrapValues},
        {"max-length", K::Int, "0", 0, 100000},
        {"scroll-bars", K::Enum, "0", 0, 0, "None|Horizontal|Vertical|Both",
         kScrollBarsValues},
        {"want-tabs", K::Bool, "true"},
        {"want-returns", K::Bool, "true"},
        {"hide-selection", K::Bool, "false"},
        {"alignment", K::Enum, "0", 0, 0, "Left|Center|Right", kTextAlignValues},
    };
    static const std::vector<PropDef> memo = {
        {"text", K::Str, ""},
        {"editable", K::Bool, "true"},
        {"cursor-visible", K::Bool, "true"},
        {"wrap-mode", K::Enum, "0", 0, 0, "None|Char|Word|Word-char",
         kWrapValues},
        {"max-length", K::Int, "0", 0, 100000},
        {"scroll-bars", K::Enum, "3", 0, 0, "None|Horizontal|Vertical|Both",
         kScrollBarsValues},
        {"want-tabs", K::Bool, "true"},
        {"want-returns", K::Bool, "true"},
        {"hide-selection", K::Bool, "false"},
        {"alignment", K::Enum, "0", 0, 0, "Left|Center|Right", kTextAlignValues},
    };
    static const std::vector<PropDef> checklistbox = {
        {"items", K::Str, "Item 1|Item 2|Item 3"},
        {"checked-items", K::Str, ""},
        {"item-index", K::Int, "-1", -1, 100000},
        {"item-height", K::Int, "0", 0, 1000},
        {"sorted", K::Bool, "false"},
    };
    static const std::vector<PropDef> groupbox = {
        {"label", K::Str, ""},
        {"shadow-type", K::Enum, "3", 0, 0, "None|In|Out|Etched in|Etched out",
         kShadowValues},
    };
    static const std::vector<PropDef> panel = {
        {"label", K::Str, ""},
        {"shadow-type", K::Enum, "3", 0, 0, "None|In|Out|Etched in|Etched out",
         kShadowValues},
    };
    static const std::vector<PropDef> image = {
        {"file", K::Str, ""},
        {"pixel-size", K::Int, "-1", -1, 512},
    };
    static const std::vector<PropDef> shape = {
        {"shape", K::Enum, "0", 0, 0, "Rectangle|Ellipse|Line|Triangle",
         kShapeValues},
        {"fill-color", K::Color, "rgb(53,132,228)"},
    };
    static const std::vector<PropDef> notebook = {
        {"pages", K::Str, "Tab 1|Tab 2|Tab 3"},
        {"page", K::Int, "0", 0, 100},
    };
    static const std::vector<PropDef> scrollbox = {
        {"label", K::Str, ""},
    };
    static const std::vector<PropDef> splitter = {
        {"position", K::Int, "100", 0, 10000},
        {"orientation", K::Enum, "0", 0, 0, "Horizontal|Vertical",
         kOrientationValues},
    };
    static const std::vector<PropDef> statusbar = {
        {"text", K::Str, ""},
    };
    static const std::vector<PropDef> toolbar = {
        {"items", K::Str, "New|Open|Save"},
        {"toolbar-style", K::Enum, "2", 0, 0, "Icons|Text|Both|Both horizontal",
         kToolbarStyleValues},
    };
    static const std::vector<PropDef> menubar = {
        {"menus", K::Str, "File|Edit|Help"},
    };
    static const std::vector<PropDef> spinedit = {
        {"minimum", K::Int, "0", -1000000, 1000000},
        {"maximum", K::Int, "100", -1000000, 1000000},
        {"step", K::Int, "1", 1, 1000},
        {"value", K::Double, "0", -1000000, 1000000},
        {"digits", K::Int, "0", 0, 10},
        {"numeric", K::Bool, "true"},
        {"wrap", K::Bool, "false"},
    };
    static const std::vector<PropDef> trackbar = {
        {"minimum", K::Int, "0", -1000000, 1000000},
        {"maximum", K::Int, "100", -1000000, 1000000},
        {"step", K::Int, "1", 1, 1000},
        {"value", K::Double, "0", 0, 100},
        {"digits", K::Int, "1", 0, 10},
        {"draw-value", K::Bool, "true"},
        {"inverted", K::Bool, "false"},
        {"orientation", K::Enum, "0", 0, 0, "Horizontal|Vertical",
         kOrientationValues},
        {"page-step", K::Double, "10", 0, 1000000},
        {"tick-marks", K::Enum, "0", 0, 0, "None|TopLeft|BottomRight|Both",
         kTickMarksValues},
        {"frequency", K::Int, "10", 1, 1000000},
        {"show-sel-range", K::Bool, "false"},
        {"sel-start", K::Double, "0", -1000000, 1000000},
        {"sel-end", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> progressbar = {
        {"fraction", K::Double, "0", 0, 1},
        {"show-text", K::Bool, "false"},
        {"text", K::Str, ""},
    };
    static const std::vector<PropDef> datetimepicker = {
        {"date", K::Str, ""},
        {"show-heading", K::Bool, "true"},
        {"show-day-names", K::Bool, "true"},
    };
    static const std::vector<PropDef> colorbox = {
        {"color", K::Color, "rgb(53,132,228)"},
        {"use-alpha", K::Bool, "false"},
        {"title", K::Str, ""},
    };
    static const std::vector<PropDef> listview = {
        {"columns", K::Str, "Name|Value"},
        {"items", K::Str, "Row 1,Value 1;Row 2,Value 2"},
        {"headers-visible", K::Bool, "true"},
    };
    static const std::vector<PropDef> treeview = {
        {"items", K::Str, "Root/Child 1;Root/Child 2;Other"},
        {"headers-visible", K::Bool, "true"},
    };
    static const std::vector<PropDef> stringgrid = {
        {"rows", K::Int, "5", 1, 50},
        {"columns", K::Int, "4", 1, 26},
        {"headers-visible", K::Bool, "true"},
    };
    static const std::vector<PropDef> plot = {
        {"title", K::Str, ""},
        {"line-color", K::Color, "rgb(220,0,0)"},
    };
    if (type == "Button") return button;
    if (type == "Label") return label;
    if (type == "Entry") return entry;
    if (type == "Checkbutton") return checkbutton;
    if (type == "Radiobutton") return radiobutton;
    if (type == "Frame") return frame;
    if (type == "Combobox") return combobox;
    if (type == "Listbox") return listbox;
    if (type == "CheckListBox") return checklistbox;
    if (type == "Menubutton") return menubutton;
    if (type == "Scale") return scale;
    if (type == "Scrollbar") return scrollbar;
    if (type == "Text") return text;
    if (type == "Memo") return memo;
    if (type == "GroupBox") return groupbox;
    if (type == "Panel") return panel;
    if (type == "Image") return image;
    if (type == "Shape") return shape;
    if (type == "Notebook") return notebook;
    if (type == "ScrollBox") return scrollbox;
    if (type == "Splitter") return splitter;
    if (type == "StatusBar") return statusbar;
    if (type == "ToolBar") return toolbar;
    if (type == "MenuBar") return menubar;
    if (type == "SpinEdit") return spinedit;
    if (type == "TrackBar") return trackbar;
    if (type == "ProgressBar") return progressbar;
    if (type == "DateTimePicker") return datetimepicker;
    if (type == "ColorBox") return colorbox;
    if (type == "ListView") return listview;
    if (type == "TreeView") return treeview;
    if (type == "StringGrid") return stringgrid;
    if (type == "Plot") return plot;
    static const std::vector<PropDef> toplevel = {
        {"title", K::Str, ""},
        {"resizable", K::Bool, "true"},
    };
    static const std::vector<PropDef> spreadsheet = {
        {"rows", K::Int, "5", 1, 50},
        {"columns", K::Int, "4", 1, 26},
    };
    if (type == "Toplevel") return toplevel;
    if (type == "Spreadsheet") return spreadsheet;
    static const std::vector<PropDef> stockchart = {
        {"data-file", K::Str, ""},
        {"up-color", K::Color, "rgb(0,200,0)"},
        {"down-color", K::Color, "rgb(220,0,0)"},
        {"max-candles", K::Int, "120", 1, 5000},
        {"indicators", K::Str, ""},
        {"scale-mode", K::Enum, "0", 0, 0, "Price|Percent",
         kScaleModeValues},
        {"compare-files", K::Str, ""},
        {"drawings", K::Str, ""},
    };
    if (type == "StockChart") return stockchart;
    return none;  // Canvas: common props only
}

// Find a property definition for a widget type (type table, then common).
inline const PropDef* find_prop(const std::string& type,
                                const std::string& name) {
    for (const PropDef& d : props_for(type))
        if (name == d.name) return &d;
    for (const PropDef& d : common_props())
        if (name == d.name) return &d;
    return nullptr;
}
