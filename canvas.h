#ifndef CANVAS_H
#define CANVAS_H

#include "stb_image_write.h"
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cmath>
#include <FL/Fl.H> 
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Color_Chooser.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_PDF_File_Surface.H>


extern Fl_Double_Window* win;
inline Fl_Color draw_color = FL_BLACK;
inline int font_size = 3;
inline bool show_page_lines = false;

void draw_page_lines(int canvas_x, int canvas_y, int canvas_w, int canvas_h, int scroll_y);

class DrawingCanvas : public Fl_Group
{
private:
    static constexpr int CHUNK_H = 512; // Height of each vertical tile
    std::map<int, Fl_Offscreen> chunks;
    int buf_w;
    int prev_x, prev_world_y;
    int scroll_y;
    int max_world_y;
    Fl_Scrollbar* vscroll;

    // Retrieves or lazily creates a chunk at the given index
    Fl_Offscreen get_chunk(int index)
    {
        auto it = chunks.find(index);
        if (it != chunks.end()) return it->second;

        int w_alloc = std::max(1, buf_w);
        Fl_Offscreen buf = fl_create_offscreen(w_alloc, CHUNK_H);
        fl_begin_offscreen(buf);
        fl_color(FL_WHITE);
        fl_rectf(0, 0, w_alloc, CHUNK_H);
        fl_end_offscreen();

        chunks[index] = buf;
        return buf;
    }

    void update_scrollbar()
    {
        if (!vscroll) return;
        int virtual_h = std::max(max_world_y + h(), scroll_y + h() * 2);
        vscroll->value(scroll_y, h(), 0, virtual_h);
    }

    int get_last_chunk_index() const
    {
        int last_idx = 0;
        for (const auto& pair : chunks)
        {
            last_idx = std::max(last_idx, pair.first);
        }
        return last_idx;
    }

public:
    DrawingCanvas(int X, int Y, int W, int H, const char *L = 0)
        : Fl_Group(X, Y, W, H, L), buf_w(W), prev_x(0), prev_world_y(0), 
          scroll_y(0), max_world_y(H), vscroll(nullptr) {}

    ~DrawingCanvas()
    {
        for (auto& pair : chunks)
        {
            if (pair.second) fl_delete_offscreen(pair.second);
        }
    }

    void set_scrollbar(Fl_Scrollbar* sb)
    {
        vscroll = sb;
        update_scrollbar();
    }

    void set_scroll_y(int sy)
    {
        scroll_y = std::max(0, sy);
        update_scrollbar();
        redraw();
    }

    void clear_canvas()
    {
        for (auto& pair : chunks)
        {
            if (pair.second) fl_delete_offscreen(pair.second);
        }
        chunks.clear();
        scroll_y = 0;
        max_world_y = h();
        update_scrollbar();
        redraw();
    }

    // Save / Export the entire multi-chunk canvas as a standard compressed .png
    bool save_to_png(const std::string& path)
    {
        int export_w = buf_w;
        int export_h = (get_last_chunk_index() + 1) * CHUNK_H;

        std::vector<uchar> full_img(static_cast<size_t>(export_w) * export_h * 3, 255);
        std::vector<uchar> chunk_buf(static_cast<size_t>(export_w) * CHUNK_H * 3);

        for (const auto& pair : chunks)
        {
            fl_begin_offscreen(pair.second);
            fl_read_image(chunk_buf.data(), 0, 0, export_w, CHUNK_H, 0);
            fl_end_offscreen();

            size_t offset = static_cast<size_t>(pair.first) * CHUNK_H * export_w * 3;
            std::copy(chunk_buf.begin(), chunk_buf.end(), full_img.begin() + offset);
        }

        return stbi_write_png(path.c_str(), export_w, export_h, 3, full_img.data(), export_w * 3) != 0;
    }

    // Open any standard .png back into your chunked canvas
    bool load_from_png(const std::string& path)
    {
        Fl_PNG_Image png(path.c_str());
        if (png.fail() || png.w() <= 0 || png.h() <= 0) return false;

        clear_canvas();
        buf_w = std::max(w(), png.w());
        max_world_y = std::max(h(), png.h());

        int total_chunks = (png.h() + CHUNK_H - 1) / CHUNK_H;
        for (int c = 0; c < total_chunks; ++c)
        {
            Fl_Offscreen buf = get_chunk(c);
            fl_begin_offscreen(buf);
            png.draw(0, -(c * CHUNK_H));
            fl_end_offscreen();
        }

        scroll_y = 0;
        update_scrollbar();
        redraw();
        return true;
    }

