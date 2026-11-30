#pragma once

#include "core/xframe_core.h"

//region GtkCheckButton

class GtkCheckButton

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

    bool active_ = true;        // preloaded ticked, so a bare demo shows the mark

    bool inconsistent_ = false;

    bool allow_grayed_ = false;

    int alignment_ = 0;   // 0 = box left, 1 = box right

    std::string value_checked_;

    std::string value_unchecked_;

    // Colours exposed by the getter/setter pass; defaults are the old hardcoded values.

    Srgb disabled_text_color_ = {140, 140, 140};

    Srgb box_color_ = {255, 255, 255};

public:

    std::function<void()> on_click;

    std::function<void(bool)> on_toggled;

    GtkCheckButton(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "GtkCheckButton";

        text_ = "Check me";

    }

    ~GtkCheckButton() {}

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

    Srgb get_disabled_text_color()

    {

        return disabled_text_color_;

    }

    void set_disabled_text_color(Srgb c)

    {

        disabled_text_color_ = c;

    }

    void set_disabled_text_color_rgb(int r, int g, int b)

    {

        disabled_text_color_ = Srgb{r, g, b};

    }

    Srgb get_box_color()

    {

        return box_color_;

    }

    void set_box_color(Srgb c)

    {

        box_color_ = c;

    }

    void set_box_color_rgb(int r, int g, int b)

    {

        box_color_ = Srgb{r, g, b};

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    //region Check state

    void set_active(bool a)

    {

        if (a == active_)

        {

            return;

        }

        active_ = a;

        inconsistent_ = false;

        if (on_toggled)

        {

            on_toggled(active_);

        }

    }

    bool get_active()

    {

        return active_;

    }

    void set_inconsistent(bool i)

    {

        if (i && !allow_grayed_)

        {

            return;

        }

        inconsistent_ = i;

    }

    bool get_inconsistent()

    {

        return inconsistent_;

    }

    bool get_allow_grayed()

    {

        return allow_grayed_;

    }

    void set_allow_grayed(bool v)

    {

        allow_grayed_ = v;

    }

    int get_alignment()

    {

        return alignment_;

    }

    void set_alignment(int v)

    {

        alignment_ = v;

    }

    std::string get_value_checked()

    {

        return value_checked_;

    }

    void set_value_checked(std::string v)

    {

        value_checked_ = v;

    }

    std::string get_value_unchecked()

    {

        return value_unchecked_;

    }

    void set_value_unchecked(std::string v)

    {

        value_unchecked_ = v;

    }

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

            st.text_color_ = styles_->get_color_Srgb(disabled_text_color_);

        }

        // The indicator box: 15x15, vertically centred at the left.

        int box = 15;

        int bx1 = x1_ + 2;

        int by1 = y1_ + (height() - box) / 2;

        int bx2 = bx1 + box;

        int by2 = by1 + box;

        int tx = bx2 + 6;

        if (alignment_ == 1)

        {

            bx1 = x2_ - 2 - box;

            bx2 = bx1 + box;

            tx = x1_ + 2;

        }

        XSetForeground(display_, gc_, styles_->get_color_Srgb(box_color_));

        XFillRectangle(display_, window_, gc_, bx1, by1, box, box);

        XSetForeground(display_, gc_, st.lineColor_);

        xf::set_line_width(display_, gc_, 1);

        XDrawRectangle(display_, window_, gc_, bx1, by1, box, box);

        int cx = (bx1 + bx2) / 2;

        int cy = (by1 + by2) / 2;

        if (inconsistent_)

        {

            // A dash through the middle is the "mixed" state.

            XSetForeground(display_, gc_, st.text_color_);

            xf::set_line_width(display_, gc_, 2);

            XDrawLine(display_, window_, gc_, bx1 + 3, cy, bx2 - 3, cy);

            xf::set_line_width(display_, gc_, 1);

        }

        else if (active_)

        {

            xf::draw_checkmark(display_, window_, gc_, st.text_color_, cx, cy, 11);

        }

        xf::draw_text_left(display_, window_, gc_, st, tx, y1_, y2_, text_);

        if (focused_)

        {

            XSetForeground(display_, gc_, st.lineColor_);

            XDrawRectangle(display_, window_, gc_, x1_, y1_, width(), height());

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

        return true;

    }

    bool on_button_release(int x, int y, unsigned int button)

    {

        if (!pressed_ || button != 1)

        {

            return false;

        }

        pressed_ = false;

        if (contains(x, y))

        {

            set_active(!active_);

            if (on_click)

            {

                on_click();

            }

        }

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

        if (key == XK_Return || key == XK_space)

        {

            set_active(!active_);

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
