#define STB_IMAGE_WRITE_IMPLEMENTATION

#include "canvas.h"


void draw_page_lines(int canvas_x, int canvas_y, int canvas_w, int canvas_h, int scroll_y) {
    if (!show_page_lines || !win) return;

    Fl_Color line_color = fl_rgb_color(240, 213, 140);
    fl_color(line_color);
    fl_line_style(FL_SOLID, 1);

    int step = 40; // Fixed line spacing in world pixels
    int first_line_offset = step - (scroll_y % step);
    if (first_line_offset == step) first_line_offset = 0;

    for (int offset = first_line_offset; offset < canvas_h; offset += step) {
        int screen_y = canvas_y + offset;
        fl_line(canvas_x, screen_y, canvas_x + canvas_w, screen_y);
    }
    fl_line_style(0);
}


// callbacks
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
    std::string font_label = std::to_string(font_size) + "px";
    popup->hide();
}

void toggle_page_lines(Fl_Widget *widget, void *data){
    show_page_lines = !show_page_lines;
    if (win) win->redraw();
}

MenuBox::MenuBox(int X, int Y, int W, int H, const char *L)
    : Fl_Group(X, Y, W, H, L)
{

    // Color Button
    //color_picker = new Fl_Button(x() + 10, y() + 10, 0.5 * w(), 0.5 * w());
    color_picker = new Fl_Button(x() + 10, y() + 7.5, 0.5 * h(), 0.65 * h());
    color_picker->color(draw_color);
    color_picker->box(FL_OVAL_BOX);


    // font button
    std::string font_label = "\xE2\x9C\x8E"; // unicode pencil
    //font_picker = new Fl_Button(x() + 10, y() + 50, 0.5 * w(), 0.5 * w());
    font_picker = new Fl_Button(x() + 40, y() + 7.5, 0.5 * h(), 0.65 * h());
    font_picker->labelsize(0.90 * h());
    font_picker->copy_label(font_label.c_str());
    font_picker->color(FL_WHITE);
    font_picker->box(FL_OVAL_BOX);
    // font slider
    Fl_Window* popup_win = new Fl_Window(320, 100, "Font Size");
    Fl_Value_Slider* font = new Fl_Value_Slider(20, 30, 280, 30);
    font->type(FL_HORIZONTAL);
    font->bounds(1,20);
    font->value(3);
    popup_win->end();
    begin();

    // page line toggle
    //page_line_toggle = new Fl_Button(x() + 10, y() + 90, 0.5 * w(), 0.5 * w());
    page_line_toggle = new Fl_Button(x() + 70, y() + 7.5, 0.5 * h(), 0.65 * h());
    page_line_toggle->label("Page\nLines");
    page_line_toggle->labelsize(0.35*h());
    page_line_toggle->color(FL_WHITE);
    page_line_toggle->box(FL_OVAL_BOX);

    // cb
    font_picker->callback(font_popup, popup_win);
    popup_win->callback(on_font_popup_close, font);
    page_line_toggle->callback(toggle_page_lines);
    color_picker->callback(color_popup);

    end();
}

void MenuBox::draw()
{
    // Draw a styled box using the widget's bounds
    fl_draw_box(FL_FLAT_BOX, x(), y(), w(), h(), color());

    draw_children();
}