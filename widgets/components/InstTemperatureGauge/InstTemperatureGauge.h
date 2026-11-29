#pragma once

#include "core/xframe_core.h"
#include "../InstData.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

// InstTemperatureGauge - temperature dial in degrees C with a red zone above 150 C.
// Attribution: XFrame.
class InstTemperatureGauge {
private:
    Display* display_;
    int screen_;
    Window window_;
    GC gc_;
    SStyle_Manager* styles_;
    int x1_, y1_, x2_, y2_;
    std::string name_;
    std::string text_;
    std::string style_name_;
    bool visible_ = true;
    bool enabled_ = true;
    bool focused_ = false;
    bool hover_ = false;
    bool pressed_ = false;
    double min_ = -20;
    double max_ = 200;
    double value_ = 85.0;

    // Getter/setter pass (Group D): draw colours/state exposed as properties.
    // Defaults preserve the original rendering.
    Srgb white_color_ = {255, 255, 255};
    Srgb face_color_ = {245, 245, 240};
    Srgb ink_color_ = {40, 40, 40};
    Srgb red_color_ = {200, 30, 30};
    int needle_line_width_ = 3;
public:
    InstTemperatureGauge(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles,
        int x, int y, int width, int height, double value = 85.0) {
        display_ = display; screen_ = screen; window_ = window; gc_ = gc; styles_ = styles;
        x1_ = x; y1_ = y; x2_ = x + width; y2_ = y + height;
        name_ = "InstTemperatureGauge"; text_ = "Temperature";
        value_ = value;

    }
    ~InstTemperatureGauge() {}
    void set_bounds(int x, int y, int width, int height) { x1_ = x; y1_ = y; x2_ = x + width; y2_ = y + height; }
    int width() { return x2_ - x1_; }
    int height() { return y2_ - y1_; }
    bool contains(int x, int y) { return visible_ && x >= x1_ && x <= x2_ && y >= y1_ && y <= y2_; }
    void set_visible(bool v) { visible_ = v; }
    bool get_visible() { return visible_; }
    void set_enabled(bool e) { enabled_ = e; }
    bool get_enabled() { return enabled_; }
    void set_style_name(std::string s) { style_name_ = s; }
    void set_text(std::string t) { text_ = t; }
    std::string get_text() { return text_; }
    SStyle style() { SStyle s = styles_->resolve(style_name_); XFontStruct* bf = xframe::inst_bold_font(display_); if (bf) s.font_ = bf; return s; }
    std::function<void()> on_click;
    void set_value(double v) { value_ = std::max(min_, std::min(max_, v)); }
    double get_value() const { return value_; }
    void set_range(double lo, double hi) { if (hi > lo) { min_ = lo; max_ = hi; set_value(value_); } }
    double min_value() const { return min_; }
    double max_value() const { return max_; }
    double fraction() const { return (max_ > min_) ? (value_ - min_) / (max_ - min_) : 0.0; }

