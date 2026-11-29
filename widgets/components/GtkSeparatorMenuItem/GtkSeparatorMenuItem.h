#pragma once

#include "core/xframe_core.h"

//region GtkSeparatorMenuItem

class GtkSeparatorMenuItem

{

private:

    Display *display_;

    int screen_;

    Window window_;

    GC gc_;

    SStyle_Manager *styles_;

    int x1_, y1_, x2_, y2_;

    std::string name_;

    std::string text_;

    std::string style_name_;   // "" = manager's active style

    bool visible_ = true;

    bool enabled_ = true;

    bool focused_ = false;

    // Getter/setter pass: colours formerly hardcoded in draw()/helpers.
    Srgb dark_color_{170, 170, 170};
    Srgb light_color_{250, 250, 250};

public:

    GtkSeparatorMenuItem(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

    {

        display_ = display;

        screen_ = screen;

        window_ = window;

        gc_ = gc;

        styles_ = styles;

        x1_ = x;

        y1_ = y;

        x2_ = x + width;

        y2_ = y + height;

        name_ = "GtkSeparatorMenuItem";

        text_ = "";

    }

    ~GtkSeparatorMenuItem() {}

    void set_bounds(int x, int y, int width, int height)

    {

        x1_ = x;

        y1_ = y;

        x2_ = x + width;

        y2_ = y + height;

    }

    int width()

    {

        return x2_ - x1_;

    }

    int height()

    {

        return y2_ - y1_;

    }

    bool contains(int x, int y)

    {

        return visible_ && x >= x1_ && x <= x2_ && y >= y1_ && y <= y2_;

    }

    void set_visible(bool v)

    {

        visible_ = v;

    }

    bool get_visible()

    {

        return visible_;

    }

    void set_enabled(bool e)

    {

        enabled_ = e;

    }

    bool get_enabled()

    {

        return enabled_;

    }

    void set_style_name(std::string s)

    {

        style_name_ = s;

    }

    void set_text(std::string t)

    {

        text_ = t;

    }

    std::string get_text()

    {

        return text_;

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    //region GtkSeparatorMenuItem colours (getter/setter pass: formerly hardcoded in draw()/helpers)
    void set_dark_color(Srgb c) { dark_color_ = c; }
    Srgb get_dark_color() { return dark_color_; }
    void set_dark_color_rgb(int r, int g, int b) { dark_color_ = Srgb{r, g, b}; }
    void set_light_color(Srgb c) { light_color_ = c; }
    Srgb get_light_color() { return light_color_; }
    void set_light_color_rgb(int r, int g, int b) { light_color_ = Srgb{r, g, b}; }
    //endregion

    void draw()

    {

        if (!visible_)

        {

            return;

        }

        SStyle st = style();

        // Menu background, then the etched separator line pair.

        XSetForeground(display_, gc_, st.fillColor_);

        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());

        int cy = (y1_ + y2_) / 2;

        unsigned long dark = styles_->get_color_rgb(dark_color_.r, dark_color_.g, dark_color_.b);

        unsigned long light = styles_->get_color_rgb(light_color_.r, light_color_.g, light_color_.b);

        XSetForeground(display_, gc_, dark);

        XDrawLine(display_, window_, gc_, x1_ + 4, cy, x2_ - 4, cy);

        XSetForeground(display_, gc_, light);

        XDrawLine(display_, window_, gc_, x1_ + 4, cy + 1, x2_ - 4, cy + 1);

        XFlush(display_);

    }

    bool on_button_press(int x, int y, unsigned int button)

    {

        (void)x;

        (void)y;

        (void)button;

        // A separator never takes clicks or focus.

        return false;

    }

    bool on_button_release(int x, int y, unsigned int button)

    {

        (void)x;

        (void)y;

        (void)button;

        return false;

    }

    bool on_motion(int x, int y)

    {

        (void)x;

        (void)y;

        return false;

    }

    bool on_key(KeySym key, const char* str)

    {

        (void)key;

        (void)str;

        return false;

    }

};

//endregion
