#pragma once

#include "core/xframe_core.h"

//region TFilterComboBox

class TFilterComboBox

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

    struct SFilterItem

    {

        std::string description;

        std::string filter;

    };

    std::vector<SFilterItem> items_

    {

        {"All files (*.*)", "*.*"},

        {"Text files (*.txt)", "*.txt"},

        {"Images (*.png;*.jpg)", "*.png;*.jpg"},

        {"Source files (*.cpp;*.h)", "*.cpp;*.h"},

        {"Documents (*.pdf;*.md)", "*.pdf;*.md"}

    };

    int item_index_ = 0;

    bool dropped_ = false;

    int row_h_ = 18;

    int button_w_ = 18;

    int list_y1()

    {

        return y2_ + 1;

    }

    int list_y2()

    {

        return list_y1() + (int)items_.size() * row_h_ + 2;

    }

    bool in_list(int x, int y)

    {

        return dropped_ && x >= x1_ && x <= x2_ && y >= list_y1() && y <= list_y2();

    }

    // Getter/setter pass: colours formerly hardcoded in draw()/helpers.
    Srgb text_color_{140, 140, 140};
    Srgb fill_color_{255, 255, 255};

public:

    std::function<void()> on_click;

    std::function<void()> on_change;

    TFilterComboBox(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "TFilterComboBox";

        text_ = items_[0].description;

    }

    ~TFilterComboBox() {}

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

        return visible_ && ((x >= x1_ && x <= x2_ && y >= y1_ && y <= y2_) || in_list(x, y));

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

        for (int i = 0; i < (int)items_.size(); ++i)

        {

            if (items_[i].description == t || items_[i].filter == t)

            {

                set_item_index(i);

                return;

            }

        }

    }

    std::string get_text()

    {

        return text_;

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    std::string get_filter()

    {

        if (item_index_ >= 0 && item_index_ < (int)items_.size())

        {

            return items_[item_index_].filter;

        }

        return "*.*";

    }

    void set_filter(std::string f)

    {

        for (int i = 0; i < (int)items_.size(); ++i)

        {

            if (items_[i].filter == f)

            {

                set_item_index(i);

                return;

            }

        }

    }

    int get_item_index()

    {

        return item_index_;

    }

    void set_item_index(int i)

    {

        if (i < 0 || i >= (int)items_.size() || i == item_index_)

        {

            if (i >= 0 && i < (int)items_.size())

            {

                item_index_ = i;

                text_ = items_[i].description;

            }

            return;

        }

        item_index_ = i;

        text_ = items_[i].description;

        if (on_change)

        {

            on_change();

        }

    }

    void add_filter(std::string description, std::string filter)

    {

        items_.push_back(SFilterItem{description, filter});

    }

    int get_count()

    {

        return (int)items_.size();

    }

    //region TFilterComboBox colours (getter/setter pass: formerly hardcoded in draw()/helpers)
    void set_text_color(Srgb c) { text_color_ = c; }
    Srgb get_text_color() { return text_color_; }
    void set_text_color_rgb(int r, int g, int b) { text_color_ = Srgb{r, g, b}; }
    void set_fill_color(Srgb c) { fill_color_ = c; }
    Srgb get_fill_color() { return fill_color_; }
    void set_fill_color_rgb(int r, int g, int b) { fill_color_ = Srgb{r, g, b}; }
    //endregion
    //region TFilterComboBox properties (getter/setter pass)
    void set_row_h(int v) { row_h_ = v; }
    int get_row_h() { return row_h_; }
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

        XSetForeground(display_, gc_, styles_->get_color_rgb(fill_color_.r, fill_color_.g, fill_color_.b));

        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());

        XSetForeground(display_, gc_, st.lineColor_);

        xf::set_line_width(display_, gc_, 1);

        XDrawRectangle(display_, window_, gc_, x1_, y1_, width() - 1, height() - 1);

        xf::draw_text_left(display_, window_, gc_, st, x1_ + 4, y1_, y2_, text_);

        xf::draw_polished(display_, window_, gc_, st, bx, y1_, x2_, y2_);

        xf::draw_triangle_down(display_, window_, gc_, st.text_color_, bx + button_w_ / 2, y1_ + height() / 2 - 2, 4);

        if (dropped_)

        {

            int ly = list_y1();

            XSetForeground(display_, gc_, styles_->get_color_rgb(fill_color_.r, fill_color_.g, fill_color_.b));

            XFillRectangle(display_, window_, gc_, x1_, ly, width(), list_y2() - ly);

            XSetForeground(display_, gc_, st.lineColor_);

            XDrawRectangle(display_, window_, gc_, x1_, ly, width() - 1, list_y2() - ly - 1);

            for (int i = 0; i < (int)items_.size(); ++i)

            {

                int ry = ly + 1 + i * row_h_;

                if (i == item_index_)

                {

                    XSetForeground(display_, gc_, st.outlineColor_);

                    XFillRectangle(display_, window_, gc_, x1_ + 1, ry, width() - 2, row_h_);

                }

                SStyle rs = st;

                if (i == item_index_)

                {

                    rs.text_color_ = styles_->get_color_rgb(fill_color_.r, fill_color_.g, fill_color_.b);

                }

                xf::draw_text_left(display_, window_, gc_, rs, x1_ + 4, ry, ry + row_h_, items_[i].description);

                std::string f = items_[i].filter;

                int fw = xf::text_width(rs, f);

                xf::draw_text_at(display_, window_, gc_, rs, x2_ - 4 - fw, ry + row_h_ - 5, f);

            }

        }

        XFlush(display_);

    }

    bool on_button_press(int x, int y, unsigned int button)

    {

        if (!visible_ || !enabled_ || button != 1)

        {

            return false;

        }

        if (in_list(x, y))

        {

            int i = (y - list_y1() - 1) / row_h_;

            if (i >= 0 && i < (int)items_.size())

            {

                set_item_index(i);

                if (on_click)

                {

                    on_click();

                }

            }

            dropped_ = false;

            return true;

        }

        if (x >= x1_ && x <= x2_ && y >= y1_ && y <= y2_)

        {

            focused_ = true;

            dropped_ = !dropped_;

            return true;

        }

        dropped_ = false;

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

        (void)str;

        if (!focused_ || !enabled_)

        {

            return false;

        }

        if (key == XK_Up)

        {

            set_item_index(item_index_ - 1);

            return true;

        }

        if (key == XK_Down)

        {

            if (!dropped_)

            {

                dropped_ = true;

            }

            else

            {

                set_item_index(item_index_ + 1);

            }

            return true;

        }

        if (key == XK_Return || key == XK_space)

        {

            dropped_ = !dropped_;

            return true;

        }

        if (key == XK_Escape)

        {

            dropped_ = false;

            return true;

        }

        return false;

    }

};

//endregion
