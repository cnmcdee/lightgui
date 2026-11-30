#pragma once

#include "core/xframe_core.h"

//region GtkPaned

class GtkPaned

{

public:

    struct Rect

    {

        int x1;

        int y1;

        int x2;

        int y2;

    };

private:

    Display *display_;

    int screen_;

    Window window_;

    GC gc_;

    SStyle_Manager *styles_;

    int x1_, y1_, x2_, y2_;

    std::string name_;

    std::string text_;

    std::string style_name_;

    bool visible_ = true;

    bool enabled_ = true;

    bool focused_ = false;

    int orientation_ = 0;

    int position_ = 160;

    // Phase 3 (§2.19): MinSize / ResizeStyle / AutoSnap.
    int min_size_ = 0;

    int resize_style_ = 0;   // 0 live update, 1 rubber-band line

    bool auto_snap_ = false;

    int drag_pos_ = -1;      // rubber-band position while dragging

    bool dragging_ = false;

    int handle_size_ = 10;

    // Colours exposed by the getter/setter pass; defaults are the old hardcoded values.

    Srgb disabled_text_color_ = {140, 140, 140};

    Srgb grip_color_ = {120, 120, 120};

    Srgb grip_dot_color_ = {235, 235, 235};

public:

    std::function<void(int)> on_position_changed;

    GtkPaned(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "GtkPaned";

        text_ = "Paned";

        position_ = width / 2;

        if (position_ < 40)

        {

            position_ = 40;

        }

    }

    ~GtkPaned() {}

    void set_bounds(int x, int y, int width, int height)