        // Export the entire canvas as a .pdf document (FLTK 1.4+)
    bool export_to_pdf(const std::string& path)
    {
        int total_h = (get_last_chunk_index() + 1) * CHUNK_H;

        Fl_PDF_File_Surface pdf;
        if (pdf.begin_document(path.c_str(), Fl_Paged_Device::LETTER, Fl_Paged_Device::PORTRAIT) != 0)
            return false;

        pdf.begin_page();
        pdf.set_current();

        int page_w = 0, page_h = 0;
        pdf.printable_rect(&page_w, &page_h);

        // Scale canvas horizontally to fit the PDF page width
        float scale = static_cast<float>(page_w) / std::max(1, buf_w);
        pdf.scale(scale, scale);

        fl_color(FL_WHITE);
        fl_rectf(0, 0, buf_w, total_h);

        for (const auto& pair : chunks)
        {
            fl_copy_offscreen(0, pair.first * CHUNK_H, buf_w, CHUNK_H, pair.second, 0, 0);
        }

        pdf.end_page();
        pdf.end_job();
        Fl_Display_Device::display_device()->set_current();
        return true;
    }


    void resize(int X, int Y, int W, int H) override
    {
        Fl_Group::resize(X, Y, W, H);

        // Expand width of existing chunks if window widens
        if (W > buf_w)
        {
            for (auto& pair : chunks)
            {
                Fl_Offscreen new_buf = fl_create_offscreen(W, CHUNK_H);
                fl_begin_offscreen(new_buf);
                fl_color(FL_WHITE);
                fl_rectf(0, 0, W, CHUNK_H);
                fl_copy_offscreen(0, 0, buf_w, CHUNK_H, pair.second, 0, 0);
                fl_end_offscreen();

                fl_delete_offscreen(pair.second);
                pair.second = new_buf;
            }
            buf_w = W;
        }
        update_scrollbar();
    }

    int handle(int event) override
    {
        // Let MenuBox handle clicks first
        if (Fl_Group::handle(event)) return 1;

        int local_x = Fl::event_x() - x();
        int world_y = (Fl::event_y() - y()) + scroll_y;

        switch (event)
        {
        case FL_PUSH:
            if (Fl::event_button() == FL_LEFT_MOUSE)
            {
                prev_x = local_x;
                prev_world_y = world_y;
                return 1;
            }
            break;

        case FL_DRAG:
            if (Fl::event_button() == FL_LEFT_MOUSE)
            {
                int min_y = std::min(prev_world_y, world_y) - font_size;
                int max_y = std::max(prev_world_y, world_y) + font_size;
                int start_chunk = std::max(0, min_y / CHUNK_H);
                int end_chunk = std::max(0, max_y / CHUNK_H);

                // Draw onto every chunk touched by this line segment
                for (int c = start_chunk; c <= end_chunk; ++c)
                {
                    Fl_Offscreen buf = get_chunk(c);
                    int chunk_top = c * CHUNK_H;

                    fl_begin_offscreen(buf);
                    fl_color(draw_color);
                    fl_line_style(FL_SOLID, font_size);
                    fl_line(prev_x, prev_world_y - chunk_top, local_x, world_y - chunk_top);
                    fl_line_style(0);
                    fl_end_offscreen();
                }

                if (world_y > max_world_y)
                {
                    max_world_y = world_y;
                    update_scrollbar();
                }

                prev_x = local_x;
                prev_world_y = world_y;
                redraw();
                return 1;
            }
            break;

        case FL_MOUSEWHEEL:
            set_scroll_y(scroll_y + Fl::event_dy() * 40);
            return 1;
        }
        return 0;
    }

    void draw() override
    {
        fl_push_clip(x(), y(), w(), h());

        // Fill background white for unallocated areas
        fl_color(FL_WHITE);
        fl_rectf(x(), y(), w(), h());

        int first_chunk = scroll_y / CHUNK_H;
        int last_chunk = (scroll_y + h()) / CHUNK_H;

        for (int c = first_chunk; c <= last_chunk; ++c)
        {
            auto it = chunks.find(c);
            if (it == chunks.end()) continue; // Blank white space, no need to allocate yet

            int chunk_world_y = c * CHUNK_H;
            int dest_y = y() + (chunk_world_y - scroll_y);
            int src_y = 0;
            int copy_h = CHUNK_H;

            // Clip top edge
            if (dest_y < y())
            {
                int diff = y() - dest_y;
                src_y += diff;
                copy_h -= diff;
                dest_y = y();
            }
            // Clip bottom edge
            if (dest_y + copy_h > y() + h())
            {
                copy_h = (y() + h()) - dest_y;
            }

            if (copy_h > 0)
            {
                fl_copy_offscreen(x(), dest_y, w(), copy_h, it->second, 0, src_y);
            }
        }

        draw_page_lines(x(), y(), w(), h(), scroll_y);
        fl_pop_clip();

        // Draw floating MenuBox over the canvas
        draw_children();
    }
};

class MenuBox : public Fl_Group {
private:
    Fl_Button* color_picker;
    Fl_Button* font_picker;
    Fl_Button* page_line_toggle;
public:
    MenuBox(int X, int Y, int W, int H, const char *L = nullptr);
    void draw() override;
};

#endif
