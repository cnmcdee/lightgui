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
inline const int kShapeValues[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};  // TShapeType: RECTANGLE, SQUARE, ROUNDRECT, ROUNDSQUARE, ELLIPSE, CIRCLE, TRIANGLE, DIAMOND, PENTAGON, HEXAGON
inline const int kViewStyleValues[] = {0, 1, 2, 3};   // REPORT, ICON, SMALL_ICON, LIST
inline const int kSortTypeValues[] = {0, 1, 2};       // NONE, ASCENDING, DESCENDING
inline const int kTabPositionValues[] = {0, 1, 2, 3}; // TOP, BOTTOM, LEFT, RIGHT
inline const int kBorderStyleValues[] = {0, 1, 2, 3}; // DEFAULT, NONE, SINGLE, DIALOG
inline const int kWindowPositionValues[] = {0, 1, 2, 3, 4};  // DEFAULT, CENTER, SCREEN_CENTER, MAIN_FORM_CENTER, DESIGNED
inline const int kWindowStateValues[] = {0, 1, 2, 3}; // NORMAL, MINIMIZED, MAXIMIZED, FULLSCREEN
inline const int kColorStyleValues[] = {0, 1, 2, 3};  // STANDARD, EXTENDED, SYSTEM, CUSTOM
inline const int kResizeStyleValues[] = {0, 1};       // UPDATE, LINE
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
    static const std::vector<PropDef> togglebutton = {
        {"text", K::Str, ""},
        {"active", K::Bool, "false"},
        {"group-index", K::Int, "0", 0, 100000},
        {"allow-all-up", K::Bool, "false"},
        {"flat", K::Bool, "false"},
        {"glyph", K::Str, ""},
    };
    static const std::vector<PropDef> radiobutton = {
        {"label", K::Str, ""},
        {"active", K::Bool, "false"},
        {"group", K::Int, "0", 0, 100000},
    };
    static const std::vector<PropDef> frame = {
        {"label", K::Str, ""},
        {"label-xalign", K::Double, "0", 0, 1},
        {"inset", K::Int, "8", 0, 1000},
        {"top-inset", K::Int, "14", 0, 1000},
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
        {"label-xalign", K::Double, "0", 0, 1},
        {"inset", K::Int, "8", 0, 1000},
        {"top-inset", K::Int, "14", 0, 1000},
        {"shadow-type", K::Enum, "3", 0, 0, "None|In|Out|Etched in|Etched out",
         kShadowValues},
    };
    static const std::vector<PropDef> panel = {
        {"label", K::Str, ""},
        {"label-xalign", K::Double, "0", 0, 1},
        {"inset", K::Int, "8", 0, 1000},
        {"top-inset", K::Int, "14", 0, 1000},
        {"shadow-type", K::Enum, "3", 0, 0, "None|In|Out|Etched in|Etched out",
         kShadowValues},
    };
    static const std::vector<PropDef> image = {
        {"file", K::Str, ""},
        {"pixel-size", K::Int, "-1", -1, 512},
        {"stretch", K::Bool, "false"},
        {"proportional", K::Bool, "true"},
        {"center", K::Bool, "true"},
        {"transparent", K::Bool, "false"},
    };
    static const std::vector<PropDef> shape = {
        {"shape", K::Enum, "0", 0, 0,
         "Rectangle|Square|RoundRect|RoundSquare|Ellipse|Circle|Triangle|Diamond|Pentagon|Hexagon",
         kShapeValues},
        {"fill-color", K::Color, "rgb(70,130,200)"},
        {"pen-color", K::Color, "rgb(20,40,80)"},
        {"pen-width", K::Int, "2", 1, 100},
    };
    static const std::vector<PropDef> notebook = {
        {"pages", K::Str, "Tab 1|Tab 2|Tab 3"},
        {"page", K::Int, "0", 0, 100},
        {"tab-height", K::Int, "26", 0, 1000},
        {"tab-position", K::Enum, "0", 0, 0, "Top|Bottom|Left|Right",
         kTabPositionValues},
        {"tab-width", K::Int, "0", 0, 1000},
    };
    static const std::vector<PropDef> scrollbox = {
        {"label", K::Str, ""},
    };
    static const std::vector<PropDef> splitter = {
        {"position", K::Int, "100", 0, 10000},
        {"orientation", K::Enum, "0", 0, 0, "Horizontal|Vertical",
         kOrientationValues},
        {"min-size", K::Int, "0", 0, 10000},
        {"resize-style", K::Enum, "0", 0, 0, "Update|Line",
         kResizeStyleValues},
        {"auto-snap", K::Bool, "false"},
    };
    static const std::vector<PropDef> statusbar = {
        {"text", K::Str, ""},
        {"panels", K::Str, ""},
        {"size-grip", K::Bool, "true"},
    };
    static const std::vector<PropDef> toolbar = {
        {"items", K::Str, "New|Open|Save"},
        {"toolbar-style", K::Enum, "2", 0, 0, "Icons|Text|Both|Both horizontal",
         kToolbarStyleValues},
        {"show-captions", K::Bool, "true"},
        {"flat", K::Bool, "false"},
        {"button-width", K::Int, "0", 0, 1000},
        {"button-height", K::Int, "0", 0, 1000},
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
        {"editor-enabled", K::Bool, "true"},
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
        {"position", K::Double, "45", -1000000, 1000000},
        {"minimum", K::Double, "0", -1000000, 1000000},
        {"maximum", K::Double, "100", -1000000, 1000000},
        {"step", K::Double, "1", 0, 1000000},
        {"show-text", K::Bool, "false"},
        {"text", K::Str, ""},
        {"pulsing", K::Bool, "false"},
        {"inverted", K::Bool, "false"},
        {"bar-color", K::Color, "rgb(52,101,164)"},
        {"trough-color", K::Color, "rgb(225,225,225)"},
    };
    static const std::vector<PropDef> datetimepicker = {
        {"date", K::Str, ""},
        {"show-heading", K::Bool, "true"},
        {"show-day-names", K::Bool, "true"},
        {"show-week-numbers", K::Bool, "false"},
        {"grid-color", K::Color, "rgb(205,205,205)"},
        {"selected-fill-color", K::Color, "rgb(52,101,164)"},
        {"selected-text-color", K::Color, "rgb(255,255,255)"},
        {"today-color", K::Color, "rgb(200,50,50)"},
        {"dim-text-color", K::Color, "rgb(110,110,110)"},
        {"weekends-color", K::Color, "rgb(170,60,60)"},
        {"disabled-color", K::Color, "rgb(150,150,150)"},
    };
    static const std::vector<PropDef> colorbox = {
        {"color", K::Color, "rgb(53,132,228)"},
        {"style", K::Enum, "0", 0, 0, "Standard|Extended|System|Custom",
         kColorStyleValues},
        {"default-color", K::Color, "rgb(255,255,255)"},
        {"none-color", K::Color, "rgb(0,0,0)"},
        {"use-alpha", K::Bool, "false"},
        {"title", K::Str, ""},
    };
    static const std::vector<PropDef> listview = {
        {"columns", K::Str, "Name|Value"},
        {"items", K::Str, "Row 1,Value 1;Row 2,Value 2"},
        {"headers-visible", K::Bool, "true"},
        {"item-index", K::Int, "-1", -1, 100000},
        {"item-height", K::Int, "0", 0, 1000},
        {"view-style", K::Enum, "0", 0, 0, "Report|Icon|SmallIcon|List",
         kViewStyleValues},
        {"grid-lines", K::Bool, "false"},
        {"row-select", K::Bool, "true"},
        {"multi-select", K::Bool, "false"},
        {"sort-type", K::Enum, "0", 0, 0, "None|Ascending|Descending",
         kSortTypeValues},
    };
    static const std::vector<PropDef> treeview = {
        {"items", K::Str, "Root/Child 1;Root/Child 2;Other"},
        {"headers-visible", K::Bool, "true"},
        {"item-index", K::Int, "-1", -1, 100000},
        {"item-height", K::Int, "0", 0, 1000},
        {"header-height", K::Int, "22", 0, 1000},
        {"grid-lines", K::Bool, "false"},
        {"row-select", K::Bool, "true"},
        {"multi-select", K::Bool, "false"},
        {"sort-type", K::Enum, "0", 0, 0, "None|Ascending|Descending",
         kSortTypeValues},
        {"indent", K::Int, "16", 0, 1000},
        {"show-buttons", K::Bool, "true"},
        {"show-lines", K::Bool, "true"},
        {"show-root", K::Bool, "true"},
    };
    static const std::vector<PropDef> stringgrid = {
        {"rows", K::Int, "5", 1, 50},
        {"columns", K::Int, "4", 1, 26},
        {"headers-visible", K::Bool, "true"},
        {"fixed-cols", K::Int, "0", 0, 26},
        {"fixed-rows", K::Int, "0", 0, 50},
        {"default-col-width", K::Int, "84", 1, 1000},
        {"default-row-height", K::Int, "20", 1, 1000},
        {"grid-line-width", K::Int, "1", 0, 100},
    };
    static const std::vector<PropDef> plot = {
        {"title", K::Str, ""},
        {"line-color", K::Color, "rgb(220,0,0)"},
    };
    if (type == "Button") return button;
    if (type == "Label") return label;
    if (type == "Entry") return entry;
    if (type == "Checkbutton") return checkbutton;
    if (type == "ToggleButton") return togglebutton;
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
        {"border-style", K::Enum, "0", 0, 0, "Default|None|Single|Dialog",
         kBorderStyleValues},
        {"icon", K::Str, ""},
        {"position", K::Enum, "0", 0, 0,
         "Default|Center|ScreenCenter|MainFormCenter|Designed",
         kWindowPositionValues},
        {"window-state", K::Enum, "0", 0, 0,
         "Normal|Minimized|Maximized|Fullscreen", kWindowStateValues},
    };
    static const std::vector<PropDef> spreadsheet = {
        {"rows", K::Int, "5", 1, 50},
        {"columns", K::Int, "4", 1, 26},
        {"fixed-cols", K::Int, "0", 0, 26},
        {"fixed-rows", K::Int, "0", 0, 50},
        {"default-col-width", K::Int, "84", 1, 1000},
        {"default-row-height", K::Int, "20", 1, 1000},
        {"grid-line-width", K::Int, "1", 0, 100},
    };
    if (type == "Toplevel") return toplevel;
    if (type == "Spreadsheet") return spreadsheet;
