#pragma once

#include "core/xframe_core.h"

//region GtkToggleButton

class GtkToggleButton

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

    bool active_ = false;

    // Phase 3 (§2.21): SpeedButton group / flat state.
    int group_index_ = 0;

    bool allow_all_up_ = false;

    bool flat_ = false;

    // Colours exposed by the getter/setter pass; defaults are the old hardcoded values.

    Srgb disabled_text_color_ = {140, 140, 140};

public:

    std::function<void()> on_click;

    std::function<void(bool)> on_toggled;

    GtkToggleButton(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "GtkToggleButton";

        text_ = "Toggle";

    }

    ~GtkToggleButton() {}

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

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    //region Toggle state

    void set_active(bool a)

    {

        if (a == active_)

        {

            return;

        }

        active_ = a;

        if (on_toggled)

        {

            on_toggled(active_);

        }

    }

    bool get_active()

    {

        return active_;

    }

    void set_group_index(int g)

    {

        group_index_ = g;

    }

    int get_group_index()

    {

        return group_index_;

    }

    void set_allow_all_up(bool a)

    {

        allow_all_up_ = a;

    }

    bool get_allow_all_up()

    {

        return allow_all_up_;

    }

    void set_flat(bool f)

    {

        flat_ = f;

    }

    bool get_flat()

    {

        return flat_;

    }

    void toggle()

    {

        set_active(!active_);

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

        if (active_ || pressed_)

        {

            // Sunken look while the toggle is in, or held down.

            unsigned long swap = st.fillColor_;

            st.fillColor_ = st.outlineColor_;

            st.outlineColor_ = swap;

        }

        // Phase 3 (§2.21): Flat draws no button face until pressed/active.

        if (!flat_ || active_ || pressed_)

        {

            xf::draw_polished(display_, window_, gc_, st, x1_, y1_, x2_, y2_);

        }

        xf::draw_text_centered(display_, window_, gc_, st, x1_, y1_, x2_, y2_, text_);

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
