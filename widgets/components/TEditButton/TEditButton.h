#pragma once

#include "core/xframe_core.h"

//region TEditButton

class TEditButton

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

    std::string buffer_ = "Sample text";

    int cursor_ = 11;

    int button_w_ = 23;

    bool button_pressed_ = false;

    std::string glyph_ = "...";

    // Getter/setter pass: colours formerly hardcoded in draw()/helpers.
    Srgb text_color_{140, 140, 140};
    Srgb white_edit_color_{255, 255, 255};

public:

    std::function<void()> on_click;

    std::function<void()> on_button_click;

    std::function<void()> on_change;

    TEditButton(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "TEditButton";

        text_ = "Sample text";

    }

    ~TEditButton() {}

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

        buffer_ = t;

        text_ = t;

        cursor_ = (int)buffer_.size();

    }

    std::string get_text()

    {

        return buffer_;

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    void set_glyph(std::string g)

    {

        glyph_ = g;

    }

    std::string get_glyph()

    {

        return glyph_;

    }

    //region TEditButton colours (getter/setter pass: formerly hardcoded in draw()/helpers)
    void set_text_color(Srgb c) { text_color_ = c; }
    Srgb get_text_color() { return text_color_; }
    void set_text_color_rgb(int r, int g, int b) { text_color_ = Srgb{r, g, b}; }
    void set_white_edit_color(Srgb c) { white_edit_color_ = c; }
    Srgb get_white_edit_color() { return white_edit_color_; }
    void set_white_edit_color_rgb(int r, int g, int b) { white_edit_color_ = Srgb{r, g, b}; }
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

        int bx = x2_ - button_w_;

        // White edit field (stops at the button zone).

        XSetForeground(display_, gc_, styles_->get_color_rgb(white_edit_color_.r, white_edit_color_.g, white_edit_color_.b));

        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());

        XSetForeground(display_, gc_, st.lineColor_);

        xf::set_line_width(display_, gc_, 1);

        XDrawRectangle(display_, window_, gc_, x1_, y1_, width() - 1, height() - 1);

        xf::draw_text_left(display_, window_, gc_, st, x1_ + 4, y1_, y2_, buffer_);

        if (focused_ && enabled_)

        {

            std::string before = buffer_.substr(0, cursor_);

            int cx = x1_ + 4 + xf::text_width(st, before);

            if (cx < bx - 2)

            {

                XSetForeground(display_, gc_, st.text_color_);

                XDrawLine(display_, window_, gc_, cx, y1_ + 3, cx, y2_ - 3);

            }

        }

        // The small button zone at the right.

        SStyle bs = st;

        if (button_pressed_)

        {

            bs.fillColor_ = st.outlineColor_;

        }

        xf::draw_polished(display_, window_, gc_, bs, bx, y1_, x2_, y2_);

        xf::draw_text_centered(display_, window_, gc_, bs, bx, y1_, x2_, y2_, glyph_);

        XFlush(display_);

    }

    bool on_button_press(int x, int y, unsigned int button)

    {

        if (!contains(x, y) || !enabled_ || button != 1)

        {

            return false;

        }

        focused_ = true;

        if (x >= x2_ - button_w_)

        {

            button_pressed_ = true;

            if (on_button_click)

            {

                on_button_click();

            }

        }

        else

        {

            SStyle st = style();

            int best = (int)buffer_.size();

            for (int i = 0; i <= (int)buffer_.size(); ++i)

            {

                if (x1_ + 4 + xf::text_width(st, buffer_.substr(0, i)) >= x)

                {

                    best = i;

                    break;

                }

            }

            cursor_ = best;

        }

        return true;

    }

    bool on_button_release(int x, int y, unsigned int button)

    {

        (void)x;

        (void)y;

        if (button != 1 || !button_pressed_)

        {

            return false;

        }

        button_pressed_ = false;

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

        if (!focused_ || !enabled_)

        {

            return false;

        }

        bool changed = false;

        if (key == XK_BackSpace)

        {

            if (cursor_ > 0)

            {

                buffer_.erase(cursor_ - 1, 1);

                --cursor_;

                changed = true;

            }

        }

        else if (key == XK_Delete)

        {

            if (cursor_ < (int)buffer_.size())

            {

                buffer_.erase(cursor_, 1);

                changed = true;

            }

        }

        else if (key == XK_Left)

        {

            if (cursor_ > 0)

            {

                --cursor_;

            }

        }

        else if (key == XK_Right)

        {

            if (cursor_ < (int)buffer_.size())

            {

                ++cursor_;

            }

        }

        else if (key == XK_Home)

        {

            cursor_ = 0;

        }

        else if (key == XK_End)

        {

            cursor_ = (int)buffer_.size();

        }

        else if (str && str[0] >= 32 && str[0] < 127)

        {

            buffer_.insert(cursor_, 1, str[0]);

            ++cursor_;

            changed = true;

        }

        else

        {

            return false;

        }

        text_ = buffer_;

        if (changed && on_change)

        {

            on_change();

        }

        return true;

    }

};

//endregion
