// The launcher's painting: struct Painter, its methods in ui.cpp (the parts) and page_*.cpp (the pages)
#pragma once

#include "app.h"

namespace launcher {
struct Painter {
    ID2D1RenderTarget *rt;
    ID2D1Bitmap *hero = nullptr, *texture = nullptr;
    ID2D1Bitmap *const *pay = nullptr; // [2]: WeChat Pay, Alipay
    std::function<void()> overlay; // an open drop-down list, drawn after the page
    // while the page is drawn: the lowest thing on it (text as laid out, filled shapes), for how far it scrolls
    bool measuring = false;
    float content_bottom = 0;

    void text(const std::wstring &s, D2D1_RECT_F r, float size, uint32_t color, float alpha = 1.0f,
              DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL, const wchar_t *family = nullptr,
              DWRITE_TEXT_ALIGNMENT align = DWRITE_TEXT_ALIGNMENT_LEADING, float spacing = 0.0f, bool one_line = false);

    void fill(D2D1_RECT_F r, uint32_t color, float alpha = 1.0f, float radius = 0.0f);

    void stroke(D2D1_RECT_F r, uint32_t color, float alpha = 1.0f, float radius = 0.0f, float width = 1.0f);

    // A linear gradient from (x0,y0) colour a to (x1,y1) colour b over rect r
    void gradient(D2D1_RECT_F r, D2D1_POINT_2F p0, D2D1_COLOR_F a, D2D1_POINT_2F p1, D2D1_COLOR_F b);

    void background();
    void no_art(D2D1_RECT_F r); // a game without key art: its series' name large over thin diagonal stripes

    void nav();

    // "Window 1600x900 · 16:9" / "Fullscreen · 16:9" / "Borderless · 4:3"
    std::wstring display_summary();

    // A single aligned row between Play and the summary: title, when to use it, and the switch share one
    // baseline. The table above owns the ids and the hayabusa.ini key, so draw and click stay in step.
    void start_toggle(const StartToggle &t, D2D1_RECT_F f);

    void start_page();

    // A button: primary = blood red, else outlined. Registers its hit when enabled.
    void button(int id, D2D1_RECT_F r, const std::wstring &label, bool primary, std::function<void()> act, bool enabled = true);

    // Support: the author's note, then the WeChat Pay and Alipay codes side by side under it
    void support_page();

    // A card with a gold edge and a heading; returns the content's top
    // The width of a line of text
    float measure(const std::wstring &s, float size, DWRITE_FONT_WEIGHT weight);

    // Text over several lines, `line` apart, from (x, y) down as far as it goes; returns its height. draw false: only that, for a card or a box made to hold it (a height written down holds only the
    // wording and the language it was made for). line 0: the font's own, as text() draws
    float paragraph(const std::wstring &s, float x, float y, float width, float size, float line, float alpha = 0.92f, bool draw = true);

    // A card with a gold edge and a heading, a "?" after it when help is set; returns the content's top
    float card(D2D1_RECT_F c, const std::wstring &heading, int help = 0, bool shared = false);
    // "All games" after a setting shared by every game (docs/37 §8); a click explains (its help). Returns its right edge
    float all_games_tag(float x, float y);
    // A row's label with that tag after it
    void shared_label(Str s, float lx, float y, float cx);

    // A round "?" at (x, y) (its box's top-left) opening help `id`
    void help_mark(int id, float x, float y, float r);

    // A setting's name on the left of its row, with its "?" after it
    void setting_label(Str s, float lx, float y, float cx);

    // A confirmation over the window: a title, the question, Continue / Cancel
    void ask_panel();

    // The "?" panel over the window
    void help_panel();

    void install_page();
    float packs_card(float x, float w, float top, bool busy);
    float update_card(float x, float w, float top, bool busy);
    float library_card(float x, float w, float top);
    // Moving in from an older folder (migrate.h): its note, the button, what it did; the Install and Online pages
    float migrate_card(float x, float w, float top);

    // A row of options; returns nothing, registers base + i for each
    // enabled false: dimmed and not clickable, the choice still shown faintly (the console's analog sound with digital on)
    // Options side by side; pick(i) when option i is clicked
    void segmented(int base, float x, float y, const std::vector<std::wstring> &opts, int sel, std::function<void(int)> pick,
                   float w = 104, bool enabled = true);

