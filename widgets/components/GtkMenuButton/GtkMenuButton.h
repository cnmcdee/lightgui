#pragma once

#include "core/xframe_core.h"

//region GtkMenuButton

class GtkMenuButton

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

    bool pressed_ = false;

    int direction_ = 1;  // arrow/menu direction: 0=Up 1=Down 2=Left 3=Right 4=None

    // Getter/setter pass: colours formerly hardcoded in draw()/helpers.
    Srgb text_color_{140, 140, 140};

public:

    std::function<void()> on_click;

    GtkMenuButton(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "GtkMenuButton";

        text_ = "Menu";

    }

    ~GtkMenuButton() {}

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

    void set_direction(int d)

    {

        direction_ = std::max(0, std::min(4, d));

    }



    int get_direction()

    {

        return direction_;

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    //region GtkMenuButton colours (getter/setter pass: formerly hardcoded in draw()/helpers)
    void set_text_color(Srgb c) { text_color_ = c; }
    Srgb get_text_color() { return text_color_; }
    void set_text_color_rgb(int r, int g, int b) { text_color_ = Srgb{r, g, b}; }
    //endregion

    void draw()

    {

        if (!visible_)

        {

            return;

        }

        SStyle st = style();

        if (!enabled_)

        {

            st.text_color_ = styles_->get_color_rgb(text_color_.r, text_color_.g, text_color_.b);

        }

        if (pressed_)

        {

            // Held open while the menu is up: sunken look.

            unsigned long swap = st.fillColor_;

            st.fillColor_ = st.outlineColor_;

            st.outlineColor_ = swap;

        }

        xf::draw_polished(display_, window_, gc_, st, x1_, y1_, x2_, y2_);

        // The label centres in the space left of the arrow zone.

        // Direction: 0=Up, 1=Down, 2=Left, 3=Right, 4=None (no arrow).

        int arrow_zone = (direction_ == 4) ? 0 : 20;

        int lx1 = x1_, lx2 = x2_;

        int ax = x2_ - arrow_zone / 2;

        if (direction_ == 2) { lx1 = x1_ + arrow_zone; ax = x1_ + arrow_zone / 2; }

        else if (direction_ != 4) { lx2 = x2_ - arrow_zone; }

        xf::draw_text_centered(display_, window_, gc_, st, lx1, y1_, lx2, y2_, text_);

        if (direction_ != 4)

        {

            // A separator line, then the triangle for the direction.

            XSetForeground(display_, gc_, st.lineColor_);

            xf::set_line_width(display_, gc_, 1);

            int sx = (direction_ == 2) ? x1_ + arrow_zone : x2_ - arrow_zone;

            XDrawLine(display_, window_, gc_, sx, y1_ + 4, sx, y2_ - 4);

            int cy = y1_ + height() / 2;

            if (direction_ == 0)

                xf::draw_triangle_up(display_, window_, gc_, st.text_color_, ax, cy + 3, 4);

            else if (direction_ == 2)

                xf::draw_triangle_left(display_, window_, gc_, st.text_color_, ax, cy, 4);

            else if (direction_ == 3)

                xf::draw_triangle_right(display_, window_, gc_, st.text_color_, ax, cy, 4);

            else

                xf::draw_triangle_down(display_, window_, gc_, st.text_color_, ax, cy - 3, 4);

        }

        if (focused_)

        {

            XSetForeground(display_, gc_, st.lineColor_);

            XDrawRectangle(display_, window_, gc_, x1_ + 3, y1_ + 3, width() - 6, height() - 6);

        }

        XFlush(display_);

    }

    bool on_button_press(int x, int y, unsigned int button)

    {

        if (!contains(x, y) || !enabled_ || button != 1)

        {

            return false;

        }

        pressed_ = true;

        focused_ = true;

        // A menu pops on the press, not on the release.

        if (on_click)

        {

            on_click();

        }

        return true;

    }

    bool on_button_release(int x, int y, unsigned int button)

    {

        if (!pressed_ || button != 1)

        {

            return false;

        }

        pressed_ = false;

        (void)x;

        (void)y;

        return true;

    }

    bool on_motion(int x, int y)

    {

        (void)x;

        (void)y;

        return false;

    }

    bool on_key(KeySym key, const char* str)

    {

        (void)str;

        if (!focused_ || !enabled_)

        {

            return false;

        }

        if (key == XK_Return || key == XK_space || key == XK_Down)

        {

            if (on_click)

            {

                on_click();

            }

            return true;

        }

        return false;

    }

};

//endregion
