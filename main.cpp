#include "canvas.h"

Fl_Double_Window* win = nullptr;
static std::string current_file;

void scroll_cb(Fl_Widget* w, void* data) {
    auto* sb = static_cast<Fl_Scrollbar*>(w);
    auto* canvas = static_cast<DrawingCanvas*>(data);
    canvas->set_scroll_y(sb->value());
}

void new_cb(Fl_Widget*, void* data) {
    auto* canvas = static_cast<DrawingCanvas*>(data);
    current_file.clear();
    canvas->clear_canvas();
    win->label("Note Taker");
}

void open_cb(Fl_Widget*, void* data) {
    auto* canvas = static_cast<DrawingCanvas*>(data);

    Fl_Native_File_Chooser fnfc;
    fnfc.title("Open Note");
    fnfc.type(Fl_Native_File_Chooser::BROWSE_FILE);
    fnfc.filter("PNG Image\t*.png");

    if (fnfc.show() == 0) {
        if (canvas->load_from_png(fnfc.filename())) {
            current_file = fnfc.filename();
            win->copy_label(("Note Taker - " + current_file).c_str());
        } else {
            fl_alert("Failed to open file:\n%s", fnfc.filename());
        }
    }
}

void save_as_cb(Fl_Widget*, void* data) {
    auto* canvas = static_cast<DrawingCanvas*>(data);

    Fl_Native_File_Chooser fnfc;
    fnfc.title("Save Note As");
    fnfc.type(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
    fnfc.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM | Fl_Native_File_Chooser::USE_FILTER_EXT);
    fnfc.filter("PNG Image\t*.png");

    if (fnfc.show() == 0) {
        if (canvas->save_to_png(fnfc.filename())) {
            current_file = fnfc.filename();
            win->copy_label(("Note Taker - " + current_file).c_str());
        } else {
            fl_alert("Failed to save file:\n%s", fnfc.filename());
        }
    }
}

void save_cb(Fl_Widget* w, void* data) {
    auto* canvas = static_cast<DrawingCanvas*>(data);
    if (current_file.empty()) {
        save_as_cb(w, data);
        return;
    }
    if (!canvas->save_to_png(current_file)) {
        fl_alert("Failed to save file:\n%s", current_file.c_str());
    }
}

void export_cb(Fl_Widget*, void* data) {
    auto* canvas = static_cast<DrawingCanvas*>(data);

    Fl_Native_File_Chooser fnfc;
    fnfc.title("Export Note");
    fnfc.type(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
    fnfc.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM | Fl_Native_File_Chooser::USE_FILTER_EXT);
    fnfc.filter("PNG Image\t*.png\nPDF Document\t*.pdf");

    if (fnfc.show() == 0) {
        std::string path = fnfc.filename();
        bool ok = (fnfc.filter_value() == 1)
            ? canvas->export_to_pdf(path)
            : canvas->save_to_png(path);

        if (!ok) {
            fl_alert("Failed to export file:\n%s", path.c_str());
        }
    }
}

void quit_cb(Fl_Widget*, void*) {
    exit(0);
}

int main(int argc, char **argv)
{
    win = new Fl_Double_Window(600, 400, "Note Taker");
    Fl_PNG_Image *icon = new Fl_PNG_Image("NoteTaker.png");
    win->icon(icon);
    int sb_w = 18;
    int menu_h = 28;
    int pad = 10;

    Fl_Menu_Bar *menu = new Fl_Menu_Bar(0, 0, win->w(), menu_h);

    int content_y = menu_h + pad;
    int content_h = win->h() - menu_h - (pad * 2);

    
    DrawingCanvas *canvas = new DrawingCanvas(pad, content_y, win->w() - (pad * 2) - sb_w, content_h);
    //MenuBox *box = new MenuBox(pad, content_y + 40, 30, 150);
    MenuBox *box = new MenuBox((0.5 * win->w() - 55), 0.08 * win->h(), 92.5, 30);
    box->color(FL_LIGHT1);
    canvas->end();

    menu->add("&File/&New",         FL_CTRL + 'n',            new_cb,     canvas);
    menu->add("&File/&Open...",     FL_CTRL + 'o',            open_cb,    canvas, FL_MENU_DIVIDER);
    menu->add("&File/&Save",        FL_CTRL + 's',            save_cb,    canvas);
    menu->add("&File/Save &As...",  FL_CTRL + FL_SHIFT + 's', save_as_cb, canvas, FL_MENU_DIVIDER);
    menu->add("&File/&Export...",   FL_CTRL + 'e',            export_cb,  canvas, FL_MENU_DIVIDER);
    menu->add("&File/&Quit",        FL_CTRL + 'q',            quit_cb);

    Fl_Scrollbar *sb = new Fl_Scrollbar(win->w() - pad - sb_w, content_y, sb_w, content_h);
    sb->callback(scroll_cb, canvas);
    canvas->set_scrollbar(sb);

    win->resizable(canvas);
    win->resize(Fl::x(), Fl::y(), Fl::w(), Fl::h());
    win->end();
    win->show(argc, argv);
    return Fl::run();
}
