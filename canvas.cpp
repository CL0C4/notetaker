#include "canvas.h"

void color_popup(Fl_Widget *widget, void *data)
{
    uchar r, g, b;
    Fl::get_color((Fl_Color)draw_color, r, g, b);

    if (fl_color_chooser("Pick a Color", r, g, b))
    {
        draw_color = fl_rgb_color(r, g, b);
        widget->color(draw_color);
        widget->redraw();
    }
}

void font_popup(Fl_Widget *widget, void *data){
    Fl_Window* popup = static_cast<Fl_Window*>(data);
    popup->show();
}
void on_font_popup_close(Fl_Widget *widget, void *data){
    Fl_Window* popup = static_cast<Fl_Window*>(widget);
    Fl_Value_Slider* font = static_cast<Fl_Value_Slider*>(data);
    font_size = font->value();
    popup->hide();
}

MenuBox::MenuBox(int X, int Y, int W, int H, const char *L)
    : Fl_Group(X, Y, W, H, L)
{

    // Color Button
    color_picker = new Fl_Button(x() + 10, y() + 10, 0.50 * w(), 0.50 * w());
    color_picker->color(draw_color);
    color_picker->box(FL_OVAL_BOX);
    color_picker->callback(color_popup);

    // font button
    font_picker = new Fl_Button(x() + 10, y() + 50, 0.50 * w(), 0.50 * w(), "px");
    font_picker->color(FL_WHITE);
    font_picker->box(FL_OVAL_BOX);
    // font slider
    Fl_Window* popup_win = new Fl_Window(320, 100, "Font Size");
    Fl_Value_Slider* font = new Fl_Value_Slider(20, 30, 280, 30);
    font->type(FL_HORIZONTAL);
    font->bounds(1,50);
    font->value(3);
    popup_win->end();
    // cb
    font_picker->callback(font_popup, popup_win);
    popup_win->callback(on_font_popup_close, font);

    end();
}

void MenuBox::draw()
{
    // Draw a styled box using the widget's bounds
    fl_draw_box(FL_FLAT_BOX, x(), y(), w(), h(), color());

    draw_children();
}