    static std::string fmt(double v, int prec = 0) {
        std::ostringstream oss; oss.precision(prec); oss << std::fixed << v;
        return oss.str();
    }
    // Exposed draw colours/state (Group D getter/setter pass).
    Srgb get_white_color() const { return white_color_; }
    void set_white_color(Srgb c) { white_color_ = c; }
    Srgb get_face_color() const { return face_color_; }
    void set_face_color(Srgb c) { face_color_ = c; }
    Srgb get_ink_color() const { return ink_color_; }
    void set_ink_color(Srgb c) { ink_color_ = c; }
    Srgb get_red_color() const { return red_color_; }
    void set_red_color(Srgb c) { red_color_ = c; }
    int get_needle_line_width() const { return needle_line_width_; }
    void set_needle_line_width(int w) { needle_line_width_ = w; }
    void draw() {
        if (!visible_) return;
        SStyle st = style();
        unsigned long white = styles_->get_color_rgb(white_color_.r, white_color_.g, white_color_.b);
        unsigned long face = styles_->get_color_rgb(face_color_.r, face_color_.g, face_color_.b);
        unsigned long ink = styles_->get_color_rgb(ink_color_.r, ink_color_.g, ink_color_.b);
        unsigned long red = styles_->get_color_rgb(red_color_.r, red_color_.g, red_color_.b);
        XSetForeground(display_, gc_, white);
        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());
        int cx = (x1_ + x2_) / 2;
        int cy = (y1_ + y2_) / 2;
        int r = std::min(width(), height()) / 2 - 10;
        XSetForeground(display_, gc_, face);
        XFillArc(display_, window_, gc_, cx - r, cy - r, 2 * r, 2 * r, 0, 360 * 64);
        XSetForeground(display_, gc_, ink);
        XDrawArc(display_, window_, gc_, cx - r, cy - r, 2 * r, 2 * r, 0, 360 * 64);
        const double pi = 3.141592653589793;
        for (int i = 0; i <= 10; ++i) {
            double f = i / 10.0;
            double ang = (225.0 - 270.0 * f) * pi / 180.0;
            int tx1 = cx + (int)((r - 4) * std::cos(ang));
            int ty1 = cy - (int)((r - 4) * std::sin(ang));
            int tx2 = cx + (int)((r - 12) * std::cos(ang));
            int ty2 = cy - (int)((r - 12) * std::sin(ang));
            XSetForeground(display_, gc_, (f >= 0.7727) ? red : ink);
            XDrawLine(display_, window_, gc_, tx1, ty1, tx2, ty2);
            if (i % 2 == 0) {
                std::string lab = fmt(min_ + f * (max_ - min_));
                int tw = xf::text_width(st, lab);
                int lx = cx + (int)((r - 26) * std::cos(ang)) - tw / 2;
                int ly = cy - (int)((r - 26) * std::sin(ang)) + 4;
                xf::draw_text_at(display_, window_, gc_, st, lx, ly, lab);
            }
        }
        double nang = (225.0 - 270.0 * fraction()) * pi / 180.0;
        int nx = cx + (int)((r - 14) * std::cos(nang));
        int ny = cy - (int)((r - 14) * std::sin(nang));
        XSetLineAttributes(display_, gc_, needle_line_width_, LineSolid, CapRound, JoinMiter);
        XSetForeground(display_, gc_, red);
        XDrawLine(display_, window_, gc_, cx, cy, nx, ny);
        XSetLineAttributes(display_, gc_, 1, LineSolid, CapButt, JoinMiter);
        XSetForeground(display_, gc_, ink);
        XFillArc(display_, window_, gc_, cx - 5, cy - 5, 10, 10, 0, 360 * 64);
        std::string val = fmt(value_) + " C";
        int vw = xf::text_width(st, val);
        xf::draw_text_at(display_, window_, gc_, st, cx - vw / 2, cy + r - 16, val);
        int tw2 = xf::text_width(st, text_);
        xf::draw_text_at(display_, window_, gc_, st, cx - tw2 / 2, y1_ + 16, text_);

        XSetForeground(display_, gc_, st.lineColor_);
        XDrawRectangle(display_, window_, gc_, x1_, y1_, width(), height());
        XFlush(display_);
    }
    bool on_button_press(int x, int y, unsigned int button) {
        if (!contains(x, y) || !enabled_) return false;
        (void)button;
        focused_ = true; pressed_ = true;

        if (on_click) on_click();
        return true;
    }
    bool on_button_release(int x, int y, unsigned int button) {
        (void)x; (void)y;
        if (button == 1 && pressed_) { pressed_ = false; return true; }
        return false;
    }
    bool on_motion(int x, int y) {
        hover_ = contains(x, y);
        return hover_;
    }
    bool on_key(KeySym key, const char* str) {
        (void)str;
        (void)key;
        if (!focused_ || !enabled_) return false;
        double step = (max_ - min_) * 0.05;
        switch (key) {
        case XK_Left: case XK_Down: set_value(value_ - step); return true;
        case XK_Right: case XK_Up: set_value(value_ + step); return true;
        case XK_Home: set_value((min_ + max_) / 2.0); return true;
        }

        return false;
    }
};
