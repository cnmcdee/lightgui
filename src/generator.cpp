// LightGUI code generator — see generator.h.
//
// Step 4 of the unified XFrame-native canvas (Nov 29, 2026): the output
// is a self-contained C++ program that uses the XFrame library — NOT
// GTK. One file, main.cpp, opens the display, creates the top-level
// window, sets up the SStyle_Manager, constructs one lg::Holder<T> per
// placed widget (T is the XFrame class for the designer's palette type),
// applies the widget's properties through the getter/setter API, wires
// connected signals to stub handlers via the widgets' std::function
// callbacks, and runs an X event loop dispatching through lg::IWidget.
// A CMakeLists.txt + Makefile build it against the XFrame widget sources
// (LIGHTGUI_WIDGETS_DIR, default /usr/local/include/lightgui); a README.md
// documents the build.
//
// Why one file: the widget classes are header-only in widgets/, and the
// registry (widgets/common/registry.h) already includes all 547 of them,
// so main.cpp just includes the registry and uses lg::Holder<T> for
// uniform construction + IWidget dispatch. The generator itself must NOT
// include the registry: it is compiled into the GTK designer binary and
// the XFrame class names (GtkButton, GtkLabel, ...) collide with GTK's
// own typedefs in any TU that includes <gtk/gtk.h>.
// The generated code gets its widget list from the canvas: the designer
// snapshots placed widgets into the same Project/Widget model the old
// GTK generator took, so the generator interface is unchanged.

#include "generator.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <vector>

#include "events.h"

namespace fs = std::filesystem;

// ---------------------------------------------------------------- helpers

// Escape a string for a C++ string literal.
static std::string esc_c(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\%03o", c);
                    out += buf;
                } else {
                    out += (char)c;
                }
        }
    }
    return out;
}

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Split on one separator, trimming each part, dropping empties.
static std::vector<std::string> split_on(char sep, const std::string& spec) {
    std::vector<std::string> out;
    size_t start = 0;
    for (size_t i = 0; i <= spec.size(); ++i) {
        if (i == spec.size() || spec[i] == sep) {
            std::string one = trim(spec.substr(start, i - start));
            if (!one.empty()) out.push_back(one);
            start = i + 1;
        }
    }
    return out;
}

// Format a stored double for a C++ literal ("0" would pass an int, so
// make sure a '.' or exponent is present).
static std::string fmt_double(const std::string& v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%g", std::atof(v.c_str()));
    std::string s = buf;
    if (s.find_first_of(".eEnN") == std::string::npos) s += ".0";
    return s;
}

static std::string prop_or(const Widget& w, const std::string& name,
                           const std::string& dflt) {
    auto it = w.props.find(name);
    return it == w.props.end() ? dflt : it->second;
}

static bool prop_bool(const Widget& w, const std::string& name, bool dflt) {
    auto it = w.props.find(name);
    if (it == w.props.end()) return dflt;
    return it->second == "true" || it->second == "1";
}

static int prop_int(const Widget& w, const std::string& name, int dflt) {
    auto it = w.props.find(name);
    if (it == w.props.end()) return dflt;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return dflt;
    }
}

// Parse a designer colour: "#rrggbb", "#rgb", "rgb(r,g,b)", or a basic
// colour name. The designer canonicalises Color props to rgb(...), but
// loaded .fdj files may carry the other forms.
static bool parse_color(const std::string& v, int& r, int& g, int& b) {
    std::string s = trim(v);
    if (s.empty()) return false;
    static const std::map<std::string, std::tuple<int, int, int>> kNamed = {
        {"black", {0, 0, 0}},     {"white", {255, 255, 255}},
        {"red", {255, 0, 0}},     {"green", {0, 128, 0}},
        {"blue", {0, 0, 255}},    {"yellow", {255, 255, 0}},
        {"cyan", {0, 255, 255}},  {"magenta", {255, 0, 255}},
        {"gray", {128, 128, 128}}, {"grey", {128, 128, 128}},
        {"orange", {255, 165, 0}}, {"purple", {128, 0, 128}},
    };
    std::string low = s;
    for (char& c : low) c = (char)std::tolower((unsigned char)c);
    auto ni = kNamed.find(low);
    if (ni != kNamed.end()) {
        std::tie(r, g, b) = ni->second;
        return true;
    }
    if (s[0] == '#') {
        std::string h = s.substr(1);
        if (h.size() == 3) h = {h[0], h[0], h[1], h[1], h[2], h[2]};
        if (h.size() != 6) return false;
        try {
            r = std::stoi(h.substr(0, 2), nullptr, 16);
            g = std::stoi(h.substr(2, 2), nullptr, 16);
            b = std::stoi(h.substr(4, 2), nullptr, 16);
        } catch (...) {
            return false;
        }
        return true;
    }
    if (low.rfind("rgb(", 0) == 0 && s.back() == ')') {
        std::string inner = s.substr(4, s.size() - 5);
        std::vector<std::string> parts = split_on(',', inner);
        if (parts.size() < 3) return false;
        try {
            r = std::stoi(parts[0]);
            g = std::stoi(parts[1]);
            b = std::stoi(parts[2]);
        } catch (...) {
            return false;
        }
        return true;
    }
    return false;
}

// "r, g, b" for a *_rgb(...) call, or "" when the prop is absent/unparsable.
static std::string prop_rgb_args(const Widget& w, const std::string& name) {
    auto it = w.props.find(name);
    if (it == w.props.end()) return "";
    int r = 0, g = 0, b = 0;
    if (!parse_color(it->second, r, g, b)) return "";
    return std::to_string(r) + ", " + std::to_string(g) + ", " +
           std::to_string(b);
}

static std::string sanitize_class(const std::string& raw) {
    std::string out;
    for (char c : raw)
        if (std::isalnum((unsigned char)c) || c == '_') out += c;
    if (out.empty()) out = "MyWindow";
    if (std::isdigit((unsigned char)out[0])) out = "W" + out;
    return out;
}

// Widget name -> C++ identifier (names are already Button_001-style, but
// loaded projects could carry anything).
static std::string sanitize_ident(const std::string& raw) {
    std::string out;
    for (char c : raw)
        if (std::isalnum((unsigned char)c) || c == '_') out += c;
    if (out.empty()) out = "widget";
    if (std::isdigit((unsigned char)out[0])) out = "w_" + out;
    return out;
}

