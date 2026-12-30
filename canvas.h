#ifndef CANVAS_H
#define CANVAS_H


#include <FL/Fl.H> 
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Value_Slider.H>

// global vars
extern Fl_Double_Window* win;
inline Fl_Color draw_color = FL_BLACK;
inline int font_size = 3;

// canvas
class DrawingCanvas : public Fl_Group
{
private:
    Fl_Offscreen offscreen_buf;
    int buf_w, buf_h;
    int prev_x, prev_y;
    bool initialized;

public:
    DrawingCanvas(int X, int Y, int W, int H, const char *L = 0)
        : Fl_Group(X, Y, W, H, L), offscreen_buf(0), buf_w(0), buf_h(0), prev_x(0), prev_y(0), initialized(false) {}

    ~DrawingCanvas()
    {
        if (offscreen_buf)
        {
            fl_delete_offscreen(offscreen_buf);
        }
    }

    void resize(int X, int Y, int W, int H) override
    {
        Fl_Widget::resize(X, Y, W, H);

        // Only reallocate if the buffer already exists and dimensions actually changed
        if (initialized && W > 0 && H > 0 && (W != buf_w || H != buf_h))
        {
            Fl_Offscreen new_buf = fl_create_offscreen(W, H);
            fl_begin_offscreen(new_buf);

            // 1. Fill the new larger buffer with white
            fl_color(FL_WHITE);
            fl_rectf(0, 0, W, H);

            // 2. Copy existing drawing from the old buffer
            int copy_w = (W < buf_w) ? W : buf_w;
            int copy_h = (H < buf_h) ? H : buf_h;
            fl_copy_offscreen(0, 0, copy_w, copy_h, offscreen_buf, 0, 0);

            fl_end_offscreen();

            // 3. Replace the old buffer
            fl_delete_offscreen(offscreen_buf);
            offscreen_buf = new_buf;
            buf_w = W;
            buf_h = H;
        }
    }

    int handle(int event) override
    {
        if(Fl_Group::handle(event)){
            return 1;
        }
        switch (event)
        {
        case FL_PUSH:
            prev_x = Fl::event_x();
            prev_y = Fl::event_y();
            return 1;

        case FL_DRAG:
        {
            int curr_x = Fl::event_x();
            int curr_y = Fl::event_y();

            if (offscreen_buf)
            {
                fl_begin_offscreen(offscreen_buf);
                fl_color(draw_color);
                fl_line_style(FL_SOLID, font_size);
                fl_line(prev_x - x(), prev_y - y(), curr_x - x(), curr_y - y());
                fl_line_style(0);
                fl_end_offscreen();
            }

            prev_x = curr_x;
            prev_y = curr_y;
            redraw();
            return 1;
        }
        }
        return 0;
    }

    void draw() override
    {
        if (!initialized)
        {
            buf_w = w();
            buf_h = h();
            offscreen_buf = fl_create_offscreen(buf_w, buf_h);
            fl_begin_offscreen(offscreen_buf);
            fl_color(FL_WHITE);
            fl_rectf(0, 0, buf_w, buf_h);
            fl_end_offscreen();
            initialized = true;
        }

        fl_copy_offscreen(x(), y(), w(), h(), offscreen_buf, 0, 0);
        draw_children();
    }


};


// menu box
class MenuBox : public Fl_Group {
private:
    Fl_Button* color_picker;
    Fl_Button* font_picker;
public:
    MenuBox(int X, int Y, int W, int H, const char *L = nullptr);
    void draw() override;
};

#endif