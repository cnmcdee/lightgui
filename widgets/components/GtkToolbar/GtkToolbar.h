#pragma once

#include "core/xframe_core.h"

//region GtkToolbar

class GtkToolbar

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

    std::vector<std::string> items_;

    int pressed_ = -1;

    int hover_ = -1;

    // Phase 3 (§2.19): ShowCaptions / Flat / ButtonWidth / ButtonHeight.
    bool show_captions_ = true;

    bool flat_ = false;

    int button_width_ = 0;    // 0 = auto (label width + padding)

    int button_height_ = 0;   // 0 = full height

    int zone_w(int index)

    {

        if (button_width_ > 0) return button_width_;

        if (!show_captions_) return 34;

        SStyle st = style();

        return xf::text_width(st, items_[index]) + 34;

    }

    int zone_x(int index)

    {

        int x = x1_ + 3;

        for (int i = 0; i < index; ++i)

        {

            x += zone_w(i);

        }

        return x;

    }

    // How many leading zones fit before the overflow triangle.

    int fitting_count()

    {

        int limit = width() - 26;

        int used = 0;

        int count = 0;

        for (size_t i = 0; i < items_.size(); ++i)

        {

            if (used + zone_w((int)i) > limit && count > 0)

            {

                break;

            }

            used += zone_w((int)i);

            count++;

        }

        return count;

    }

    int zone_at(int x)

    {

        int count = fitting_count();

        for (int i = 0; i < count; ++i)

        {

            if (x >= zone_x(i) && x < zone_x(i) + zone_w(i))

            {

                return i;

            }

        }

        return -1;

    }

    // Getter/setter pass: colours formerly hardcoded in draw()/helpers.
    Srgb hot_fill_color_{205, 218, 238};
    Srgb icon_fill_color_{120, 160, 210};

public:

    std::function<void(int)> on_activate;

    GtkToolbar(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "GtkToolbar";

        text_ = "Toolbar";

        add_item("New");

        add_item("Open");

        add_item("Save");

        add_item("Cut");

        add_item("Copy");

        add_item("Paste");

        add_item("Undo");

        add_item("Redo");

        add_item("Print");

        add_item("Help");

    }

    ~GtkToolbar() {}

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

    //region Toolbar specific API

    void add_item(std::string label)

    {

        items_.push_back(label);

    }

    void clear_items()

    {

        items_.clear();

        pressed_ = -1;

        hover_ = -1;

    }

    int item_count()

    {

        return (int)items_.size();

    }

    bool has_overflow()

    {

        return fitting_count() < (int)items_.size();

    }

    int visible_item_count()

    {

        return fitting_count();

    }

    //endregion

    //region GtkToolbar colours (getter/setter pass: formerly hardcoded in draw()/helpers)
    void set_hot_fill_color(Srgb c) { hot_fill_color_ = c; }
    Srgb get_hot_fill_color() { return hot_fill_color_; }
    void set_hot_fill_color_rgb(int r, int g, int b) { hot_fill_color_ = Srgb{r, g, b}; }
    void set_icon_fill_color(Srgb c) { icon_fill_color_ = c; }
    Srgb get_icon_fill_color() { return icon_fill_color_; }
    void set_icon_fill_color_rgb(int r, int g, int b) { icon_fill_color_ = Srgb{r, g, b}; }
    //endregion
    //region GtkToolbar properties (getter/setter pass)
    void set_items(const std::vector<std::string>& v) { items_ = v; }

    // Phase 3 (§2.19): rebuild the buttons from "New|Open|Save" text.
    void set_items(const std::string& items)
    {
        items_.clear();
        size_t pos = 0;
        while (true)
        {
            size_t bar = items.find('|', pos);
            items_.push_back(items.substr(pos, bar == std::string::npos ? bar : bar - pos));
            if (bar == std::string::npos) break;
            pos = bar + 1;
        }
    }
    const std::vector<std::string>& get_items() { return items_; }

    //region GtkToolbar view properties (Phase 3, §2.19)
    void set_show_captions(bool v) { show_captions_ = v; }
    bool get_show_captions() { return show_captions_; }
    void set_flat(bool v) { flat_ = v; }
    bool get_flat() { return flat_; }
    void set_button_width(int v) { button_width_ = v; }
    int get_button_width() { return button_width_; }
    void set_button_height(int v) { button_height_ = v; }
    int get_button_height() { return button_height_; }
    //endregion
    //endregion

    void draw()

    {

        if (!visible_)

        {

            return;

        }

        SStyle st = style();

        xf::draw_polished(display_, window_, gc_, st, x1_, y1_, x2_, y2_);

        unsigned long hot_fill = styles_->get_color_rgb(hot_fill_color_.r, hot_fill_color_.g, hot_fill_color_.b);

        unsigned long icon_fill = styles_->get_color_rgb(icon_fill_color_.r, icon_fill_color_.g, icon_fill_color_.b);

        int count = fitting_count();

        for (int i = 0; i < count; ++i)

        {

            int zx = zone_x(i);

            int zw = zone_w(i);

            // Phase 3 (§2.19): ButtonHeight centres the zone; Flat
            // is already the default look (zones draw flat until
            // hovered/pressed), so it is stored only.

            int zy0 = button_height_ > 0 ? y1_ + (height() - button_height_) / 2 : y1_ + 3;

            int zh = button_height_ > 0 ? button_height_ : height() - 6;

            if (i == pressed_ || i == hover_)

            {

                XSetForeground(display_, gc_, hot_fill);

                XFillRectangle(display_, window_, gc_, zx + 1, zy0, zw - 2, zh);

                XSetForeground(display_, gc_, st.lineColor_);

                XDrawRectangle(display_, window_, gc_, zx + 1, zy0, zw - 2, zh);

            }

            // Little icon square, then the label.

            int iy = zy0 + zh / 2 - 6;

            SStyle icon_style = st;

            icon_style.fillColor_ = icon_fill;

            icon_style.radius_ = 3;

            xf::fill_rounded_rect(display_, window_, gc_, icon_style, zx + 5, iy, zx + 17, iy + 12);

            if (show_captions_)

            {

                xf::draw_text_left(display_, window_, gc_, st, zx + 22, y1_, y2_, items_[i]);

            }

        }

        // Overflow indicator when not everything fits.

        if (has_overflow())

        {

            xf::draw_triangle_right(display_, window_, gc_, st.text_color_, x2_ - 14, (y1_ + y2_) / 2, 5);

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

        pressed_ = zone_at(x);

        return true;

    }

    bool on_button_release(int x, int y, unsigned int button)

    {

        if (button != 1 || pressed_ < 0)

        {

            return false;

        }

        int released_on = zone_at(x);

        int was = pressed_;

        pressed_ = -1;

        if (released_on == was && contains(x, y) && on_activate)

        {

            on_activate(was);

        }

        return true;

    }

    bool on_motion(int x, int y)

    {

        int zone = contains(x, y) ? zone_at(x) : -1;

        if (zone != hover_)

        {

            hover_ = zone;

            return true;

        }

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
