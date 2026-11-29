#pragma once

#include "core/xframe_core.h"
#include "../InstData.h"

#include <cmath>
#include <functional>
#include <string>

// InstRockerSwitchDouble - DPDT centre-off rocker: click the top half for up/on, the bottom half for down, the same half again (or the middle) for centre/off.
// Attribution: XFrame.
class InstRockerSwitchDouble {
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
    int pos_ = 0;

    // Getter/setter pass (Group D): draw colours/state exposed as properties.
    // Defaults preserve the original rendering.
    Srgb white_color_ = {255, 255, 255};
    Srgb bezel_color_ = {38, 38, 42};
    Srgb rocker_color_ = {190, 190, 195};
    Srgb dark_color_ = {40, 40, 40};
    Srgb amber_color_ = {255, 176, 0};
    Srgb green_color_ = {0, 180, 0};
    Srgb red_color_ = {200, 30, 30};
public:
    std::function<void()> on_click;
    InstRockerSwitchDouble(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles,
        int x, int y, int width, int height) {
        display_ = display; screen_ = screen; window_ = window; gc_ = gc; styles_ = styles;
        x1_ = x; y1_ = y; x2_ = x + width; y2_ = y + height;
        name_ = "InstRockerSwitchDouble"; text_ = "DPDT Rocker";
    }
    ~InstRockerSwitchDouble() {}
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
    void cycle(int x, int y) {
        int cy = (y1_ + y2_) / 2;
        int want = 0;
        if (x >= 0 && y >= 0) want = (y < cy - 40) ? 1 : (y > cy + 40) ? -1 : 0;
        else want = (pos_ == 0) ? 1 : 0;
        int next = (want == pos_) ? 0 : want;
        if (next != pos_) { pos_ = next; if (on_click) on_click(); }
    }
    void step(int d) {
        int next = pos_ + d;
        if (next > 1) next = 1;
        if (next < -1) next = -1;
        if (next != pos_) { pos_ = next; if (on_click) on_click(); }
    }
    int get_position() { return pos_; }
    void set_position(int p) { if (p > 1) p = 1; if (p < -1) p = -1; if (p != pos_) { pos_ = p; if (on_click) on_click(); } }
    bool is_on() { return pos_ != 0; }
    xframe::InstSwitchState get_state() {
        return pos_ > 0 ? xframe::InstSwitchState::On : (pos_ < 0 ? xframe::InstSwitchState::Tripped : xframe::InstSwitchState::Off);
    }

    // Exposed draw colours/state (Group D getter/setter pass).
    Srgb get_white_color() const { return white_color_; }
    void set_white_color(Srgb c) { white_color_ = c; }
    Srgb get_bezel_color() const { return bezel_color_; }
    void set_bezel_color(Srgb c) { bezel_color_ = c; }
    Srgb get_rocker_color() const { return rocker_color_; }
    void set_rocker_color(Srgb c) { rocker_color_ = c; }
    Srgb get_dark_color() const { return dark_color_; }
    void set_dark_color(Srgb c) { dark_color_ = c; }
    Srgb get_amber_color() const { return amber_color_; }
    void set_amber_color(Srgb c) { amber_color_ = c; }
    Srgb get_green_color() const { return green_color_; }
    void set_green_color(Srgb c) { green_color_ = c; }
    Srgb get_red_color() const { return red_color_; }
    void set_red_color(Srgb c) { red_color_ = c; }
    void draw() {
        if (!visible_) return;
        SStyle st = style();
        unsigned long white = styles_->get_color_rgb(white_color_.r, white_color_.g, white_color_.b);
        unsigned long bezel = styles_->get_color_rgb(bezel_color_.r, bezel_color_.g, bezel_color_.b);
        unsigned long rocker = styles_->get_color_rgb(rocker_color_.r, rocker_color_.g, rocker_color_.b);
        unsigned long dark = styles_->get_color_rgb(dark_color_.r, dark_color_.g, dark_color_.b);
        unsigned long amber = styles_->get_color_rgb(amber_color_.r, amber_color_.g, amber_color_.b);
        unsigned long green = styles_->get_color_rgb(green_color_.r, green_color_.g, green_color_.b);
        unsigned long red = styles_->get_color_rgb(red_color_.r, red_color_.g, red_color_.b);
        XSetForeground(display_, gc_, white);
        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());
        int cx = (x1_ + x2_) / 2;
        int cy = (y1_ + y2_) / 2;
        int bw = 150, bh = 250;
        int bx = cx - bw / 2, by = cy - bh / 2;
        XSetForeground(display_, gc_, bezel);
        XFillRectangle(display_, window_, gc_, bx - 14, by - 14, bw + 28, bh + 28);
        int shift = (pos_ > 0) ? -16 : (pos_ < 0) ? 16 : 0;
        XSetForeground(display_, gc_, pos_ > 0 ? green : (pos_ < 0 ? red : rocker));
        XFillRectangle(display_, window_, gc_, bx, by + shift, bw, bh);
        XSetForeground(display_, gc_, dark);
        XDrawRectangle(display_, window_, gc_, bx, by + shift, bw, bh);
        XSetForeground(display_, gc_, amber);
        XDrawLine(display_, window_, gc_, bx + 8, by + bh / 2 + shift, bx + bw - 8, by + bh / 2 + shift);
        std::string pos = (pos_ > 0) ? "UP  ON" : (pos_ < 0) ? "DOWN  ON" : "CENTRE  OFF";
        xf::draw_text_centered(display_, window_, gc_, st, bx, by + shift + 100, bx + bw, by + shift + 126, pos);
        xf::draw_text_centered(display_, window_, gc_, st, bx, by - 34, bx + bw, by - 10, "UP");
        xf::draw_text_centered(display_, window_, gc_, st, bx, by + bh + 12, bx + bw, by + bh + 36, "DOWN");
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
        if (button == 1) { pressed_ = true; cycle(x, y); return true; }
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
        if (key == XK_space || key == XK_Return || key == XK_KP_Enter) { cycle(-1, -1); return true; }
        if (key == XK_Up || key == XK_Right) { step(+1); return true; }
        if (key == XK_Down || key == XK_Left) { step(-1); return true; }
        return false;
    }

};
