#pragma once

#include "core/xframe_core.h"
#include "../InstData.h"

#include <cmath>
#include <functional>
#include <string>

// InstEmergencyStop - Mushroom emergency stop: press once and it latches in (stopped). A second press does nothing; twist (right-click) or the R key resets it.
// Attribution: XFrame.
class InstEmergencyStop {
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
    bool latched_ = false;

    // Getter/setter pass (Group D): draw colours/state exposed as properties.
    // Defaults preserve the original rendering.
    Srgb white_color_ = {255, 255, 255};
    Srgb dark_color_ = {40, 40, 40};
    Srgb amber_color_ = {255, 176, 0};
    Srgb red_color_ = {200, 30, 30};
    Srgb redlit_color_ = {255, 70, 60};
    Srgb surround_color_ = {255, 220, 0};
public:
    std::function<void()> on_click;
    InstEmergencyStop(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles,
        int x, int y, int width, int height) {
        display_ = display; screen_ = screen; window_ = window; gc_ = gc; styles_ = styles;
        x1_ = x; y1_ = y; x2_ = x + width; y2_ = y + height;
        name_ = "InstEmergencyStop"; text_ = "E-STOP";
    }
    ~InstEmergencyStop() {}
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
    void reset() { if (latched_) { latched_ = false; if (on_click) on_click(); } }
    bool is_on() { return latched_; }
    xframe::InstSwitchState get_state() { return latched_ ? xframe::InstSwitchState::Tripped : xframe::InstSwitchState::Off; }

    // Exposed draw colours/state (Group D getter/setter pass).
    Srgb get_white_color() const { return white_color_; }
    void set_white_color(Srgb c) { white_color_ = c; }
    Srgb get_dark_color() const { return dark_color_; }
    void set_dark_color(Srgb c) { dark_color_ = c; }
    Srgb get_amber_color() const { return amber_color_; }
    void set_amber_color(Srgb c) { amber_color_ = c; }
    Srgb get_red_color() const { return red_color_; }
    void set_red_color(Srgb c) { red_color_ = c; }
    Srgb get_redlit_color() const { return redlit_color_; }
    void set_redlit_color(Srgb c) { redlit_color_ = c; }
    Srgb get_surround_color() const { return surround_color_; }
    void set_surround_color(Srgb c) { surround_color_ = c; }
    void set_on(bool v) { latched_ = v; }
    void draw() {
        if (!visible_) return;
        SStyle st = style();
        unsigned long white = styles_->get_color_rgb(white_color_.r, white_color_.g, white_color_.b);
        unsigned long dark = styles_->get_color_rgb(dark_color_.r, dark_color_.g, dark_color_.b);
        unsigned long amber = styles_->get_color_rgb(amber_color_.r, amber_color_.g, amber_color_.b);
        unsigned long red = styles_->get_color_rgb(red_color_.r, red_color_.g, red_color_.b);
        unsigned long redlit = styles_->get_color_rgb(redlit_color_.r, redlit_color_.g, redlit_color_.b);
        XSetForeground(display_, gc_, white);
        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());
        int cx = (x1_ + x2_) / 2;
        int cy = (y1_ + y2_) / 2;
        int r = 110;
        int dy = latched_ ? 22 : 0;
        XSetForeground(display_, gc_, styles_->get_color_rgb(surround_color_.r, surround_color_.g, surround_color_.b));
        XFillRectangle(display_, window_, gc_, cx - r - 26, cy - r - 26 + dy, 2 * r + 52, 2 * r + 52);
        XSetForeground(display_, gc_, dark);
        XDrawRectangle(display_, window_, gc_, cx - r - 26, cy - r - 26 + dy, 2 * r + 52, 2 * r + 52);
        XSetForeground(display_, gc_, red);
        XFillArc(display_, window_, gc_, cx - r, cy - r + dy, 2 * r, 2 * r, 0, 360 * 64);
        XSetForeground(display_, gc_, redlit);
        XFillArc(display_, window_, gc_, cx - r + 18, cy - r + 18 + dy, 2 * r - 36, 2 * r - 36, 0, 180 * 64);
        XSetForeground(display_, gc_, dark);
        XDrawArc(display_, window_, gc_, cx - r, cy - r + dy, 2 * r, 2 * r, 0, 360 * 64);
        xf::draw_text_centered(display_, window_, gc_, st, cx - r, cy - 12 + dy, cx + r, cy + 12 + dy, latched_ ? "STOPPED" : "E-STOP");
        xf::draw_text_centered(display_, window_, gc_, st, x1_, y2_ - 28, x2_, y2_ - 6, text_);
        XSetForeground(display_, gc_, st.lineColor_);
        XDrawRectangle(display_, window_, gc_, x1_, y1_, width(), height());
        if (focused_) {
            XSetForeground(display_, gc_, amber);
            XDrawRectangle(display_, window_, gc_, x1_ + 2, y1_ + 2, width() - 5, height() - 5);
        }
        XFlush(display_);
    }
    bool on_button_press(int x, int y, unsigned int button) {
        if (!contains(x, y) || !enabled_) return false;
        focused_ = true;
        if (button == 1) {
            if (!latched_) { pressed_ = true; latched_ = true; if (on_click) on_click(); }
            return true;
        }
        if (button == 3) { reset(); return true; }
        return false;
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
        if (key == XK_r || key == XK_R) { reset(); return true; }
        return false;
    }

};
