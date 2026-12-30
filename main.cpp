#include "canvas.h"

Fl_Double_Window* win = nullptr;

int main(int argc, char **argv)
{
    win = new Fl_Double_Window(600, 400, "Note Taker");
    DrawingCanvas *canvas = new DrawingCanvas(10, 10, 580, 380);

    MenuBox *box = new MenuBox(0, (0.25 * win->h()), 50, 200);
    box->color(FL_LIGHT2);
    canvas->end();

    win->resizable(canvas);
    win->end();
    win->show(argc, argv);
    return Fl::run();
}