// ---- Phase 4 (proposal 2.22 / 4.12): Stock + Instrumentation ----
// Generated by tools/gen_phase4_props.py from widgets/components/*/*.h.
// Do not hand-edit: re-run the script after any widget-header change.
    static const std::vector<PropDef> phase4_inst_analog_gauge = {
        {"text", K::Str, ""},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "100", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"needle-line-width", K::Int, "3", 0, 100},
        {"value", K::Double, "62.0", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_bar_meter = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"green-color", K::Color, "rgb(0,150,0)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"horizontal", K::Bool, "false"},
        {"marker-line-width", K::Int, "3", 0, 100},
        {"maximum", K::Double, "100", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"value", K::Double, "55.0", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_beacon = {
        {"text", K::Str, ""},
        {"beacon-color", K::Color, "rgb(230,160,20)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"flash-rate", K::Double, "2", 0, 1000},
        {"on", K::Bool, "false"},
        {"phase", K::Bool, "true"},
    };
    static const std::vector<PropDef> phase4_inst_bezel = {
        {"text", K::Str, ""},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"panel-color", K::Color, "rgb(210,210,205)"},
        {"screw-color", K::Color, "rgb(150,150,150)"},
        {"screw-ring-color", K::Color, "rgb(40,40,40)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
    };
    static const std::vector<PropDef> phase4_inst_circuit_breaker = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"plate-color", K::Color, "rgb(210,210,210)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"lever-line-width", K::Int, "12", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_control_panel = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"panel-color", K::Color, "rgb(210,210,205)"},
        {"screw-color", K::Color, "rgb(150,150,150)"},
        {"screw-ring-color", K::Color, "rgb(40,40,40)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"grid-cols", K::Int, "2", 1, 100},
        {"grid-rows", K::Int, "3", 1, 100},
    };
    static const std::vector<PropDef> phase4_inst_digital_readout = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"dark-color", K::Color, "rgb(30,30,30)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"segment-off-color", K::Color, "rgb(50,45,20)"},
        {"segment-on-color", K::Color, "rgb(255,176,0)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "999.9", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"value", K::Double, "123.4", 0, 999.9},
    };
    static const std::vector<PropDef> phase4_inst_emergency_stop = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"redlit-color", K::Color, "rgb(255,70,60)"},
        {"surround-color", K::Color, "rgb(255,220,0)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_flow_meter = {
        {"text", K::Str, ""},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "100", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"value", K::Double, "40.0", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_horizontal_tank_level = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "13.78", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_key_switch = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"plate-color", K::Color, "rgb(210,210,210)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"key-in", K::Bool, "false"},
        {"pointer-line-width", K::Int, "10", 0, 100},
        {"positions", K::Int, "3", 2, 4},
    };
    static const std::vector<PropDef> phase4_inst_lamp_test_button = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(70,70,70)"},
        {"face-color", K::Color, "rgb(200,200,200)"},
        {"face-down-color", K::Color, "rgb(120,120,120)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
    };
    static const std::vector<PropDef> phase4_inst_led_blue = {
        {"text", K::Str, ""},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lead-color", K::Color, "rgb(120,120,120)"},
        {"lens-color", K::Color, "rgb(40,120,230)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_led_digits1 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(52,14,11)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,60,35)"},
        {"decimal-places", K::Int, "0", 0, 2},
        {"value", K::Double, "6.8652", 0, 9},
    };
    static const std::vector<PropDef> phase4_inst_led_digits2 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(52,14,11)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,60,35)"},
        {"decimal-places", K::Int, "1", 0, 2},
        {"value", K::Double, "7.55172", 0, 9.9},
    };
    static const std::vector<PropDef> phase4_inst_led_digits3 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(52,14,11)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,60,35)"},
        {"decimal-places", K::Int, "1", 0, 2},
        {"value", K::Double, "76.20372", 0, 99.9},
    };
    static const std::vector<PropDef> phase4_inst_led_digits4 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(52,14,11)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,60,35)"},
        {"decimal-places", K::Int, "1", 0, 2},
        {"value", K::Double, "762.72372", 0, 999.9},
    };
    static const std::vector<PropDef> phase4_inst_led_digits5 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(52,14,11)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,60,35)"},
        {"decimal-places", K::Int, "1", 0, 2},
        {"value", K::Double, "7627.92372", 0, 9999.9},
    };
    static const std::vector<PropDef> phase4_inst_led_digits6 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(52,14,11)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,60,35)"},
        {"decimal-places", K::Int, "1", 0, 2},
        {"value", K::Double, "76279.92372", 0, 99999.9},
    };
    static const std::vector<PropDef> phase4_inst_led_green = {
        {"text", K::Str, ""},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lead-color", K::Color, "rgb(120,120,120)"},
        {"lens-color", K::Color, "rgb(30,200,60)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_led_red = {
        {"text", K::Str, ""},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lead-color", K::Color, "rgb(120,120,120)"},
        {"lens-color", K::Color, "rgb(220,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_level_column_gauge = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "58.45", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_level_transmitter = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "30.47", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_manometer = {
        {"text", K::Str, ""},
        {"blue-color", K::Color, "rgb(30,120,200)"},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "50", -100000, 100000},
        {"minimum", K::Double, "-50", -100000, 100000},
        {"value", K::Double, "12.0", -50, 50},
    };
    static const std::vector<PropDef> phase4_inst_nameplate = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"dark-color", K::Color, "rgb(30,30,30)"},
        {"engraved-color", K::Color, "rgb(240,220,160)"},
        {"grey-color", K::Color, "rgb(150,150,150)"},
        {"screw-color", K::Color, "rgb(150,150,150)"},
        {"screw-ring-color", K::Color, "rgb(40,40,40)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
    };
    static const std::vector<PropDef> phase4_inst_needle_edgewise = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(50,50,50)"},
        {"face-color", K::Color, "rgb(250,250,248)"},
        {"needle-color", K::Color, "rgb(15,15,15)"},
        {"panel-color", K::Color, "rgb(232,232,232)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"tick-color", K::Color, "rgb(20,20,20)"},
        {"maximum", K::Double, "100", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"value", K::Double, "76.28", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_needle_knife_edge = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(60,60,60)"},
        {"face-color", K::Color, "rgb(252,252,252)"},
        {"mirror-color", K::Color, "rgb(200,200,200)"},
        {"needle-color", K::Color, "rgb(15,15,15)"},
        {"panel-color", K::Color, "rgb(222,222,222)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"tick-color", K::Color, "rgb(20,20,20)"},
        {"maximum", K::Double, "100", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"value", K::Double, "76.28", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_needle_tapered = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(40,40,40)"},
        {"face-color", K::Color, "rgb(250,246,230)"},
        {"needle-color", K::Color, "rgb(30,30,30)"},
        {"panel-color", K::Color, "rgb(228,228,228)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"tick-color", K::Color, "rgb(30,30,30)"},
        {"maximum", K::Double, "100", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"value", K::Double, "76.28", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_needle_vu = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(50,50,50)"},
        {"face-color", K::Color, "rgb(248,238,205)"},
        {"needle-color", K::Color, "rgb(15,15,15)"},
        {"panel-color", K::Color, "rgb(226,226,226)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"tick-color", K::Color, "rgb(20,20,20)"},
        {"maximum", K::Double, "3", -100000, 100000},
        {"minimum", K::Double, "-20", -100000, 100000},
        {"value", K::Double, "-2.4556", -20, 3},
    };
    static const std::vector<PropDef> phase4_inst_open_channel_level = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"surface-color", K::Color, "rgb(20,80,160)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "87.83", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_panel_lamp_amber = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(70,70,70)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lens-color", K::Color, "rgb(230,160,20)"},
        {"ring-color", K::Color, "rgb(160,160,160)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_panel_lamp_blue = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(70,70,70)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lens-color", K::Color, "rgb(40,120,230)"},
        {"ring-color", K::Color, "rgb(160,160,160)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_panel_lamp_green = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(70,70,70)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lens-color", K::Color, "rgb(30,200,60)"},
        {"ring-color", K::Color, "rgb(160,160,160)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_panel_lamp_red = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(70,70,70)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lens-color", K::Color, "rgb(220,30,30)"},
        {"ring-color", K::Color, "rgb(160,160,160)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_panel_lamp_white = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(70,70,70)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"lens-color", K::Color, "rgb(235,235,235)"},
        {"ring-color", K::Color, "rgb(160,160,160)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"brightness", K::Int, "100", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_panel_plate = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"panel-color", K::Color, "rgb(210,210,205)"},
        {"screw-color", K::Color, "rgb(150,150,150)"},
        {"screw-ring-color", K::Color, "rgb(40,40,40)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
    };
    static const std::vector<PropDef> phase4_inst_pressure_gauge = {
        {"text", K::Str, ""},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "300", -100000, 100000},
        {"minimum", K::Double, "0", -100000, 100000},
        {"needle-line-width", K::Int, "3", 0, 100},
        {"value", K::Double, "180.0", 0, 300},
    };
    static const std::vector<PropDef> phase4_inst_push_button = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"greenlit-color", K::Color, "rgb(60,255,90)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"redlit-color", K::Color, "rgb(255,70,60)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_push_button_latching = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"greenlit-color", K::Color, "rgb(60,255,90)"},
        {"redlit-color", K::Color, "rgb(255,70,60)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_rgb_status_led = {
        {"text", K::Str, ""},
        {"blue-channel-color", K::Color, "rgb(40,120,230)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-channel-color", K::Color, "rgb(30,200,60)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"red-channel-color", K::Color, "rgb(220,30,30)"},
        {"swatch-outline-color", K::Color, "rgb(60,60,60)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"all-on", K::Bool, "false"},
        {"blue-on", K::Bool, "false"},
        {"brightness", K::Int, "100", 0, 100},
        {"green-on", K::Bool, "false"},
        {"red-on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_rocker_switch = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"dimred-color", K::Color, "rgb(120,30,30)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"rocker-color", K::Color, "rgb(190,190,195)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_rocker_switch_double = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"rocker-color", K::Color, "rgb(190,190,195)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"position", K::Int, "0", -1, 10},
    };
    static const std::vector<PropDef> phase4_inst_rocker_switch_illuminated = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"dimred-color", K::Color, "rgb(120,30,30)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"greenlit-color", K::Color, "rgb(60,255,90)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"rocker-color", K::Color, "rgb(190,190,195)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_rotary_selector = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"plate-color", K::Color, "rgb(210,210,210)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"pointer-line-width", K::Int, "8", 0, 100},
        {"position", K::Int, "0", -1, 10},
        {"positions", K::Int, "3", 2, 4},
    };
    static const std::vector<PropDef> phase4_inst_seg14_display1 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "A"},
    };
    static const std::vector<PropDef> phase4_inst_seg14_display2 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "42"},
    };
    static const std::vector<PropDef> phase4_inst_seg14_display3 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "ABC"},
    };
    static const std::vector<PropDef> phase4_inst_seg14_display4 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "HELL"},
    };
    static const std::vector<PropDef> phase4_inst_seg14_display5 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "HELLO"},
    };
    static const std::vector<PropDef> phase4_inst_seg14_display6 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "ABC123"},
    };
    static const std::vector<PropDef> phase4_inst_seg16_display1 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "M"},
    };
    static const std::vector<PropDef> phase4_inst_seg16_display2 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "MW"},
    };
    static const std::vector<PropDef> phase4_inst_seg16_display3 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "MWM"},
    };
    static const std::vector<PropDef> phase4_inst_seg16_display4 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "MWMW"},
    };
    static const std::vector<PropDef> phase4_inst_seg16_display5 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "MWMWM"},
    };
    static const std::vector<PropDef> phase4_inst_seg16_display6 = {
        {"text", K::Str, ""},
        {"bezel-color", K::Color, "rgb(58,58,62)"},
        {"dim-color", K::Color, "rgb(60,42,8)"},
        {"label-color", K::Color, "rgb(170,170,170)"},
        {"lit-color", K::Color, "rgb(255,176,0)"},
        {"value", K::Str, "MWMWMW"},
    };
    static const std::vector<PropDef> phase4_inst_sight_glass_level = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"steel-color", K::Color, "rgb(150,150,150)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "14.58", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_slide_switch = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-color", K::Color, "rgb(0,180,0)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"rocker-color", K::Color, "rgb(190,190,195)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_spherical_tank_level = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "14.63", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_stack_light = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(230,160,20)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"green-color", K::Color, "rgb(30,200,60)"},
        {"hover-color", K::Color, "rgb(0,120,200)"},
        {"red-color", K::Color, "rgb(220,30,30)"},
        {"tier-outline-color", K::Color, "rgb(60,60,60)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"all-on", K::Bool, "false"},
        {"amber-brightness", K::Int, "100", 0, 100},
        {"amber-on", K::Bool, "false"},
        {"green-brightness", K::Int, "100", 0, 100},
        {"green-on", K::Bool, "false"},
        {"red-brightness", K::Int, "100", 0, 100},
        {"red-on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_tank_level_alarms = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "56.24", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_temperature_gauge = {
        {"text", K::Str, ""},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "200", -100000, 100000},
        {"minimum", K::Double, "-20", -100000, 100000},
        {"needle-line-width", K::Int, "3", 0, 100},
        {"value", K::Double, "85.0", -20, 200},
    };
    static const std::vector<PropDef> phase4_inst_toggle_switch = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"greenlit-color", K::Color, "rgb(60,255,90)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"plate-color", K::Color, "rgb(210,210,210)"},
        {"redlit-color", K::Color, "rgb(255,70,60)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"lever-line-width", K::Int, "10", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_toggle_switch_illuminated = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(255,176,0)"},
        {"bezel-color", K::Color, "rgb(38,38,42)"},
        {"dark-color", K::Color, "rgb(40,40,40)"},
        {"dimred-color", K::Color, "rgb(120,30,30)"},
        {"greenlit-color", K::Color, "rgb(60,255,90)"},
        {"panel-color", K::Color, "rgb(58,58,62)"},
        {"plate-color", K::Color, "rgb(210,210,210)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"lever-line-width", K::Int, "10", 0, 100},
        {"on", K::Bool, "false"},
    };
    static const std::vector<PropDef> phase4_inst_vertical_tank_level = {
        {"text", K::Str, ""},
        {"amber-color", K::Color, "rgb(220,150,0)"},
        {"fill-color", K::Color, "rgb(40,120,200)"},
        {"grid-color", K::Color, "rgb(210,210,210)"},
        {"hover-color", K::Color, "rgb(255,170,0)"},
        {"ink-color", K::Color, "rgb(60,60,60)"},
        {"pale-color", K::Color, "rgb(235,242,248)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"alarm-hi", K::Double, "80", 0, 100},
        {"alarm-hi-hi", K::Double, "95", 0, 100},
        {"alarm-lo", K::Double, "20", 0, 100},
        {"alarm-lo-lo", K::Double, "5", 0, 100},
        {"level", K::Double, "76.28", 0, 100},
    };
    static const std::vector<PropDef> phase4_inst_vu_meter = {
        {"text", K::Str, ""},
        {"face-color", K::Color, "rgb(245,245,240)"},
        {"ink-color", K::Color, "rgb(40,40,40)"},
        {"red-color", K::Color, "rgb(200,30,30)"},
        {"white-color", K::Color, "rgb(255,255,255)"},
        {"maximum", K::Double, "3", -100000, 100000},
        {"minimum", K::Double, "-20", -100000, 100000},
        {"needle-line-width", K::Int, "3", 0, 100},
        {"value", K::Double, "-6.0", -20, 3},
    };
    static const std::vector<PropDef> phase4_stock_accumulation_distribution = {
        {"text", K::Str, ""},
        {"line-color", K::Color, "rgb(0,150,0)"},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_area_chart = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"fill-color", K::Color, "rgb(180,210,240)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_arrow = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "3", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_baseline_chart = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"baseline-color", K::Color, "rgb(120,120,120)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"down-fill-color", K::Color, "rgb(240,180,180)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"up-fill-color", K::Color, "rgb(170,220,170)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"baseline", K::Double, "100", -1000000, 1000000},
        {"line-width", K::Int, "2", 0, 100},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_brush = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(200,30,200)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "4", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_candlestick_chart = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_correlation_view = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"corr-color", K::Color, "rgb(0,100,200)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"scatter-color", K::Color, "rgb(200,30,30)"},
        {"zero-line-color", K::Color, "rgb(120,120,120)"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"window", K::Int, "20", 2, 100000},
    };
    static const std::vector<PropDef> phase4_stock_ellipse = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(0,140,120)"},
        {"fill-color", K::Color, "rgb(220,235,255)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_fib_extension = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(180,80,0)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"level-color", K::Color, "rgb(120,120,120)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
    };
    static const std::vector<PropDef> phase4_stock_fib_retracement = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(180,120,0)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"level-color", K::Color, "rgb(120,120,120)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
    };
    static const std::vector<PropDef> phase4_stock_heikin_ashi = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_hollow_candles = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_horizontal_line = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(0,120,200)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_indexed_comparison = {
        {"text", K::Str, ""},
        {"base-line-color", K::Color, "rgb(180,180,180)"},
        {"base-value", K::Double, "100", -1000000, 1000000},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_line_chart = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_measure_tool = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(0,140,120)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_money_flow_chart = {
        {"text", K::Str, ""},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"zero-line-color", K::Color, "rgb(120,120,120)"},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_multi_symbol_chart = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_o_b_v_chart = {
        {"text", K::Str, ""},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_o_h_l_c_bar_chart = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_overlay_chart = {
        {"text", K::Str, ""},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_parallel_channel = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(0,120,200)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_pitchfork = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(120,60,180)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_price_label = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(0,120,200)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
    };
    static const std::vector<PropDef> phase4_stock_ratio_chart = {
        {"text", K::Str, ""},
        {"line-color", K::Color, "rgb(120,60,180)"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_rectangle = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(0,120,200)"},
        {"fill-color", K::Color, "rgb(200,220,255)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_relative_performance = {
        {"text", K::Str, ""},
        {"zero-line-color", K::Color, "rgb(180,180,180)"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_renko = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"auto-y", K::Bool, "true"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"brick-size", K::Double, "1", 0.01, 100000},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
        {"y-max", K::Double, "1", -1000000, 1000000},
        {"y-min", K::Double, "0", -1000000, 1000000},
    };
    static const std::vector<PropDef> phase4_stock_sector_comparison = {
        {"text", K::Str, ""},
        {"labels", K::Str, "Tech|Tech|Energy"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_spread_chart = {
        {"text", K::Str, ""},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"zero-line-color", K::Color, "rgb(120,120,120)"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_text_annotation = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(160,90,0)"},
        {"fill-color", K::Color, "rgb(255,248,200)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"text-color", K::Color, "rgb(20,20,20)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"annotation-text", K::Str, "Note"},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
    };
    static const std::vector<PropDef> phase4_stock_trendline = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_v_w_a_p = {
        {"text", K::Str, ""},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"vwap-color", K::Color, "rgb(230,126,34)"},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_vertical_line = {
        {"text", K::Str, ""},
        {"axis-color", K::Color, "rgb(150,150,150)"},
        {"candle-down-color", K::Color, "rgb(200,120,120)"},
        {"candle-up-color", K::Color, "rgb(120,190,120)"},
        {"color", K::Color, "rgb(120,60,180)"},
        {"grid-color", K::Color, "rgb(228,228,228)"},
        {"anchor-1-bar", K::Int, "0", 0, 100000},
        {"anchor-1-price", K::Double, "100", -1000000, 1000000},
        {"anchor-2-bar", K::Int, "10", 0, 100000},
        {"anchor-2-price", K::Double, "100", -1000000, 1000000},
        {"anchor-3-bar", K::Int, "20", 0, 100000},
        {"anchor-3-price", K::Double, "100", -1000000, 1000000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"axis-width", K::Int, "56", 0, 1000},
        {"line-width", K::Int, "2", 0, 100},
    };
    static const std::vector<PropDef> phase4_stock_volume_bars = {
        {"text", K::Str, ""},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_volume_candles = {
        {"text", K::Str, ""},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    static const std::vector<PropDef> phase4_stock_volume_profile = {
        {"text", K::Str, ""},
        {"line-color", K::Color, "rgb(0,100,200)"},
        {"poc-color", K::Color, "rgb(200,30,30)"},
        {"bins", K::Int, "20", 2, 100},
        {"symbol", K::Str, "SYM"},
        {"view-count", K::Double, "0", 0, 100000},
        {"view-first", K::Double, "0", 0, 100000},
    };
    // Dispatch: exact XFrame class names (Stock*/Inst*).
    if (type == "InstAnalogGauge") return phase4_inst_analog_gauge;
    if (type == "InstBarMeter") return phase4_inst_bar_meter;
    if (type == "InstBeacon") return phase4_inst_beacon;
    if (type == "InstBezel") return phase4_inst_bezel;
    if (type == "InstCircuitBreaker") return phase4_inst_circuit_breaker;
    if (type == "InstControlPanel") return phase4_inst_control_panel;
    if (type == "InstDigitalReadout") return phase4_inst_digital_readout;
    if (type == "InstEmergencyStop") return phase4_inst_emergency_stop;
    if (type == "InstFlowMeter") return phase4_inst_flow_meter;
    if (type == "InstHorizontalTankLevel") return phase4_inst_horizontal_tank_level;
    if (type == "InstKeySwitch") return phase4_inst_key_switch;
    if (type == "InstLampTestButton") return phase4_inst_lamp_test_button;
    if (type == "InstLedBlue") return phase4_inst_led_blue;
    if (type == "InstLedDigits1") return phase4_inst_led_digits1;
    if (type == "InstLedDigits2") return phase4_inst_led_digits2;
    if (type == "InstLedDigits3") return phase4_inst_led_digits3;
    if (type == "InstLedDigits4") return phase4_inst_led_digits4;
    if (type == "InstLedDigits5") return phase4_inst_led_digits5;
    if (type == "InstLedDigits6") return phase4_inst_led_digits6;
    if (type == "InstLedGreen") return phase4_inst_led_green;
    if (type == "InstLedRed") return phase4_inst_led_red;
    if (type == "InstLevelColumnGauge") return phase4_inst_level_column_gauge;
    if (type == "InstLevelTransmitter") return phase4_inst_level_transmitter;
    if (type == "InstManometer") return phase4_inst_manometer;
    if (type == "InstNameplate") return phase4_inst_nameplate;
    if (type == "InstNeedleEdgewise") return phase4_inst_needle_edgewise;
    if (type == "InstNeedleKnifeEdge") return phase4_inst_needle_knife_edge;
    if (type == "InstNeedleTapered") return phase4_inst_needle_tapered;
    if (type == "InstNeedleVu") return phase4_inst_needle_vu;
    if (type == "InstOpenChannelLevel") return phase4_inst_open_channel_level;
    if (type == "InstPanelLampAmber") return phase4_inst_panel_lamp_amber;
    if (type == "InstPanelLampBlue") return phase4_inst_panel_lamp_blue;
    if (type == "InstPanelLampGreen") return phase4_inst_panel_lamp_green;
    if (type == "InstPanelLampRed") return phase4_inst_panel_lamp_red;
    if (type == "InstPanelLampWhite") return phase4_inst_panel_lamp_white;
    if (type == "InstPanelPlate") return phase4_inst_panel_plate;
    if (type == "InstPressureGauge") return phase4_inst_pressure_gauge;
    if (type == "InstPushButton") return phase4_inst_push_button;
    if (type == "InstPushButtonLatching") return phase4_inst_push_button_latching;
    if (type == "InstRgbStatusLed") return phase4_inst_rgb_status_led;
    if (type == "InstRockerSwitch") return phase4_inst_rocker_switch;
    if (type == "InstRockerSwitchDouble") return phase4_inst_rocker_switch_double;
    if (type == "InstRockerSwitchIlluminated") return phase4_inst_rocker_switch_illuminated;
    if (type == "InstRotarySelector") return phase4_inst_rotary_selector;
    if (type == "InstSeg14Display1") return phase4_inst_seg14_display1;
    if (type == "InstSeg14Display2") return phase4_inst_seg14_display2;
    if (type == "InstSeg14Display3") return phase4_inst_seg14_display3;
    if (type == "InstSeg14Display4") return phase4_inst_seg14_display4;
    if (type == "InstSeg14Display5") return phase4_inst_seg14_display5;
    if (type == "InstSeg14Display6") return phase4_inst_seg14_display6;
    if (type == "InstSeg16Display1") return phase4_inst_seg16_display1;
    if (type == "InstSeg16Display2") return phase4_inst_seg16_display2;
    if (type == "InstSeg16Display3") return phase4_inst_seg16_display3;
    if (type == "InstSeg16Display4") return phase4_inst_seg16_display4;
    if (type == "InstSeg16Display5") return phase4_inst_seg16_display5;
    if (type == "InstSeg16Display6") return phase4_inst_seg16_display6;
    if (type == "InstSightGlassLevel") return phase4_inst_sight_glass_level;
    if (type == "InstSlideSwitch") return phase4_inst_slide_switch;
    if (type == "InstSphericalTankLevel") return phase4_inst_spherical_tank_level;
    if (type == "InstStackLight") return phase4_inst_stack_light;
    if (type == "InstTankLevelAlarms") return phase4_inst_tank_level_alarms;
    if (type == "InstTemperatureGauge") return phase4_inst_temperature_gauge;
    if (type == "InstToggleSwitch") return phase4_inst_toggle_switch;
    if (type == "InstToggleSwitchIlluminated") return phase4_inst_toggle_switch_illuminated;
    if (type == "InstVerticalTankLevel") return phase4_inst_vertical_tank_level;
    if (type == "InstVuMeter") return phase4_inst_vu_meter;
    if (type == "StockAccumulationDistribution") return phase4_stock_accumulation_distribution;
    if (type == "StockAreaChart") return phase4_stock_area_chart;
    if (type == "StockArrow") return phase4_stock_arrow;
    if (type == "StockBaselineChart") return phase4_stock_baseline_chart;
    if (type == "StockBrush") return phase4_stock_brush;
    if (type == "StockCandlestickChart") return phase4_stock_candlestick_chart;
    if (type == "StockCorrelationView") return phase4_stock_correlation_view;
    if (type == "StockEllipse") return phase4_stock_ellipse;
    if (type == "StockFibExtension") return phase4_stock_fib_extension;
    if (type == "StockFibRetracement") return phase4_stock_fib_retracement;
    if (type == "StockHeikinAshi") return phase4_stock_heikin_ashi;
    if (type == "StockHollowCandles") return phase4_stock_hollow_candles;
    if (type == "StockHorizontalLine") return phase4_stock_horizontal_line;
    if (type == "StockIndexedComparison") return phase4_stock_indexed_comparison;
    if (type == "StockLineChart") return phase4_stock_line_chart;
    if (type == "StockMeasureTool") return phase4_stock_measure_tool;
    if (type == "StockMoneyFlowChart") return phase4_stock_money_flow_chart;
    if (type == "StockMultiSymbolChart") return phase4_stock_multi_symbol_chart;
    if (type == "StockOBVChart") return phase4_stock_o_b_v_chart;
    if (type == "StockOHLCBarChart") return phase4_stock_o_h_l_c_bar_chart;
    if (type == "StockOverlayChart") return phase4_stock_overlay_chart;
    if (type == "StockParallelChannel") return phase4_stock_parallel_channel;
    if (type == "StockPitchfork") return phase4_stock_pitchfork;
    if (type == "StockPriceLabel") return phase4_stock_price_label;
    if (type == "StockRatioChart") return phase4_stock_ratio_chart;
    if (type == "StockRectangle") return phase4_stock_rectangle;
    if (type == "StockRelativePerformance") return phase4_stock_relative_performance;
    if (type == "StockRenko") return phase4_stock_renko;
    if (type == "StockSectorComparison") return phase4_stock_sector_comparison;
    if (type == "StockSpreadChart") return phase4_stock_spread_chart;
    if (type == "StockTextAnnotation") return phase4_stock_text_annotation;
    if (type == "StockTrendline") return phase4_stock_trendline;
    if (type == "StockVWAP") return phase4_stock_v_w_a_p;
    if (type == "StockVerticalLine") return phase4_stock_vertical_line;
    if (type == "StockVolumeBars") return phase4_stock_volume_bars;
    if (type == "StockVolumeCandles") return phase4_stock_volume_candles;
    if (type == "StockVolumeProfile") return phase4_stock_volume_profile;
    // Phase 4: StockChart is the candlestick chart (xframe_type_key maps
    // StockCandlestickChart -> StockChart), so its table is the legacy
    // data/indicator props PLUS the candlestick chart's own Phase 4
    // colours/params -- the same values as phase4_stock_candlestick_chart.
    // up/down defaults are the widget's real defaults (0,150,0)/(200,30,30);
    // the legacy (0,200,0)/(220,0,0) did not match the widget.
    static const std::vector<PropDef> stockchart = {
        {"data-file", K::Str, ""},
        {"up-color", K::Color, "rgb(0,150,0)"},
        {"down-color", K::Color, "rgb(200,30,30)"},
        {"max-candles", K::Int, "120", 1, 5000},
        {"indicators", K::Str, ""},
        {"scale-mode", K::Enum, "0", 0, 0, "Price|Percent",
         kScaleModeValues},
        {"compare-files", K::Str, ""},
        {"drawings", K::Str, ""},
        {"text", K::Str, ""},
        {"grid-color", K::Color, "rgb(225,225,225)"},
        {"axis-width", K::Int, "56", 0, 1000},
        {"axis-height", K::Int, "20", 0, 1000},
        {"view-first", K::Double, "0", 0, 100000},
        {"view-count", K::Double, "0", 0, 100000},
        {"auto-y", K::Bool, "true"},
        {"y-min", K::Double, "0", -1000000, 1000000},
        {"y-max", K::Double, "1", -1000000, 1000000},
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