// Identifier fragment from a label ("Save As" -> "save_as").
static std::string id_part(const std::string& label) {
    std::string out;
    for (unsigned char c : label) {
        if (std::isalnum(c))
            out += (char)std::tolower(c);
        else if (!out.empty() && out.back() != '_')
            out += '_';
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    return out.empty() ? "item" : out;
}

// Signal name -> identifier fragment ("value-changed" -> "value_changed").
static std::string sig_part(const std::string& signal) {
    std::string out = signal;
    for (char& c : out)
        if (!std::isalnum((unsigned char)c)) c = '_';
    return out;
}

// ---------------------------------------------------------------- menus

struct MenuDef {
    std::string label;
    std::vector<std::string> items;
};

// Parse the designer's menu spec: one "Label: Item | Item | -" per line.
static std::vector<MenuDef> parse_menus(const std::string& spec) {
    std::vector<MenuDef> out;
    std::istringstream in(spec);
    std::string line;
    while (std::getline(in, line)) {
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        MenuDef m;
        m.label = trim(line.substr(0, colon));
        if (m.label.empty()) continue;
        std::istringstream items(line.substr(colon + 1));
        std::string item;
        while (std::getline(items, item, '|')) {
            item = trim(item);
            if (!item.empty()) m.items.push_back(item);
        }
        out.push_back(m);
    }
    return out;
}

// ------------------------------------------------------- type -> XFrame class
//
// One row per designer palette type. `fill` names the setter the
// generated code uses for the common background prop, or "" when the
// class has no such setter (then a per-widget style clone carries the
// colour instead — see emit_widget_styles). `srgb` marks setters taking
// Srgb{r, g, b} rather than (r, g, b) ints. The setter names below were
// verified against widgets/components/<Cls>/<Cls>.h (getter/setter pass,
// Nov 29 2026); only setters that exist on that class are named, so the
// generated code always compiles.
//
// Foreground (`text`) is ALWAYS "" — it rides the per-widget style.
// The widgets' set_text_color_rgb only affects the DISABLED text (every
// draw() gates it on !enabled_; MenuBar/TreeView/ListView use it for
// selected/hot rows), while the enabled text colour comes from the
// style — verified by rendering Nov 30 2026 (a label with
// set_text_color_rgb(0,0,255) still drew black text). The one exception
// in the other direction: ComboBox fill is "" too, because
// set_fill_color_rgb colours only the dropdown list, not the main field.

struct XFrameMap {
    const char* key;    // designer palette type key (model.h kTypes)
    const char* cls;    // XFrame class (widgets/common/registry.h)
    const char* fill;   // background setter, "" = none (use a style)
    const char* text;   // foreground setter, "" = none (use a style)
    bool fill_srgb;     // fill setter takes Srgb, not (r, g, b)
    bool text_srgb;
};

static const XFrameMap kXFrameMap[] = {
    {"Button", "GtkButton", "", "", false, false},
    {"Label", "GtkLabel", "set_fill_color_rgb", "", false, false},
    {"Entry", "GtkEntry", "set_fill_color_rgb", "", false, false},
    {"Checkbutton", "GtkCheckButton", "", "", false, false},
    {"Radiobutton", "GtkRadioButton", "", "", false, false},
    {"Frame", "GtkFrame", "", "", false, false},
    {"Combobox", "GtkComboBoxText", "", "", false, false},
    {"Listbox", "GtkListBox", "set_frame_background_color_rgb", "", false, false},
    {"Menubutton", "GtkMenuButton", "", "", false, false},
    {"Canvas", "GtkDrawingArea", "", "", false, false},
    {"Scale", "GtkScale", "", "", false, false},
    {"Scrollbar", "GtkScrollbar", "", "", false, false},
    {"Text", "GtkTextView", "set_fill_color_rgb", "", false, false},
    {"Toplevel", "GtkWindow", "", "", false, false},
    {"Spreadsheet", "XSpreadsheet", "set_white_color_rgb", "", false, false},
    {"StockChart", "StockCandlestickChart", "set_bg_color", "", true, false},
    {"Memo", "TMemo", "set_fill_color_rgb", "", false, false},
    {"GroupBox", "GtkFrame", "", "", false, false},
    {"Panel", "GtkFrame", "", "", false, false},
    {"Image", "GtkImage", "", "", false, false},
    {"Shape", "GtkDrawingArea", "", "", false, false},
    {"Notebook", "GtkNotebook", "", "", false, false},
    {"ScrollBox", "GtkScrolledWindow", "set_viewport_background_color_rgb", "", false, false},
    {"Splitter", "GtkPaned", "", "", false, false},
    {"StatusBar", "GtkStatusbar", "", "", false, false},
    {"ToolBar", "GtkToolbar", "", "", false, false},
    {"MenuBar", "GtkMenuBar", "", "", false, false},
    {"SpinEdit", "GtkSpinButton", "set_fill_color_rgb", "", false, false},
    {"TrackBar", "GtkScale", "", "", false, false},
    {"ProgressBar", "GtkProgressBar", "", "", false, false},
    {"DateTimePicker", "GtkCalendar", "", "", false, false},
    {"ColorBox", "GtkColorButton", "", "", false, false},
    {"ListView", "GtkListView", "", "", false, false},
    {"TreeView", "GtkTreeView", "", "", false, false},
    {"StringGrid", "XSpreadsheet", "set_white_color_rgb", "", false, false},
    {"Plot", "XGraph", "set_white_color_rgb", "", false, false},
};

static const XFrameMap* find_map(const std::string& key) {
    for (const XFrameMap& m : kXFrameMap)
        if (key == m.key) return &m;
    return nullptr;
}

// A plausible XFrame class name straight from an XFrame-only .fdj
// (step 5): Capitalised identifier, e.g. GtkButton, StockLineChart,
// TMemo, XGraph. Anything else is not a widget class.
// Namespace-qualify a widget class name for use as a C++ type. Most
// classes are in the global namespace, but 165 of the 547 (all indicator
// classes whose names start with Ind, e.g. IndADX) live in namespace
// xframe:: — the exact set below is taken from the registry's own
// create_widget() (widgets/common/registry.h, Nov 30 2026), which is
// the same spelling the generated main.cpp's Holder<T> must use. The
// Ind* prefix alone does NOT decide it: 85 Ind* classes (IndAPO,
// IndAcceleratorOscillator, ...) are global. Without the qualifier the
// generated code fails with "IndADX was not declared in this scope".
static const char* kXFrameNsClasses[] = {
    "IndADX", "IndADXR", "IndALMA", "IndATR", "IndAccumulationDistributionLine", "IndAccumulativeSwingIndex",
    "IndAlligatorJaw", "IndAlligatorLips", "IndAlligatorTeeth", "IndAnchoredVWAP", "IndAroonDown", "IndAroonOscillator",
    "IndAroonUp", "IndAutocorrelation", "IndBollingerBands", "IndBollingerBandwidth", "IndBollingerPercentB", "IndCamarillaPivotPoints",
    "IndChaikinMoneyFlow", "IndChaikinOscillator", "IndChaikinVolatility", "IndChandeKrollStop", "IndChandelierExit", "IndChandelierExitLong",
    "IndChandelierExitShort", "IndChikouSpan", "IndCloseVolatility", "IndCorrelation", "IndCovariance", "IndCumulativeVolumeDelta",
    "IndDEMA", "IndDPO", "IndDX", "IndDemandIndex", "IndDominantCyclePeriod", "IndDonchianChannels",
    "IndDonchianLower", "IndDonchianMiddle", "IndDonchianUpper", "IndEMA", "IndEaseOfMovement", "IndEfficiencyRatio",
    "IndEhlersDecycler", "IndEhlersSuperSmoother", "IndEhlersTrendline", "IndElderRayBear", "IndElderRayBull", "IndElderSafeZone",
    "IndFAMA", "IndFRAMA", "IndFibonacciPivotPoints", "IndFractalDimension", "IndFractalDimensionIndex", "IndFractalDown",
    "IndFractalUp", "IndGarmanKlassVolatility", "IndGatorOscillator", "IndGaussianMA", "IndGopalakrishnanRangeIndex", "IndGuppyMMA",
    "IndHMA", "IndHalfTrend", "IndHighLowRange", "IndHistoricalVolatility", "IndHurstExponent", "IndIntradayIntensityIndex",
    "IndKAMA", "IndKeltnerBandwidth", "IndKeltnerChannels", "IndKijunSen", "IndKlingerVolumeOscillator", "IndKurtosis",
    "IndLSMA", "IndLinReg", "IndLinRegAngle", "IndLinRegIntercept", "IndLinRegSlope", "IndLinearRegressionForecast",
    "IndLinearRegressionIntercept", "IndLinearRegressionSlope", "IndMAEnvelopeLower", "IndMAEnvelopeUpper", "IndMAMA", "IndMassIndex",
    "IndMcGinley", "IndMedianMA", "IndMedianPrice", "IndMinusDI", "IndMoneyFlowIndex", "IndMoneyFlowVolume",
    "IndMovingAverageRibbon", "IndNATR", "IndNegativeVolumeIndex", "IndOBV", "IndPSAR", "IndParkinsonVolatility",
    "IndPercentageVolumeOscillator", "IndPercentileRank", "IndPivotPoint", "IndPlusDI", "IndPositiveVolumeIndex", "IndQStick",
    "IndRMA", "IndRSquared", "IndRWIHigh", "IndRWILow", "IndRegressionChannel", "IndRelativeVolatilityIndex",
    "IndRelativeVolume", "IndRogersSatchellVolatility", "IndSMA", "IndSMMA", "IndSSLChannel", "IndSenkouSpanA",
    "IndSenkouSpanB", "IndShannonEntropy", "IndSineWMA", "IndSkewness", "IndStandardError", "IndStandardPivotPoints",
    "IndStdDev", "IndSupertrend", "IndSwingIndex", "IndT3", "IndTEMA", "IndTRIMA",
    "IndTRIX", "IndTSF", "IndTSMA", "IndTTMSqueeze", "IndTenkanSen", "IndTrendIntensityIndex",
    "IndTrueRange", "IndTwiggsMoneyFlow", "IndTypicalPrice", "IndUTBot", "IndUlcerIndex", "IndUpDownRatio",
    "IndUpDownVolumeRatio", "IndVHF", "IndVIDYA", "IndVWAP", "IndVWAPBands", "IndVWEMA",
    "IndVWMA", "IndVariance", "IndVolatilityRatio", "IndVolatilityStop", "IndVolumeAverage", "IndVolumeDelta",
    "IndVolumeOscillator", "IndVolumePriceTrend", "IndVolumeRateOfChange", "IndVolumeWeightedMovingAverage", "IndVolumeZoneOscillator", "IndVortex",
    "IndWMA", "IndWeightedClose", "IndWilderVolatilitySystem", "IndWildersMA", "IndWoodiePivotPoints", "IndYangZhangVolatility",
    "IndZLEMA", "IndZScore", "IndZigZag",
};
static std::string qualified_class(const std::string& cls) {
    if (std::binary_search(std::begin(kXFrameNsClasses),
                           std::end(kXFrameNsClasses), cls))
        return "xframe::" + cls;
    return cls;
}

static bool looks_like_class(const std::string& key) {
    if (key.empty() || !std::isupper((unsigned char)key[0])) return false;
    for (char c : key)
        if (!std::isalnum((unsigned char)c) && c != '_') return false;
    return true;
}

// ------------------------------------------------------- per-widget styles
//
// Colours the widget class cannot take directly (no fill/text setter)
// and the Inspector border props ride on a per-widget style cloned from
// the default: add_style_ex(<var>_style, fill, outline, line, text,
// radius, linewidth, font) + set_style_name. This is the same mechanism
// the canvas uses for borders (SStyle_Manager::add_border_style).

struct StyleSpec {
    bool needed = false;
    int fill_r = 225, fill_g = 225, fill_b = 225;
    int line_r = 60, line_g = 60, line_b = 60;
    int text_r = 20, text_g = 20, text_b = 20;
    int radius = 6;
    int linewidth = 1;
};

static StyleSpec style_for(const Widget& w, const XFrameMap& m) {
    StyleSpec s;
    int r = 0, g = 0, b = 0;
    bool has_bg = w.props.count("background") &&
                  parse_color(prop_or(w, "background", ""), r, g, b);
    bool has_fg = w.props.count("foreground") &&
                  parse_color(prop_or(w, "foreground", ""), r, g, b);
    int bw = prop_int(w, "border-width", 0);
    int br = prop_int(w, "border-radius", 0);
    bool has_bc = w.props.count("border-color") &&
                  parse_color(prop_or(w, "border-color", ""), r, g, b);
    s.needed = (has_bg && !m.fill[0]) || (has_fg && !m.text[0]) ||
               bw > 0 || br > 0 || has_bc;
    if (!s.needed) return s;
    if (has_bg && !m.fill[0]) {
        parse_color(prop_or(w, "background", ""), s.fill_r, s.fill_g, s.fill_b);
    }
    if (has_fg && !m.text[0]) {
        parse_color(prop_or(w, "foreground", ""), s.text_r, s.text_g, s.text_b);
    }
    if (has_bc) {
        parse_color(prop_or(w, "border-color", ""), s.line_r, s.line_g, s.line_b);
    }
    if (br > 0) s.radius = br;
    if (bw > 0) s.linewidth = bw;
    return s;
}

static void emit_widget_styles(std::ostringstream& o,
                               const std::vector<Widget>& widgets) {
    for (const Widget& w : widgets) {
        const XFrameMap* m = find_map(w.type);
        XFrameMap direct;
        if (!m && looks_like_class(w.type)) {
            direct = XFrameMap{w.type.c_str(), w.type.c_str(),
                               "", "", false, false};
            m = &direct;
        }
        if (!m) continue;
        StyleSpec s = style_for(w, *m);
        if (!s.needed) continue;
        std::string var = sanitize_ident(w.name);
        o << "    styles.add_style_ex(\"" << var << "_style\", Srgb{"
          << s.fill_r << ", " << s.fill_g << ", " << s.fill_b
          << "}, Srgb{120, 120, 120}, Srgb{" << s.line_r << ", " << s.line_g
          << ", " << s.line_b << "}, Srgb{" << s.text_r << ", " << s.text_g
          << ", " << s.text_b << "}, " << s.radius << ", " << s.linewidth
          << ", \"-misc-fixed-medium-r-normal--13-*\");\n";
    }
}

// ------------------------------------------------------- widget properties
//
// One setter call per designer prop, but ONLY where the mapped XFrame
// class has that setter (verified against the widget headers). A prop
// with no setter on the class is left out — the generated code must
// compile for every design, and a wrong guess would not. Unmapped
// design data is noted in a comment where the loss is visible
// (Shape/Canvas/Plot/StockChart), and in the generated README.

static void emit_color_call(std::ostringstream& o, const std::string& var,
                            const std::string& setter, bool srgb,
                            const std::string& rgb_args) {
    if (srgb) {
        o << "    " << var << ".w." << setter << "(Srgb{" << rgb_args
          << "});\n";
    } else {
        o << "    " << var << ".w." << setter << "(" << rgb_args << ");\n";
    }
}

// Recursive GtkTreeView::Node aggregate: "Root/Leaf" ->
// GtkTreeView::Node{{"Root"}, {GtkTreeView::Node{{"Leaf"}, {}, true}}, true}
static std::string tree_node_expr(const std::vector<std::string>& segs,
                                  size_t i) {
    std::ostringstream o;
    o << "GtkTreeView::Node{{\"" << esc_c(segs[i]) << "\"}, {";
    if (i + 1 < segs.size()) o << tree_node_expr(segs, i + 1);
    o << "}, true}";
    return o.str();
}

static void emit_widget_props(std::ostringstream& o, const Widget& w,
                              const XFrameMap& m, const std::string& var) {
    const std::string& t = w.type;
    auto has = [&](const std::string& n) {
        return w.props.count(n) && !w.props.at(n).empty();
    };

    // Text / label first: the designer seeds label-ish props with the
    // widget name, so set_text(label) reproduces what the designer shows.
    if (t == "Frame" || t == "GroupBox" || t == "Panel") {
        if (has("label"))
            o << "    " << var << ".w.set_label(\"" << esc_c(prop_or(w, "label", ""))
              << "\");\n";
    } else if (t == "StatusBar") {
        if (has("text"))
            o << "    " << var << ".w.set_text(\"" << esc_c(prop_or(w, "text", ""))
              << "\");\n";
    } else if (has("label")) {
        o << "    " << var << ".w.set_text(\"" << esc_c(prop_or(w, "label", ""))
          << "\");\n";
    } else if (has("text")) {
        o << "    " << var << ".w.set_text(\"" << esc_c(prop_or(w, "text", ""))
          << "\");\n";
    }

    if (t == "Label") {
        if (w.props.count("xalign"))
            o << "    " << var << ".w.set_xalign("
              << fmt_double(prop_or(w, "xalign", "0.5")) << ");\n";
        if (w.props.count("yalign"))
            o << "    " << var << ".w.set_yalign("
              << fmt_double(prop_or(w, "yalign", "0.5")) << ");\n";
        if (w.props.count("wrap"))
            o << "    " << var << ".w.set_wrap("
              << (prop_bool(w, "wrap", false) ? "true" : "false") << ");\n";
        if (w.props.count("selectable"))
            o << "    " << var << ".w.set_selectable("
              << (prop_bool(w, "selectable", false) ? "true" : "false")
              << ");\n";
    } else if (t == "Entry") {
        if (has("placeholder-text"))
            o << "    " << var << ".w.set_placeholder_text(\""
              << esc_c(prop_or(w, "placeholder-text", "")) << "\");\n";
        if (w.props.count("max-length"))
            o << "    " << var << ".w.set_max_length("
              << prop_int(w, "max-length", 0) << ");\n";
        if (w.props.count("editable"))
            o << "    " << var << ".w.set_editable("
              << (prop_bool(w, "editable", true) ? "true" : "false")
              << ");\n";
    } else if (t == "Checkbutton") {
        if (w.props.count("active"))
            o << "    " << var << ".w.set_active("
              << (prop_bool(w, "active", false) ? "true" : "false") << ");\n";
        if (w.props.count("inconsistent"))
            o << "    " << var << ".w.set_inconsistent("
              << (prop_bool(w, "inconsistent", false) ? "true" : "false")
              << ");\n";
    } else if (t == "Radiobutton") {
        if (w.props.count("active"))
            o << "    " << var << ".w.set_active("
              << (prop_bool(w, "active", false) ? "true" : "false") << ");\n";
    } else if (t == "Combobox") {
        if (has("items"))
            for (const std::string& item : split_on('|', prop_or(w, "items", "")))
                o << "    " << var << ".w.append_text(\"" << esc_c(item)
                  << "\");\n";
        if (w.props.count("active"))
            o << "    " << var << ".w.set_active("
              << prop_int(w, "active", 0) << ");\n";
    } else if (t == "Listbox") {
        if (has("items"))
            for (const std::string& item : split_on('|', prop_or(w, "items", "")))
                o << "    " << var << ".w.add_row(\"" << esc_c(item) << "\");\n";
    } else if (t == "Scale") {
        if (w.props.count("value"))
            o << "    " << var << ".w.set_value("
              << fmt_double(prop_or(w, "value", "0")) << ");\n";
        if (w.props.count("draw-value"))
            o << "    " << var << ".w.set_draw_value("
              << (prop_bool(w, "draw-value", true) ? "true" : "false")
              << ");\n";
    } else if (t == "Scrollbar") {
        if (w.props.count("upper"))
            o << "    " << var << ".w.set_upper("
              << fmt_double(prop_or(w, "upper", "100")) << ");\n";
        if (w.props.count("page-size"))
            o << "    " << var << ".w.set_page_size("
              << fmt_double(prop_or(w, "page-size", "10")) << ");\n";
        if (w.props.count("step-increment"))
            o << "    " << var << ".w.set_step("
              << fmt_double(prop_or(w, "step-increment", "1")) << ");\n";
        if (w.props.count("value"))
            o << "    " << var << ".w.set_value("
              << fmt_double(prop_or(w, "value", "0")) << ");\n";
    } else if (t == "Text") {
        if (w.props.count("editable"))
            o << "    " << var << ".w.set_editable("
              << (prop_bool(w, "editable", true) ? "true" : "false")
              << ");\n";
        if (w.props.count("wrap-mode"))
            o << "    " << var << ".w.set_wrap_mode("
              << (prop_int(w, "wrap-mode", 0) != 0 ? "true" : "false")
              << ");\n";
    } else if (t == "Memo") {
        if (w.props.count("wrap-mode"))
            o << "    " << var << ".w.set_wordwrap("
              << (prop_int(w, "wrap-mode", 0) != 0 ? "true" : "false")
              << ");\n";
    } else if (t == "Notebook") {
        if (has("pages"))
            for (const std::string& page : split_on('|', prop_or(w, "pages", "")))
                o << "    " << var << ".w.append_page(\"" << esc_c(page)
                  << "\");\n";
        if (w.props.count("page"))
            o << "    " << var << ".w.set_current_page("
              << prop_int(w, "page", 0) << ");\n";
    } else if (t == "Splitter") {
        if (w.props.count("position"))
            o << "    " << var << ".w.set_position("
              << prop_int(w, "position", 100) << ");\n";
        if (w.props.count("orientation"))
            o << "    " << var << ".w.set_orientation("
              << prop_int(w, "orientation", 0) << ");\n";
    } else if (t == "ToolBar") {
        if (has("items")) {
            o << "    " << var << ".w.set_items({";
            bool first = true;
            for (const std::string& item : split_on('|', prop_or(w, "items", ""))) {
                if (!first) o << ", ";
                first = false;
                o << "\"" << esc_c(item) << "\"";
            }
            o << "});\n";
        }
    } else if (t == "MenuBar") {
        if (has("menus")) {
            o << "    " << var << ".w.set_items({";
            bool first = true;
            for (const std::string& item : split_on('|', prop_or(w, "menus", ""))) {
                if (!first) o << ", ";
                first = false;
                o << "\"" << esc_c(item) << "\"";
            }
            o << "});\n";
        }
    } else if (t == "SpinEdit") {
        int lo = prop_int(w, "minimum", 0);
        int hi = prop_int(w, "maximum", 100);
        if (w.props.count("minimum") || w.props.count("maximum"))
            o << "    " << var << ".w.set_range(" << fmt_double(std::to_string(lo))
              << ", " << fmt_double(std::to_string(hi)) << ");\n";
        if (w.props.count("step"))
            o << "    " << var << ".w.set_increments("
              << fmt_double(prop_or(w, "step", "1")) << ", 10.0);\n";
        if (w.props.count("value"))
            o << "    " << var << ".w.set_value("
              << fmt_double(prop_or(w, "value", "0")) << ");\n";
        if (w.props.count("digits"))
            o << "    " << var << ".w.set_digits("
              << prop_int(w, "digits", 0) << ");\n";
        if (w.props.count("wrap"))
            o << "    " << var << ".w.set_wrap("
              << (prop_bool(w, "wrap", false) ? "true" : "false") << ");\n";
    } else if (t == "TrackBar") {
        int lo = prop_int(w, "minimum", 0);
        int hi = prop_int(w, "maximum", 100);
        if (w.props.count("minimum") || w.props.count("maximum"))
            o << "    " << var << ".w.set_range(" << fmt_double(std::to_string(lo))
              << ", " << fmt_double(std::to_string(hi)) << ");\n";
        if (w.props.count("step"))
            o << "    " << var << ".w.set_step("
              << fmt_double(prop_or(w, "step", "1")) << ");\n";
        if (w.props.count("value"))
            o << "    " << var << ".w.set_value("
              << fmt_double(prop_or(w, "value", "0")) << ");\n";
        if (w.props.count("draw-value"))
            o << "    " << var << ".w.set_draw_value("
              << (prop_bool(w, "draw-value", true) ? "true" : "false")
              << ");\n";
        if (w.props.count("orientation"))
            o << "    " << var << ".w.set_orientation_vertical("
              << (prop_int(w, "orientation", 0) != 0 ? "true" : "false")
              << ");\n";
    } else if (t == "ProgressBar") {
        if (w.props.count("fraction"))
            o << "    " << var << ".w.set_fraction("
              << fmt_double(prop_or(w, "fraction", "0")) << ");\n";
        if (w.props.count("show-text"))
            o << "    " << var << ".w.set_show_text("
              << (prop_bool(w, "show-text", false) ? "true" : "false")
              << ");\n";
    } else if (t == "DateTimePicker") {
        if (has("date")) {
            int y = 0, mo = 0, d = 0;
            if (std::sscanf(prop_or(w, "date", "").c_str(), "%d-%d-%d",
                            &y, &mo, &d) == 3)
                o << "    " << var << ".w.set_date(" << y << ", " << mo << ", "
                  << d << ");\n";
        }
        if (w.props.count("show-heading"))
            o << "    " << var << ".w.set_show_heading("
              << (prop_bool(w, "show-heading", true) ? "true" : "false")
              << ");\n";
        if (w.props.count("show-day-names"))
            o << "    " << var << ".w.set_show_day_names("
              << (prop_bool(w, "show-day-names", true) ? "true" : "false")
              << ");\n";
    } else if (t == "ColorBox") {
        std::string rgb = prop_rgb_args(w, "color");
        if (!rgb.empty()) emit_color_call(o, var, "set_color_rgb", false, rgb);
    } else if (t == "ListView") {
        if (has("items"))
            for (const std::string& row : split_on(';', prop_or(w, "items", "")))
                o << "    " << var << ".w.add_item(\"" << esc_c(row) << "\");\n";
    } else if (t == "TreeView") {
        if (has("items")) {
            std::vector<std::string> roots;
            for (const std::string& path : split_on(';', prop_or(w, "items", ""))) {
                std::vector<std::string> segs = split_on('/', path);
                if (!segs.empty()) roots.push_back(tree_node_expr(segs, 0));
            }
            o << "    " << var << ".w.set_roots({";
            bool first = true;
            for (const std::string& r : roots) {
                if (!first) o << ", ";
                first = false;
                o << r;
            }
            o << "});\n";
        }
    } else if (t == "Spreadsheet" || t == "StringGrid") {
        int cols = prop_int(w, "columns", 4);
        int rows = prop_int(w, "rows", 5);
        if (w.props.count("columns") || w.props.count("rows"))
            o << "    " << var << ".w.set_size(" << cols << ", " << rows
              << ");\n";
    } else if (t == "Toplevel") {
        if (has("title"))
            o << "    " << var << ".w.set_title(\"" << esc_c(prop_or(w, "title", ""))
              << "\");\n";
        else
            o << "    " << var << ".w.set_title(\"" << esc_c(w.name) << "\");\n";
        if (w.props.count("resizable"))
            o << "    " << var << ".w.set_resizable("
              << (prop_bool(w, "resizable", true) ? "true" : "false")
              << ");\n";
    } else if (t == "Image") {
        if (has("file"))
            o << "    " << var << ".w.set_filename(\""
              << esc_c(prop_or(w, "file", "")) << "\");\n";
        if (w.props.count("pixel-size"))
            o << "    " << var << ".w.set_pixel_size("
              << prop_int(w, "pixel-size", -1) << ");\n";
    } else if (t == "StockChart") {
        // StockCandlestickChart draws its seeded preview series; the old
        // GTK chart's CSV/indicator/drawing engine has no counterpart in
        // the XFrame widget API, so the design data is recorded here for
        // hand-wiring instead of silently dropped.
        std::string up = prop_rgb_args(w, "up-color");
        std::string down = prop_rgb_args(w, "down-color");
        if (!up.empty()) emit_color_call(o, var, "set_up_color", true, up);
        if (!down.empty())
            emit_color_call(o, var, "set_down_color", true, down);
        if (has("data-file") || has("indicators") || has("drawings") ||
            has("compare-files") || w.props.count("scale-mode")) {
            o << "    // NOTE: StockChart design data not representable "
                 "through the StockCandlestickChart API:\n";
            if (has("data-file"))
                o << "    //   data-file: \"" << esc_c(prop_or(w, "data-file", ""))
                  << "\"\n";
            if (has("indicators"))
                o << "    //   indicators: \"" << esc_c(prop_or(w, "indicators", ""))
                  << "\"\n";
            if (has("drawings"))
                o << "    //   drawings: \"" << esc_c(prop_or(w, "drawings", ""))
                  << "\"\n";
            if (has("compare-files"))
                o << "    //   compare-files: \""
                  << esc_c(prop_or(w, "compare-files", "")) << "\"\n";
            if (w.props.count("scale-mode"))
                o << "    //   scale-mode: " << prop_or(w, "scale-mode", "0")
                  << " (0 = price, 1 = percent)\n";
        }
    } else if (t == "Shape") {
        o << "    // NOTE: Shape (\""
          << esc_c(prop_or(w, "shape", "0"))
          << "\", fill \"" << esc_c(prop_or(w, "fill-color", ""))
          << "\") has no XFrame counterpart; drawn as a plain area.\n";
    } else if (t == "Canvas") {
        o << "    // NOTE: Canvas has no XFrame counterpart; drawn as a "
             "plain area.\n";
    } else if (t == "Plot") {
        o << "    // NOTE: Plot line colour \""
          << esc_c(prop_or(w, "line-color", ""))
          << "\" is not representable through the XGraph API.\n";
    }

    // Common background / foreground: direct setter where the class has
    // one, otherwise the per-widget style clone (emitted above).
    if (m.fill[0]) {
        std::string rgb = prop_rgb_args(w, "background");
        if (!rgb.empty()) emit_color_call(o, var, m.fill, m.fill_srgb, rgb);
    }
    if (m.text[0]) {
        std::string rgb = prop_rgb_args(w, "foreground");
        if (!rgb.empty()) emit_color_call(o, var, m.text, m.text_srgb, rgb);
    }
    if (style_for(w, m).needed)
        o << "    " << var << ".w.set_style_name(\"" << var << "_style\");\n";
}

// ------------------------------------------------------- event handlers
//
// A connected GTK signal becomes a stub handler plus a wiring line that
// assigns the mapped XFrame widget's std::function callback. The stub
// prints the same "EVENT <Widget> <signal>" trace the old generator's
// stubs printed, so behaviour stays observable. Signals with no XFrame
// callback on the class (e.g. row-activated) still get their stub —
// kept for hand-wiring — with a NOTE and no wiring line. Builtin draw
// events are skipped: the widget already draws itself.

static std::string stub_name(const Widget& w, const std::string& signal) {
    return "on_" + sanitize_ident(w.name) + "_" + sig_part(signal);
}

// The XFrame callback member for (type, signal), or "" when the class
// has none. `lambda_params` is the callback's parameter list for the
// wiring lambda; `pass_args` is what the lambda forwards to the stub.
static std::string event_callback(const std::string& type,
                                  const std::string& signal,
                                  std::string& lambda_params,
                                  std::string& pass_args) {
    lambda_params = "";
    pass_args = "";
    if (signal == "clicked") return "on_click";
    if (signal == "toggled") {
        lambda_params = "bool";
        return "on_toggled";
    }
    if (signal == "changed") {
        if (type == "Memo") return "on_change";
        if (type == "Spreadsheet") {
            lambda_params = "int col, int row";
            pass_args = "col, row";
            return "on_cell_change";
        }
        return "on_changed";
    }
    if (signal == "activate") return "on_activate";
    if (signal == "value-changed") {
        if (type == "SpinEdit") lambda_params = "double";
        return "on_value_changed";
    }
    if (signal == "row-selected") {
        lambda_params = "int";
        return "on_row_selected";
    }
    if (signal == "switch-page") {
        lambda_params = "int";
        return "on_page_changed";
    }
    if (signal == "day-selected") return "on_day_selected";
    if (signal == "month-changed") return "on_month_changed";
    if (signal == "color-set") {
        lambda_params = "Srgb";
        return "on_color_set";
    }
    if (signal == "cursor-changed") return "on_selection_changed";
    if (signal == "delete-event") return "on_close";
    return "";
}

// Stub function definitions for one widget's connected signals.
static void emit_event_stubs(std::ostringstream& o, const Widget& w) {
    for (const std::string& sig : w.signals) {
        const EventDef* d = find_event(w.type, sig);
        if (!d || d->builtin) continue;
        if (d->kind == EventKind::ItemClicked) {
            for (const std::string& item :
                 split_on('|', prop_or(w, "items", "New|Open|Save"))) {
                std::string stub = "on_" + sanitize_ident(w.name) +
                                   "_clicked_" + id_part(item);
                o << "void " << stub << "() {\n"
                  << "    std::printf(\"EVENT " << esc_c(w.name) << " clicked "
                  << esc_c(item) << "\\n\");\n}\n\n";
            }
            continue;
        }
        if (d->kind == EventKind::ItemActivate) {
            for (const std::string& menu :
                 split_on('|', prop_or(w, "menus", "File|Edit|Help"))) {
                std::string stub = "on_" + sanitize_ident(w.name) +
                                   "_activate_" + id_part(menu);
                o << "void " << stub << "() {\n"
                  << "    std::printf(\"EVENT " << esc_c(w.name) << " activate "
                  << esc_c(menu) << "\\n\");\n}\n\n";
            }
            continue;
        }
        std::string stub = stub_name(w, sig);
        o << "void " << stub << "(";
        if (w.type == "Spreadsheet" && sig == "changed")
            o << "int col, int row";
        o << ") {\n"
          << "    std::printf(\"EVENT " << esc_c(w.name) << " " << esc_c(sig);
        if (w.type == "Spreadsheet" && sig == "changed")
            o << " col=%d row=%d\\n\", col, row";
        else
            o << "\\n\"";
        o << ");\n}\n\n";
    }
}

// Wiring lines for one widget's connected signals (after construction).
static void emit_event_wiring(std::ostringstream& o, const Widget& w,
                              const std::string& var) {
    for (const std::string& sig : w.signals) {
        const EventDef* d = find_event(w.type, sig);
        if (!d || d->builtin) continue;
        if (d->kind == EventKind::ItemClicked) {
            std::vector<std::string> items =
                split_on('|', prop_or(w, "items", "New|Open|Save"));
            o << "    " << var << ".w.on_activate = [](int index) {\n"
              << "        switch (index) {\n";
            for (size_t i = 0; i < items.size(); ++i)
                o << "            case " << i << ": on_"
                  << sanitize_ident(w.name) << "_clicked_"
                  << id_part(items[i]) << "(); break;\n";
            o << "            default: break;\n"
              << "        }\n"
              << "    };\n";
            continue;
        }
        if (d->kind == EventKind::ItemActivate) {
            std::vector<std::string> menus =
                split_on('|', prop_or(w, "menus", "File|Edit|Help"));
            o << "    " << var << ".w.on_activate = [](int menu, int item) {\n"
              << "        (void)item;\n"
              << "        switch (menu) {\n";
            for (size_t i = 0; i < menus.size(); ++i)
                o << "            case " << i << ": on_"
                  << sanitize_ident(w.name) << "_activate_"
                  << id_part(menus[i]) << "(); break;\n";
            o << "            default: break;\n"
              << "        }\n"
              << "    };\n";
            continue;
        }
        std::string params, args;
        std::string cb = event_callback(w.type, sig, params, args);
        if (cb.empty()) {
            o << "    // NOTE: no XFrame callback for \"" << sig
              << "\" on this widget; " << stub_name(w, sig)
              << " is kept for hand-wiring.\n";
            continue;
        }
        std::string stub = stub_name(w, sig);
        o << "    " << var << ".w." << cb << " = [";
        o << "](" << params << ") { " << stub << "(" << args << "); };\n";
    }
}

// ------------------------------------------------------- main.cpp emitter

static std::string emit_main_cpp(const Project& project,
                                 const std::vector<Widget>& widgets) {
    std::string cls = sanitize_class(project.class_name);
    std::vector<MenuDef> menus = parse_menus(project.menubar);
    const int menubar_h = menus.empty() ? 0 : 28;
    int win_w = project.win_width > 0 ? project.win_width : 800;
    int win_h = project.win_height > 0 ? project.win_height : 600;

    // Resolve every widget to its XFrame class first; unmapped types
    // are skipped with a comment (generation still succeeds).
    struct Resolved {
        const Widget* w;
        XFrameMap m;
        std::string var;
    };
    std::vector<Resolved> resolved;
    std::vector<std::string> skipped;
    for (const Widget& w : widgets) {
        const XFrameMap* m = find_map(w.type);
        if (m) {
            resolved.push_back(Resolved{&w, *m, sanitize_ident(w.name)});
        } else if (looks_like_class(w.type)) {
            XFrameMap direct{w.type.c_str(), w.type.c_str(),
                             "", "", false, false};
            resolved.push_back(Resolved{&w, direct, sanitize_ident(w.name)});
        } else {
            skipped.push_back(w.name + " (type \"" + w.type + "\")");
        }
    }

    std::ostringstream o;
    o << "// Generated by LightGUI (C++/XFrame) — step 4, unified canvas.\n"
      << "// A plain X11/XFrame program: no GTK. Build with the generated\n"
      << "// CMakeLists.txt (cmake -S . -B build && cmake --build build)\n"
      << "// or the generated Makefile (make). Both need the XFrame widget\n"
      << "// sources; see LIGHTGUI_WIDGETS_DIR in CMakeLists.txt / Makefile.\n"
      << "//\n"
      << "// The window is \"" << esc_c(project.title) << "\" (" << win_w
      << "x" << win_h << ") with " << resolved.size() << " widget(s)";
    if (!skipped.empty()) {
        o << "; skipped (no XFrame class):";
        for (const std::string& s : skipped) o << " " << s << ";";
    }
    o << ".\n\n"
      << "#include \"common/registry.h\"\n\n"
      << "#include <X11/Xlib.h>\n"
      << "#include <X11/Xutil.h>\n\n"
      << "#include <cstdio>\n"
      << "#include <cstdlib>\n"
      << "#include <memory>\n"
      << "#include <string>\n"
      << "#include <vector>\n\n";
    // alloc_rgb is only emitted when the window background needs it;
    // otherwise it would warn as unused under -Wall -Wextra.
    int bg_r = 0, bg_g = 0, bg_b = 0;
    bool has_bg = parse_color(project.background, bg_r, bg_g, bg_b);
    if (has_bg) {
        o << "// Allocate an RGB colour on the default colormap.\n"
          << "static unsigned long alloc_rgb(Display* display, int screen,\n"
          << "                             int r, int g, int b) {\n"
          << "    XColor c;\n"
          << "    c.red = (unsigned short)(r << 8);\n"
          << "    c.green = (unsigned short)(g << 8);\n"
          << "    c.blue = (unsigned short)(b << 8);\n"
          << "    if (XAllocColor(display, DefaultColormap(display, screen), &c))\n"
          << "        return c.pixel;\n"
          << "    return WhitePixel(display, screen);\n"
          << "}\n\n";
    }

    // Event handler stubs (free functions; wired to the widgets below).
    for (const Resolved& r : resolved) emit_event_stubs(o, *r.w);
    if (!menus.empty()) {
        for (const MenuDef& m : menus) {
            o << "void on_menubar_activate_" << id_part(m.label) << "() {\n"
              << "    std::printf(\"EVENT menubar " << esc_c(m.label)
              << "\\n\");\n}\n\n";
        }
    }

    o << "int main() {\n"
      << "    Display* display = XOpenDisplay(nullptr);\n"
      << "    if (!display) { std::fprintf(stderr, \"cannot open display\\n\"); return 1; }\n"
      << "    int screen = DefaultScreen(display);\n"
      << "    Window root = RootWindow(display, screen);\n";
    o << "    Window window = XCreateSimpleWindow(display, root, 100, 100, "
      << win_w << ", " << win_h << ", 1, BlackPixel(display, screen), ";
    if (has_bg)
        o << "alloc_rgb(display, screen, " << bg_r << ", " << bg_g << ", "
          << bg_b << ")";
    else
        o << "WhitePixel(display, screen)";
    o << ");\n"
      << "    XStoreName(display, window, \"" << esc_c(project.title)
      << "\");\n"
      << "    XSelectInput(display, window, ExposureMask | KeyPressMask | "
         "StructureNotifyMask | ButtonPressMask | ButtonReleaseMask | "
         "PointerMotionMask);\n"
      << "    Atom delete_window = XInternAtom(display, \"WM_DELETE_WINDOW\", False);\n"
      << "    XSetWMProtocols(display, window, &delete_window, 1);\n"
      << "    XMapWindow(display, window);\n"
      << "    GC gc = DefaultGC(display, screen);\n"
      << "    SStyle_Manager styles(display, window, screen, gc);\n"
      << "    styles.add_style_ex(\"default\", Srgb{225, 225, 225}, "
         "Srgb{120, 120, 120}, Srgb{60, 60, 60}, Srgb{20, 20, 20}, 6, 1, "
         "\"-misc-fixed-medium-r-normal--13-*\");\n"
      << "    styles.add_style_ex(\"dark\", Srgb{45, 45, 48}, "
         "Srgb{20, 20, 22}, Srgb{200, 200, 200}, Srgb{240, 240, 240}, 6, 1, "
         "\"-misc-fixed-medium-r-normal--13-*\");\n"
      << "    styles.set_active_style_byName(\"default\");\n";
    emit_widget_styles(o, widgets);

    // Project menu bar (if any): a GtkMenuBar across the top; placed
    // widgets shift down by its height, as in the old GTK window
    // (menu bar packed above the fixed area).
    if (!menus.empty()) {
        o << "    lg::Holder<GtkMenuBar> menubar(display, screen, window, gc, "
             "&styles, 0, 0, " << win_w << ", " << menubar_h << ");\n";
        for (const MenuDef& m : menus) {
            o << "    menubar.w.add_item(\"" << esc_c(m.label) << "\", {";
            bool first = true;
            for (const std::string& item : m.items) {
                if (item == "-") continue;  // separator: no XFrame equivalent
                if (!first) o << ", ";
                first = false;
                o << "\"" << esc_c(item) << "\"";
            }
            o << "});\n";
        }
        o << "    menubar.w.on_activate = [](int menu, int item) {\n"
          << "        (void)item;\n"
          << "        switch (menu) {\n";
        for (size_t i = 0; i < menus.size(); ++i)
            o << "            case " << i << ": on_menubar_activate_"
              << id_part(menus[i].label) << "(); break;\n";
        o << "            default: break;\n"
          << "        }\n"
          << "    };\n";
    }

    // Widgets, in design order (later = on top for event dispatch).
    for (const Resolved& r : resolved) {
        const Widget& w = *r.w;
        o << "    lg::Holder<" << qualified_class(r.m.cls) << "> " << r.var
          << "(display, screen, window, gc, &styles, " << w.x << ", "
          << (w.y + menubar_h) << ", " << w.width << ", " << w.height
          << ");\n";
        emit_widget_props(o, w, r.m, r.var);
        emit_event_wiring(o, w, r.var);
    }

    o << "    std::vector<lg::IWidget*> widgets = {";
    bool first = true;
    if (!menus.empty()) {
        o << " &menubar";
        first = false;
    }
    for (const Resolved& r : resolved) {
        if (!first) o << ",";
        first = false;
        o << " &" << r.var;
    }
    o << " };\n"
      << "    auto redraw_all = [&]() {\n"
      << "        XClearWindow(display, window);\n"
      << "        for (lg::IWidget* wd : widgets) wd->draw();\n"
      << "        XFlush(display);\n"
      << "    };\n"
      << "    redraw_all();\n"
      << "    bool running = true;\n"
      << "    while (running) {\n"
      << "        XEvent event;\n"
      << "        XNextEvent(display, &event);\n"
      << "        bool handled = false;\n"
      << "        switch (event.type) {\n"
      << "            case Expose:\n"
      << "                handled = true;\n"
      << "                break;\n"
      << "            case ButtonPress:\n"
      << "                // Topmost widget first (reverse design order).\n"
      << "                for (auto it = widgets.rbegin(); it != widgets.rend(); ++it) {\n"
      << "                    if ((*it)->contains(event.xbutton.x, event.xbutton.y)) {\n"
      << "                        handled = (*it)->on_button_press(event.xbutton.x, event.xbutton.y, event.xbutton.button);\n"
      << "                        break;\n"
      << "                    }\n"
      << "                }\n"
      << "                break;\n"
      << "            case ButtonRelease:\n"
      << "                for (lg::IWidget* wd : widgets)\n"
      << "                    handled = wd->on_button_release(event.xbutton.x, event.xbutton.y, event.xbutton.button) || handled;\n"
      << "                break;\n"
      << "            case MotionNotify:\n"
      << "                for (lg::IWidget* wd : widgets)\n"
      << "                    handled = wd->on_motion(event.xmotion.x, event.xmotion.y) || handled;\n"
      << "                break;\n"
      << "            case KeyPress: {\n"
      << "                char buffer[32];\n"
      << "                KeySym key = 0;\n"
      << "                int n = XLookupString(&event.xkey, buffer, (int)sizeof(buffer) - 1, &key, nullptr);\n"
      << "                buffer[n] = 0;\n"
      << "                for (lg::IWidget* wd : widgets)\n"
      << "                    handled = wd->on_key(key, buffer) || handled;\n"
      << "                break;\n"
      << "            }\n"
      << "            case ConfigureNotify:\n"
      << "                handled = true;\n"
      << "                break;\n"
      << "            case ClientMessage:\n"
      << "                if ((Atom)event.xclient.data.l[0] == delete_window)\n"
      << "                    running = false;\n"
      << "                break;\n"
      << "            default:\n"
      << "                break;\n"
      << "        }\n"
      << "        if (handled) redraw_all();\n"
      << "    }\n"
      << "    XCloseDisplay(display);\n"
      << "    return 0;\n"
      << "}\n";
    return o.str();
}

// ------------------------------------------------------- build files

static std::string emit_cmake_lists(const std::string& cls) {
    std::ostringstream o;
    o << "# Generated by LightGUI (C++/XFrame).\n"
      << "# Build: cmake -S . -B build && cmake --build build\n"
      << "# The XFrame widget headers live in the installed location; point at\n"
      << "# them with -DLIGHTGUI_WIDGETS_DIR=<path> if they are not at the\n"
      << "# default below.\n"
      << "cmake_minimum_required(VERSION 3.20)\n"
      << "project(" << cls << " CXX)\n"
      << "set(CMAKE_CXX_STANDARD 17)\n"
      << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n"
      << "set(LIGHTGUI_WIDGETS_DIR \"/usr/local/include/lightgui\" CACHE PATH "
         "\"LightGUI XFrame widget sources (widgets/common/registry.h)\")\n"
      << "if(NOT EXISTS \"${LIGHTGUI_WIDGETS_DIR}/common/registry.h\")\n"
      << "  message(FATAL_ERROR \"XFrame widget sources not found at "
         "${LIGHTGUI_WIDGETS_DIR} - pass "
         "-DLIGHTGUI_WIDGETS_DIR=<lightgui-repo>/widgets\")\n"
      << "endif()\n"
      << "find_package(X11 REQUIRED)\n"
      << "add_executable(app main.cpp)\n"
      << "target_include_directories(app PRIVATE ${LIGHTGUI_WIDGETS_DIR})\n"
      << "target_link_libraries(app PRIVATE X11::X11)\n";
    return o.str();
}

static std::string emit_makefile() {
    std::ostringstream o;
    o << "# Generated by LightGUI (C++/XFrame).\n"
      << "# Build: make [WIDGETS_DIR=<installed-headers>]\n"
      << "CXX ?= g++\n"
      << "CXXFLAGS ?= -O2 -Wall -std=c++17\n"
      << "WIDGETS_DIR ?= /usr/local/include/lightgui\n"
      << "X11FLAGS := $(shell pkg-config --cflags x11)\n"
      << "X11LIBS := $(shell pkg-config --libs x11)\n\n"
      << "app: main.cpp\n"
      << "\t$(CXX) $(CXXFLAGS) -I$(WIDGETS_DIR) $(X11FLAGS) -o $@ main.cpp $(X11LIBS)\n\n"
      << "clean:\n"
      << "\trm -f app\n\n"
      << ".PHONY: clean\n";
    return o.str();
}

static std::string emit_readme(const Project& project,
                               const std::vector<Widget>& widgets) {
    std::ostringstream o;
    o << "# " << project.title << "\n\n"
      << "Generated by LightGUI (C++/XFrame) — a plain X11/XFrame program, no GTK.\n\n"
      << "## Build\n\n"
      << "```sh\n"
      << "cmake -S . -B build && cmake --build build   # or: make\n"
      << "```\n\n"
      << "Both need the XFrame widget sources from the LightGUI repo\n"
      << "(`widgets/common/registry.h`). Default location is\n"
      << "`/usr/local/include/lightgui`; override with\n"
      << "`-DLIGHTGUI_WIDGETS_DIR=<path>` (CMake) or\n"
      << "`make WIDGETS_DIR=<path>`.\n\n"
      << "## Run\n\n"
      << "```sh\n"
      << "./build/app   # or: ./app\n"
      << "```\n\n"
      << "Close the window (or its close button) to quit.\n\n"
      << "## Contents\n\n"
      << "- `main.cpp` — the whole app: display/window setup, styles, one\n"
      << "  `lg::Holder<T>` per widget, property setup, event stubs, X event loop.\n"
      << "- `CMakeLists.txt`, `Makefile` — build it.\n\n"
      << "## Notes\n\n"
      << "- Widgets: " << widgets.size() << " placed. Each is constructed\n"
      << "  as its XFrame class (e.g. `GtkButton`) with the geometry and\n"
      << "  properties from the design; colours and state use the widgets'\n"
      << "  getter/setter API where one exists, otherwise a per-widget\n"
      << "  style clone.\n"
      << "- A few designer props have no setter on the mapped XFrame class\n"
      << "  (e.g. `digits` on a scale, `inverted`, tooltip text) and are\n"
      << "  left out; visible losses (Shape, Canvas, Plot line colour,\n"
      << "  StockChart CSV/indicators) are noted in comments in `main.cpp`.\n"
      << "- Connected signals are wired to the widgets' `std::function`\n"
      << "  callbacks; each stub prints `EVENT <Widget> <signal>`.\n";
    return o.str();
}

// ---------------------------------------------------------------- driver

static bool write_file(const fs::path& path, const std::string& content,
                       GenResult& r) {
    std::ofstream f(path);
    if (!f) {
        r.error = "cannot write " + path.string();
        return false;
    }
    f << content;
    if (!f) {
        r.error = "write failed for " + path.string();
        return false;
    }
    r.files.push_back(path.string());
    return true;
}

GenResult generate_project(const Project& project,
                           const std::vector<Widget>& widgets,
                           const std::string& out_dir) {
    GenResult r;
    std::error_code ec;
    fs::create_directories(out_dir, ec);
    if (ec) {
        r.error = "cannot create " + out_dir + ": " + ec.message();
        return r;
    }
    std::string cls = sanitize_class(project.class_name);
    fs::path dir(out_dir);
    if (!write_file(dir / "main.cpp", emit_main_cpp(project, widgets), r))
        return r;
    if (!write_file(dir / "CMakeLists.txt", emit_cmake_lists(cls), r))
        return r;
    if (!write_file(dir / "Makefile", emit_makefile(), r)) return r;
    if (!write_file(dir / "README.md", emit_readme(project, widgets), r))
        return r;
    r.ok = true;
    return r;
}