    {

        x1_ = x;

        y1_ = y;

        x2_ = x + width;

        y2_ = y + height;

        clamp_position();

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

    Srgb get_grip_color()

    {

        return grip_color_;

    }

    void set_grip_color(Srgb c)

    {

        grip_color_ = c;

    }

    void set_grip_color_rgb(int r, int g, int b)

    {

        grip_color_ = Srgb{r, g, b};

    }

    Srgb get_grip_dot_color()

    {

        return grip_dot_color_;

    }

    void set_grip_dot_color(Srgb c)

    {

        grip_dot_color_ = c;

    }

    void set_grip_dot_color_rgb(int r, int g, int b)

    {

        grip_dot_color_ = Srgb{r, g, b};

    }

    int get_handle_size()

    {

        return handle_size_;

    }

    void set_handle_size(int v)

    {

        handle_size_ = v;

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    void clamp_position()

    {

        int span = (orientation_ == 0) ? width() : height();

        int lo = std::max(40, min_size_);

        int hi = span - std::max(40, min_size_);

        if (position_ < lo)

        {

            position_ = lo;

        }

        if (position_ > hi && hi >= lo)

        {

            position_ = hi;

        }

    }

    // Phase 3 (§2.19): AutoSnap pulls the divider to the nearest edge
    // when it is released (or set) within 16px of it.

    void maybe_snap()

    {

        if (!auto_snap_) return;

        int span = (orientation_ == 0) ? width() : height();

        int lo = std::max(handle_size_, min_size_);

        int hi = std::max(lo, span - std::max(handle_size_, min_size_));

        if (position_ - lo <= 16)

        {

            position_ = lo;

        }

        else if (hi - position_ <= 16)

        {

            position_ = hi;

        }

    }

    void set_position(int p)

    {

        position_ = p;

        clamp_position();

        maybe_snap();

    }

    int get_position()

    {

        return position_;

    }

    void set_orientation(int o)

    {

        orientation_ = (o == 1) ? 1 : 0;

        clamp_position();

    }

    int get_orientation()

    {

        return orientation_;

    }

    void set_min_size(int v)

    {

        min_size_ = v;

        clamp_position();

    }

    int get_min_size()

    {

        return min_size_;

    }

    void set_resize_style(int v)

    {

        resize_style_ = v;

    }

    int get_resize_style()

    {

        return resize_style_;

    }

    void set_auto_snap(bool v)

    {

        auto_snap_ = v;

    }

    bool get_auto_snap()

    {

        return auto_snap_;

    }

    bool is_horizontal()

    {

        return orientation_ == 0;

    }

    Rect first_pane_rect()

    {

        if (orientation_ == 0)

        {

            return Rect{x1_, y1_, x1_ + position_ - handle_size_ / 2, y2_};

        }

        return Rect{x1_, y1_, x2_, y1_ + position_ - handle_size_ / 2};

    }

    Rect second_pane_rect()

    {

        if (orientation_ == 0)

        {

            return Rect{x1_ + position_ + handle_size_ / 2, y1_, x2_, y2_};

        }

        return Rect{x1_, y1_ + position_ + handle_size_ / 2, x2_, y2_};

    }

    Rect handle_rect()

    {

        if (orientation_ == 0)

        {

            return Rect{x1_ + position_ - handle_size_ / 2, y1_, x1_ + position_ + handle_size_ / 2, y2_};

        }

        return Rect{x1_, y1_ + position_ - handle_size_ / 2, x2_, y1_ + position_ + handle_size_ / 2};

    }

    bool near_handle(int x, int y)

    {

        Rect h = handle_rect();

        return x >= h.x1 - 3 && x <= h.x2 + 3 && y >= h.y1 - 3 && y <= h.y2 + 3;

    }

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

        Rect a = first_pane_rect();

        Rect b = second_pane_rect();

        Rect h = handle_rect();

        xf::draw_polished(display_, window_, gc_, st, a.x1, a.y1, a.x2, a.y2);

        xf::draw_polished(display_, window_, gc_, st, b.x1, b.y1, b.x2, b.y2);

        xf::draw_text_centered(display_, window_, gc_, st, a.x1, a.y1, a.x2, a.y2, "First");

        xf::draw_text_centered(display_, window_, gc_, st, b.x1, b.y1, b.x2, b.y2, "Second");

        unsigned long grip = dragging_ ? st.outlineColor_ : styles_->get_color_Srgb(grip_color_);

        XSetForeground(display_, gc_, grip);

        XFillRectangle(display_, window_, gc_, h.x1, h.y1, h.x2 - h.x1, h.y2 - h.y1);

        unsigned long dot = styles_->get_color_Srgb(grip_dot_color_);

        XSetForeground(display_, gc_, dot);

        int cx = (h.x1 + h.x2) / 2;

        int cy = (h.y1 + h.y2) / 2;

        for (int i = -1; i <= 1; ++i)

        {

            if (orientation_ == 0)

            {

                XFillArc(display_, window_, gc_, cx - 2, cy + i * 10 - 2, 4, 4, 0, 360 * 64);

            }

            else

            {

                XFillArc(display_, window_, gc_, cx + i * 10 - 2, cy - 2, 4, 4, 0, 360 * 64);

            }

        }

        // Rubber-band divider while dragging with resize-style 1.

        if (dragging_ && resize_style_ == 1 && drag_pos_ >= 0)

        {

            XSetForeground(display_, gc_, st.lineColor_);

            if (orientation_ == 0)

            {

                XDrawLine(display_, window_, gc_, x1_ + drag_pos_, y1_, x1_ + drag_pos_, y2_);

            }

            else

            {

                XDrawLine(display_, window_, gc_, x1_, y1_ + drag_pos_, x2_, y1_ + drag_pos_);

            }

        }

        if (focused_)

        {

            XSetForeground(display_, gc_, st.lineColor_);

            XDrawRectangle(display_, window_, gc_, x1_ + 2, y1_ + 2, width() - 4, height() - 4);

        }

        XFlush(display_);

    }

    bool on_button_press(int x, int y, unsigned int button)

    {

        if (!contains(x, y) || !enabled_ || button != 1)

        {

            return false;

        }

        focused_ = true;

        if (near_handle(x, y))

        {

            dragging_ = true;

            return true;

        }

        return true;

    }

    bool on_button_release(int x, int y, unsigned int button)

    {

        (void)x;

        (void)y;

        if (!dragging_ || button != 1)

        {

            return false;

        }

        // Rubber-band (resize-style 1): the divider moves on release.

        if (resize_style_ == 1 && drag_pos_ >= 0)

        {

            set_position(drag_pos_);

            drag_pos_ = -1;

            if (on_position_changed)

            {

                on_position_changed(position_);

            }

        }

        dragging_ = false;

        return true;

    }

    bool on_motion(int x, int y)

    {

        if (!dragging_)

        {

            return false;

        }

        int np = (orientation_ == 0) ? x - x1_ : y - y1_;

        if (resize_style_ == 1)

        {

            // Rubber-band: show the line, move the divider on release.

            int span = (orientation_ == 0) ? width() : height();

            int lo = std::max(handle_size_, min_size_);

            int hi = std::max(lo, span - std::max(handle_size_, min_size_));

            drag_pos_ = np;

            if (drag_pos_ < lo) drag_pos_ = lo;

            if (drag_pos_ > hi) drag_pos_ = hi;

            return true;

        }

        position_ = np;

        clamp_position();

        maybe_snap();

        if (on_position_changed)

        {

            on_position_changed(position_);

        }

        return true;

    }

    bool on_key(KeySym key, const char* str)

    {

        (void)str;

        if (!focused_ || !enabled_)

        {

            return false;

        }

        int step = 8;

        if (orientation_ == 0 && (key == XK_Left || key == XK_Right))

        {

            position_ += (key == XK_Right) ? step : -step;

        }

        else if (orientation_ == 1 && (key == XK_Up || key == XK_Down))

        {

            position_ += (key == XK_Down) ? step : -step;

        }

        else

        {

            return false;

        }

        clamp_position();

        if (on_position_changed)

        {

            on_position_changed(position_);

        }

        return true;

    }

};

//endregion