    // A settings page's title, its note, and its card; returns the card's content top. The rows are 40 high.
    float settings_page(Str title, Str heading, int rows, D2D1_RECT_F *card_out);

    // Display: how the picture reaches the screen
    void display_page();

    // The console's language (hayabusa.ini language: the Xbox's XC_LANGUAGE numbers 1-9), each in its own words
    void sys_lang_list(float x, float y);
    void music_row(float lx, float cx, float y, float right);
    float music_height(const musiclib::State &st, bool chosen);
    void music_list(const musiclib::State &st, float lx, float y, float right);

    // A value slider over the loader's range (kSliderMin - kSliderMax), with a mark at 1.00 (no change) and the
    // value on the right; dragged with the mouse (wndproc: WM_LBUTTONDOWN / WM_MOUSEMOVE / WM_LBUTTONUP)
    void slider(int id, float x, float y, float value);

    // Display mode: hayabusa.ini fullscreen = 0 window, 2 exclusive fullscreen, 1 borderless
    void mode_list(float x, float y, float right);

    // Aspect ratio: hayabusa.ini widescreen = 1 (16:9) / 0 (4:3); the window sizes below follow it
    void aspect_list(float x, float y, float right);

    // Window size (the client area, used in window mode): auto = what the game picks, the largest whole multiple of
    // the aspect within 90% of the desktop's work area (loader d3d/host.cpp open_window), or a fixed size of the
    // chosen aspect; sizes larger than the work area cannot be chosen
    void window_list(float x, float y, float right);

    // Graphics: how the picture is made
    void graphics_page();

    // Anti-aliasing: off, FXAA (hayabusa.ini aa = 1, the default) or MSAA 2x / 4x / 8x (msaa; the highest Direct3D 9 counts
    // the cards here offer, host: MSAA sample counts in the log)
    void aa_list(float x, float y);

    // Texture filtering: off (as the game sets: linear) or anisotropic 2x-16x (hayabusa.ini aniso)
    void aniso_list(float x, float y);

    // Shadow quality: the game's 128x128 shadow map made at 1, 4, 8 or 16 times its size (hayabusa.ini shadow; 4 by default)
    void shadow_list(float x, float y);

    // Render resolution: a list of the window's size and 1x - 10x, each with its size in 16:9 and in 4:3 (the
    // current aspect's brighter). hayabusa.ini: render = native, or render = scale + scale = N. A "render = 1080" from
    // the game's own PC SETTINGS shows as 1080p until a choice here replaces it.
    void resolution_list(float x, float y, float right);

    // The graphics card: the cards that can be chosen (gpu_choices), and what Windows calls each choice
    void gpu_list(float x, float y, float right);

    // One row of a list: the choice on the left; b in a column, c on the right (strong: 1 or 2 = that one brighter)
    // One row of an open list: a, then b and c in the shape's columns
    void list_row(D2D1_RECT_F r, const ListRow &row, bool on, const ListShape &sh);

    // A drop-down list: the box shows `shown`; a click opens the rows (hit id + 1 + row) under it, over the rest of
    // the page (drawn last, see draw), with an optional note at the bottom. A click anywhere else closes it.
    // The box shows the choice (`shown.a`, and `shown.c` dimmer on the right); the open list is as wide as its rows need
    // A box that opens a list; choose(row) when a row is clicked (the list then closes, as on any click while it is open)
    void drop_list(int id, float x, float y, const ListShape &sh, const ListRow &shown, const std::vector<ListRow> &rows,
                   int sel, const std::wstring &note, std::function<void(int)> choose);

    // Saves: where they are, backups, and xRevive's saves (saves.cpp does the files)
    void saves_page();

    // About: what this is, its version and licence, the legal note (the README's words)
    // Controls: keys pressed into the Xbox pad, and the PC pad's buttons remapped (hayabusa.ini kb_*, padmap_*; the game
    // program's input/padkeys.cpp). Saved like the other settings pages.
    void controls_page();

    void about_page();

    static std::wstring when(long long t);

    // Online: the switch, the registered console's files, DNS and a network check, how to sign in (hayabusa.ini online*)
    void online_page();

    void placeholder_page();

    // The whole wording of the cut text under the mouse, in a box beside it (wrapped, kept inside the window)
    void tip_box();

    void draw();
};

} // namespace launcher
