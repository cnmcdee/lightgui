#pragma once

#include "core/xframe_core.h"

//region GtkStatusbar

// The bar at the bottom of a window: a sunken frame showing the
// most recent message from a stack. push() adds a message and
// returns its id; pop() removes the newest one.

class GtkStatusbar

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

    std::vector<std::string> messages_;   // back() is showing

    bool size_grip_ = true;   // Phase 3 (§2.19): SizeGrip

    int next_id_ = 1;

    // Getter/setter pass: colours formerly hardcoded in draw()/helpers.
    Srgb sunken_frame_color_{120, 120, 120};
    Srgb line_color_{245, 245, 245};
    Srgb text_color_{140, 140, 140};
    Srgb resize_grip_color_{150, 150, 150};

public:

    GtkStatusbar(Display* display, int screen, Window window, GC gc, SStyle_Manager* styles, int x, int y, int width, int height)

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

        name_ = "GtkStatusbar";

        text_ = "Ready";

        push(text_);

    }

    ~GtkStatusbar() {}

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

        if (!messages_.empty())

        {

            messages_.back() = t;

        }

        else

        {

            push(t);

        }

    }

    std::string get_text()

    {

        return messages_.empty() ? text_ : messages_.back();

    }

    SStyle style()

    {

        return styles_->resolve(style_name_);

    }

    //region GtkStatusbar API

    unsigned int push(std::string message)

    {

        messages_.push_back(message);

        return (unsigned int)next_id_++;

    }

    void pop()

    {

        if (!messages_.empty())

        {

            messages_.pop_back();

        }

    }

    void remove_all()

    {

        messages_.clear();

    }

    int message_count()

    {

        return (int)messages_.size();

    }

    std::string current_message()

    {

        return messages_.empty() ? std::string("") : messages_.back();

    }

    //endregion

    //region GtkStatusbar colours (getter/setter pass: formerly hardcoded in draw()/helpers)
    void set_sunken_frame_color(Srgb c) { sunken_frame_color_ = c; }
    Srgb get_sunken_frame_color() { return sunken_frame_color_; }
    void set_sunken_frame_color_rgb(int r, int g, int b) { sunken_frame_color_ = Srgb{r, g, b}; }
    void set_line_color(Srgb c) { line_color_ = c; }
    Srgb get_line_color() { return line_color_; }
    void set_line_color_rgb(int r, int g, int b) { line_color_ = Srgb{r, g, b}; }
    void set_text_color(Srgb c) { text_color_ = c; }
    Srgb get_text_color() { return text_color_; }
    void set_text_color_rgb(int r, int g, int b) { text_color_ = Srgb{r, g, b}; }
    void set_resize_grip_color(Srgb c) { resize_grip_color_ = c; }
    Srgb get_resize_grip_color() { return resize_grip_color_; }
    void set_resize_grip_color_rgb(int r, int g, int b) { resize_grip_color_ = Srgb{r, g, b}; }
    //endregion
    //region GtkStatusbar properties (getter/setter pass)
    void set_messages(const std::vector<std::string>& v) { messages_ = v; }
    const std::vector<std::string>& get_messages() { return messages_; }

    // Phase 3 (§2.19): Panels — pipe-separated messages; back() shows.
    void set_items(const std::string& panels)
    {
        messages_.clear();
        size_t pos = 0;
        while (true)
        {
            size_t bar = panels.find('|', pos);
            messages_.push_back(panels.substr(pos, bar == std::string::npos ? bar : bar - pos));
            if (bar == std::string::npos) break;
            pos = bar + 1;
        }
    }
    void set_size_grip(bool g) { size_grip_ = g; }
    bool get_size_grip() { return size_grip_; }
    //endregion

    void draw()

    {

        if (!visible_)

        {

            return;

        }

        SStyle st = style();

        // Bar body.

        XSetForeground(display_, gc_, st.fillColor_);

        XFillRectangle(display_, window_, gc_, x1_, y1_, width(), height());

        // Sunken frame: dark line top/left, light line bottom/right.

        XSetForeground(display_, gc_, styles_->get_color_rgb(sunken_frame_color_.r, sunken_frame_color_.g, sunken_frame_color_.b));

        XDrawLine(display_, window_, gc_, x1_, y1_, x2_ - 1, y1_);

        XDrawLine(display_, window_, gc_, x1_, y1_, x1_, y2_ - 1);

        XSetForeground(display_, gc_, styles_->get_color_rgb(line_color_.r, line_color_.g, line_color_.b));

        XDrawLine(display_, window_, gc_, x1_, y2_ - 1, x2_ - 1, y2_ - 1);

        XDrawLine(display_, window_, gc_, x2_ - 1, y1_, x2_ - 1, y2_ - 1);

        // Current message, left aligned, clipped at the grip.

        std::string msg = current_message();

        while (!msg.empty() && xf::text_width(st, msg) > width() - (size_grip_ ? 28 : 6))

        {

            msg.pop_back();

        }

        SStyle lab = st;

        if (!enabled_)

        {

            lab.text_color_ = styles_->get_color_rgb(text_color_.r, text_color_.g, text_color_.b);

        }

        xf::draw_text_left(display_, window_, gc_, lab, x1_ + 6, y1_, y2_, msg);

        // Resize grip: three diagonal lines in the bottom-right.

        if (size_grip_)

        {

            XSetForeground(display_, gc_, styles_->get_color_rgb(resize_grip_color_.r, resize_grip_color_.g, resize_grip_color_.b));

            for (int i = 0; i < 3; ++i)

            {

                int off = 4 + i * 4;

                XDrawLine(display_, window_, gc_, x2_ - off, y2_ - 2, x2_ - 2, y2_ - off);

            }

        }

        XFlush(display_);

    }

    bool on_button_press(int x, int y, unsigned int button)

    {

        if (!contains(x, y) || button != 1)

        {

            return false;

        }

        focused_ = true;

        return true;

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
