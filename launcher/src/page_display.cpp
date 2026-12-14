#include "painter.h"

namespace launcher {


// Display: how the picture reaches the screen
void Painter::display_page()
{
    D2D1_RECT_F c;
    float y = settings_page(Str::NavDisplay, Str::Picture, 7, &c); // 6 rows and the note under the sliders
    const float lx = c.left + 26, cx = c.left + 210;
    auto label = [&](Str s) { setting_label(s, lx, y, cx); };
    const float right = c.right - 26;
    label(Str::DisplayMode);
    mode_list(cx, y - 2, right);
    y += 40;
    label(Str::Aspect); // above the window size: the sizes offered follow it
    aspect_list(cx, y - 2, right);
    y += 40;
    label(Str::WindowSize);
    window_list(cx, y - 2, right);
    y += 40;
    // hayabusa.ini fullscreen_res: fullscreen and borderless at the screen's size (default) or at the window size,
    // scaled up (loader d3d/host.cpp frame_layout, exclusive_mode), for slow machines
    label(Str::FsRes);
    segmented(kHitFsRes, cx, y, {S(Str::SizeScreen), S(Str::FsAtWindow)}, game_ini("fullscreen_res") == "window" ? 1 : 0, [](int i) { game_ini_set("fullscreen_res", i == 0 ? "screen" : "window"); }, 96);
    text(S(Str::FsResNote), {cx + 2 * 102 + 12, y, right, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::Brightness);
    slider(kHitGain, cx, y, slider_value(kHitGain));
    y += 40;
    label(Str::Gamma);
    slider(kHitGamma, cx, y, slider_value(kHitGamma));
    text(S(Str::GainNote), {cx, y + 34, right, y + 56}, 12, kAsh, 0.75f);

    // the console's settings the game reads at start (loader kernel/k_misc.cpp ExQueryNonVolatileSetting)
    const bool music = game().soundtracks;
    D2D1_RECT_F c2 = {c.left, c.bottom + 14, c.right, c.bottom + 14 + 172 + (music ? 40 : 0)};
    float y2 = card(c2, S(Str::ConsoleCard), help_id(Str::ConsoleCard), true);
    setting_label(Str::SysLang, lx, y2, cx);
    sys_lang_list(cx, y2 - 2);
    // the dashboard's Audio: analog mono / stereo / Dolby Surround, digital Dolby Digital and DTS (hayabusa.ini audio_*)
    // with the digital output on, the port's one output is 5.1 and the analog choice has no effect (the loader's
    // audio/dsound.cpp): shown dimmed with a note
    bool ac3 = game_ini("audio_ac3") == "1", dts = game_ini("audio_dts") == "1";
    y2 += 40;
    setting_label(Str::AudioRow, lx, y2, cx);
    std::string am = game_ini("audio_mode");
    segmented(kHitAudioMode, cx, y2, {S(Str::AudioMono), S(Str::AudioStereo), S(Str::AudioSurround)},
              am == "mono" ? 0 : am == "surround" ? 2 : 1, [](int i) { game_ini_set("audio_mode", i == 0 ? "mono" : i == 1 ? "stereo" : "surround"); }, 104, !ac3 && !dts);
    if (ac3 || dts) text(S(Str::AudioDigitalNote), {cx + 3 * 110 + 6, y2, c2.right - 20, y2 + 30}, 12, kAsh, 0.7f);
    y2 += 40;
    setting_label(Str::DigitalRow, lx, y2, cx);
    segmented(kHitDigital, cx, y2, {S(Str::Off), L"Dolby Digital", L"DTS", S(Str::DigitalBoth)},
              ac3 && dts ? 3 : dts ? 2 : ac3 ? 1 : 0, [](int k) { // off, Dolby Digital, DTS, both
                  game_ini_set("audio_ac3", k == 1 || k == 3 ? "1" : "0");
                  game_ini_set("audio_dts", k >= 2 ? "1" : "0");
              });
    if (music) {
        y2 += 40;
        music_row(lx, cx, y2, c2.right - 20);
    }
}

// The player's music as the console's soundtracks (hayabusa.ini music_dir, every game's; loader audio/soundtrack.h): the
// folder, or what is used without one; Choose folder and Clear. Whatever keeps it from working said in the row (a
// folder not there, no WMA encoder: only WMA and a console's music then), in the colour of a warning.
void Painter::music_row(float lx, float cx, float y, float right)
{
    setting_label(Str::MusicRow, lx, y, cx);
    const std::string v = game_ini("music_dir");
    const std::wstring dir = from_utf8(v);
    const float bw = 120;
    const float bx = right - (v.empty() ? bw : 2 * bw + 10);
    std::wstring st = v.empty() ? S(Str::MusicNone) : dir;
    uint32_t color = v.empty() ? kAsh : kBone;
    float alpha = v.empty() ? 0.75f : 1.0f;
    if (!v.empty()) {
        const DWORD a = GetFileAttributesW(dir.c_str());
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) st = dir + L"\n" + S(Str::MusicMissing), color = kBlood;
        else if (!wma_encoder_present()) st = dir + L"\n" + S(Str::MusicNoEncoder), color = kGold;
    }
    const bool two = st.find(L'\n') != std::wstring::npos; // the folder and what keeps it from working
    text(st, {cx, two ? y - 2 : y, bx - 12, y + 36}, two ? 12.0f : 13.5f, color, alpha, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
         DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, !two);
    button(kHitMusicPick, {bx, y, bx + bw, y + 30}, S(Str::MusicChoose), false, [] {
        std::wstring f;
        if (pick(true, &f)) game_ini_set("music_dir", to_utf8(f));
    });
    if (!v.empty()) button(kHitMusicClear, {bx + bw + 10, y, bx + 2 * bw + 10, y + 30}, S(Str::MusicClear), false, [] { clear_music(); });
}

// The console's language (hayabusa.ini language: the Xbox's XC_LANGUAGE numbers 1-9), each in its own words
void Painter::sys_lang_list(float x, float y)
{
    static const wchar_t *const names[9] = {L"English", L"\u65E5\u672C\u8A9E", L"Deutsch", L"Fran\u00E7ais", L"Espa\u00F1ol",
                                            L"Italiano", L"\uD55C\uAD6D\uC5B4", L"\u4E2D\u6587", L"Portugu\u00EAs"};
    std::string v = game_ini("language");
    int sel = v.empty() ? 0 : atoi(v.c_str()) - 1;
    if (sel < 0 || sel > 8) sel = 0;
    std::vector<ListRow> rows;
    for (int i = 0; i < 9; i++) rows.push_back({names[i], L"", i == 0 ? S(Str::ShadowDefault) : L""});
    drop_list(kHitSysLang, x, y, {200, 340, 0, 0}, {rows[sel].a, L"", L""}, rows, sel, S(Str::SysLangNote), [](int row) { if (row >= 0 && row < 9) game_ini_set("language", std::to_string(row + 1)); });
    if (game().english_for >> (sel + 1) & 1) { // this game is known to show it in English (games.h english_for)
        wchar_t b[256];
        swprintf(b, 256, S(Str::LangEnglish), S(game().name));
        text(b, {x + 212, y + 2, x + 590, y + 34}, 12, kGold, 0.9f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    }
}

// A value slider over the loader's range (kSliderMin - kSliderMax), with a mark at 1.00 (no change) and the
// value on the right; dragged with the mouse (wndproc: WM_LBUTTONDOWN / WM_MOUSEMOVE / WM_LBUTTONUP)
void Painter::slider(int id, float x, float y, float value)
{
    const float w = kSliderW, cy = y + 15;
    bool hot = g.hover == id || g.drag == id;
    g_hits.push_back({id, {x - 10, y, x + w + 10, y + 30}, nullptr}); // dragged (WM_LBUTTONDOWN / WM_MOUSEMOVE / WM_LBUTTONUP)
    auto px = [&](float v) { return x + (v - kSliderMin) / (kSliderMax - kSliderMin) * w; };
    fill({x, cy - 2, x + w, cy + 2}, kInk3, 1.0f, 2);
    float one = px(1.0f), at = px(value);
    fill({std::min(one, at), cy - 2, std::max(one, at), cy + 2}, kBlood, 0.9f, 2);
    fill({one - 1, cy - 8, one + 1, cy + 8}, kAsh, 0.8f); // 1.00
    ID2D1SolidColorBrush *b = nullptr;
    rt->CreateSolidColorBrush(rgb(hot ? kGold : kBone), &b);
    if (b) {
        rt->FillEllipse({{at, cy}, 8, 8}, b);
        b->Release();
    }
    wchar_t s[16];
    swprintf(s, 16, L"%.2f", value);
    text(s, {x + w + 20, y, x + w + 80, y + 30}, 14, kBone, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, L"Segoe UI");
}

// Display mode: hayabusa.ini fullscreen = 0 window, 2 exclusive fullscreen, 1 borderless
void Painter::mode_list(float x, float y, float right)
{
    std::string fs = game_ini("fullscreen");
    std::vector<ListRow> rows = {{S(Str::ModeWindow), S(Str::ModeWindowNote)},
                                 {S(Str::ModeFullscreen), S(Str::ModeFullscreenNote)},
                                 {S(Str::ModeBorderless), S(Str::ModeBorderlessNote)}};
    int sel = fs == "2" ? 1 : fs == "1" ? 2 : 0;
    drop_list(kHitMode, x, y, {200, 540, 110, 0}, rows[sel], rows, sel, L"", [](int row) {
        // fullscreen_kind (where Alt+Enter goes from a window) is the game's: entering a fullscreen makes the other one
        // next (loader d3d/host.cpp switch_display)
        if (row >= 0 && row < 3) game_ini_set("fullscreen", row == 0 ? "0" : row == 1 ? "2" : "1");
    });
}

// Aspect ratio: hayabusa.ini widescreen = 1 (16:9) / 0 (4:3); the window sizes below follow it
void Painter::aspect_list(float x, float y, float right)
{
    const Str notes[kAspectCount] = {Str::Aspect169Note, Str::Aspect1610Note, Str::Aspect219Note, Str::Aspect43Note,
                                     Str::AspectMonitorNote, Str::Aspect6427Note, Str::Aspect4318Note, Str::Aspect125Note};
    std::vector<ListRow> rows;
    int chosen = aspect_index(), sel = 0;
    for (int i = 0; i < game().aspect_count; i++) {
        int a = game().aspects[i];
        ListRow r = {aspect_name(a), S(notes[a])};
        if (a == kAspectMonitor && !g_monitor_aspect_ok) r = {aspect_name(a), S(Str::AspectMonitorOff)}, r.off = true;
        rows.push_back(r);
        if (a == chosen) sel = i;
    }
    drop_list(kHitAspect, x, y, {200, 340, 80, 0},
              {rows[sel].a, L"", chosen == kAspectMonitor ? S(Str::AspectMonitorBox) : rows[sel].b}, rows, sel, S(game().aspect_note), [](int row) {
                  if (row >= 0 && row < game().aspect_count) row = game().aspects[row]; // the list's order
                  if (row < 0 || row >= kAspectCount || row == aspect_index() || (row == kAspectMonitor && !g_monitor_aspect_ok)) return;
                  game_ini_set("widescreen", row == 3 ? "0" : "1");
                  if (row != 3) game_ini_set("aspect", std::to_string(kAspects[row][0]) + ":" + std::to_string(kAspects[row][1]));
                  game_ini_set("window", "auto"); // a fixed size belongs to the other shape
              });
}

// Window size (the client area, used in window mode): auto = what the game picks, the largest whole multiple of
// the aspect within 90% of the desktop's work area (loader d3d/host.cpp open_window), or a fixed size of the
// chosen aspect; sizes larger than the work area cannot be chosen
void Painter::window_list(float x, float y, float right)
{
    int asp = aspect_index();
    const int(*sizes)[2] = kWins[asp];
    int aw = kAspects[asp][0], ah = kAspects[asp][1];
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int avail_w = (work.right - work.left) * 9 / 10, avail_h = (work.bottom - work.top) * 9 / 10;
    int auto_h = avail_h / (ah * 2) * (ah * 2), auto_w = auto_h * aw / ah;
    if (auto_w > avail_w) {
        auto_w = avail_w / (aw * 2) * (aw * 2);
        auto_h = auto_w * ah / aw;
    }
    auto dims = [](int w, int h) { return std::to_wstring(w) + L"\u00D7" + std::to_wstring(h); };
    std::string cur = game_ini("window");
    // Fullscreen and borderless show the picture at the screen's size, whatever is chosen here: the box says that
    // size and the list is for window mode only. "Auto 4352x1836" there read as the size the game would use, and
    // the screen's own size, too large for a framed window, as one that could not be had (a player at 5120x2160,
    // 2026-10-24).
    std::string mode = game_ini("fullscreen");
    bool screen = !mode.empty() && mode != "0";
    // With "Fullscreen size" at the window size, fullscreen shows the picture at this size scaled up: chosen as in
    // window mode
    bool at_window = screen && game_ini("fullscreen_res") == "window";
    if (at_window) screen = false;
    std::vector<ListRow> rows;
    int sel = 0;
    for (int i = 0; i < 5; i++) {
        if (!i) {
            rows.push_back({S(Str::SizeAuto), S(Str::SizeAutoNote), dims(auto_w, auto_h)});
            rows.back().off = screen;
            continue;
        }
        bool fits = sizes[i][0] <= work.right - work.left && sizes[i][1] <= work.bottom - work.top;
        bool whole = sizes[i][0] == g_monitor_w && sizes[i][1] == g_monitor_h; // the screen's own size
        ListRow r = {dims(sizes[i][0], sizes[i][1]), fits ? L"" : whole ? S(Str::TooLargeBorderless) : S(Str::TooLarge)};
        r.off = !fits || screen;
        rows.push_back(r);
        if (cur == std::to_string(sizes[i][0]) + "x" + std::to_string(sizes[i][1])) sel = i;
    }
    ListRow shown = sel ? rows[sel] : ListRow{S(Str::SizeAuto), L"", dims(auto_w, auto_h)};
    if (screen && g_monitor_w > 0) shown = {S(Str::SizeScreen), L"", dims(g_monitor_w, g_monitor_h)};
    drop_list(kHitWin, x, y, {200, 380, 110, 270}, shown, rows, sel, S(at_window ? Str::WindowFsRes : Str::WindowOnly), [](int row) {
        if (row < 0 || row >= 5) return;
        const int(*sizes)[2] = kWins[aspect_index()];
        game_ini_set("window", row ? std::to_string(sizes[row][0]) + "x" + std::to_string(sizes[row][1]) : std::string("auto"));
    });
}

} // namespace launcher
