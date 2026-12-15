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
    const float music_h = music ? music_height(musiclib::state(), !game_ini("music_dir").empty()) : 0;
    D2D1_RECT_F c2 = {c.left, c.bottom + 14, c.right, c.bottom + 14 + 172 + music_h};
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

// The music row's layout (a folder chosen): the folder's row; its state, the whole width, up to two lines, a progress bar
// under it; the song list's switch and Convert / Stop; the list when it is open
constexpr float kMusicState = 36, kMusicButtons = 84, kMusicList = 124;
float Painter::music_height(const musiclib::State &st, bool chosen)
{
    if (!chosen) return 40;
    float h = kMusicList;
    const bool read = st.phase != musiclib::Phase::Reading && st.folder == from_utf8(game_ini("music_dir")); // as music_row
    if (g.music_list && read && !st.albums.empty()) {
        h += 50 + 10;
        for (const musiclib::Album &a : st.albums) h += 30 + 22.0f * a.songs.size();
    }
    return h;
}

// The player's music as the console's soundtracks (hayabusa.ini music_dir, every game's; loader audio/soundtrack.h): the
// folder, Choose folder and Clear; under it what the folder holds (musiclib, read on its own thread when the page opens
// and when a folder is chosen): the songs ready and those to convert first, how long and how much space that takes, the
// conversion's progress with Stop, or what keeps it from working (no folder, no Media Foundation or WMA encoder, no
// space, the game running), in a warning's colour; Convert (asked first), and the song list in the radio's order.
void Painter::music_row(float lx, float cx, float y, float right)
{
    setting_label(Str::MusicRow, lx, y, cx);
    const std::string v = game_ini("music_dir");
    const std::wstring dir = from_utf8(v);
    const float bw = 120;
    const float bx = right - (v.empty() ? bw : 2 * bw + 10);
    text(v.empty() ? S(Str::MusicNone) : dir, {cx, y, bx - 12, y + 30}, 13.5f, v.empty() ? kAsh : kBone, v.empty() ? 0.75f : 1.0f,
         DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    button(kHitMusicPick, {bx, y, bx + bw, y + 30}, S(Str::MusicChoose), false, [] {
        std::wstring f;
        if (pick(true, &f)) game_ini_set("music_dir", to_utf8(f)), music_refresh(true);
    });
    if (v.empty()) return;
    button(kHitMusicClear, {bx + bw + 10, y, bx + 2 * bw + 10, y + 30}, S(Str::MusicClear), false, [] { clear_music(); });

    const musiclib::State st = musiclib::state();
    if (st.folder != dir && st.phase == musiclib::Phase::Idle && !g.snapping) music_refresh(false); // another folder (Clear, another game's)
    const float sy = y + kMusicState, ay = y + kMusicButtons;
    const bool reading = st.phase == musiclib::Phase::Reading || st.folder != dir, converting = st.phase == musiclib::Phase::Converting;
    const bool folder_songs = st.ready + st.to_convert + st.left_out > 0;
    std::wstring why; // what keeps the conversion from starting
    const bool space = music_space_ok(st, &why), running = game_running();
    std::wstring line;
    uint32_t color = kBone;
    wchar_t b[512];
    float frac = -1; // a progress bar under the line
    if (reading) {
        swprintf(b, 512, S(Str::MusicReading), st.done, st.total);
        line = b, color = kAsh, frac = st.total ? (float)st.done / st.total : 0;
    } else if (st.missing) {
        line = S(Str::MusicMissing), color = kBlood;
    } else if (converting) {
        swprintf(b, 512, S(Str::MusicConverting), std::min(st.done + 1, st.total), st.total, st.current.c_str());
        line = b, frac = st.total ? (float)st.done / st.total : 0;
    } else if (!folder_songs && st.albums.empty()) {
        line = S(Str::MusicEmpty), color = kGold;
    } else if (st.no_mf && st.left_out > 0) { // its songs to convert are left out (musiclib song_state): why, first
        line = S(Str::MusicNoMf), color = kGold;
    } else if (st.no_encoder && st.left_out > 0) {
        line = S(Str::MusicNoEncoder), color = kGold;
    } else if (st.to_convert > 0 && (running || st.elsewhere)) {
        line = S(Str::MusicGameRunning), color = kGold;
    } else if (st.to_convert > 0 && !space) {
        line = why, color = kBlood;
    } else {
        if (st.to_convert == 0) swprintf(b, 512, S(Str::MusicAllReady), st.ready);
        else if (st.cancelled) swprintf(b, 512, S(Str::MusicCancelled), st.ready, st.to_convert), color = kGold;
        else swprintf(b, 512, S(Str::MusicSomeWait), st.ready, st.to_convert, music_time(musiclib::seconds_needed(st)).c_str(),
                      content_size_text(musiclib::bytes_needed(st)).c_str());
        line = b;
        if (st.left_out > 0) {
            swprintf(b, 512, S(Str::MusicLeftOutNote), st.left_out);
            line += b;
        }
    }
    // the song list's switch under the line's start, Convert / Resume / Stop at the right (where the row's buttons are)
    if (converting)
        button(kHitMusicConvert, {right - bw, ay, right, ay + 30}, S(Str::MusicStop), false, [] { musiclib::cancel(); });
    else if (!reading && !st.missing && st.to_convert > 0)
        button(kHitMusicConvert, {right - bw, ay, right, ay + 30}, S(st.cancelled ? Str::MusicResume : Str::MusicConvert), true,
               [] { music_convert_request(); }, !st.no_mf && !st.no_encoder && space && !running);
    if (!st.albums.empty() && !reading)
        button(kHitMusicList, {cx, ay, cx + bw, ay + 30}, S(g.music_list ? Str::MusicListHide : Str::MusicListShow), false,
               [] { g.music_list = !g.music_list; });
    std::wstring left_time; // while converting: at the right of the line
    if (converting) {
        swprintf(b, 512, S(Str::MusicTimeLeft), music_time(musiclib::seconds_needed(st)).c_str());
        left_time = b;
    }
    const float tw = left_time.empty() ? 0 : measure(left_time, 12.0f, DWRITE_FONT_WEIGHT_NORMAL) + 12;
    text(line, {cx, sy, right - tw, sy + 38}, 12.5f, color, 0.95f); // two lines at most (a long title is cut: st.current)
    if (!left_time.empty()) text(left_time, {right - tw, sy + 1, right, sy + 20}, 12.0f, kAsh, 0.9f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_TRAILING);
    if (frac >= 0) {
        fill({cx, sy + 40, right, sy + 43}, kInk3, 0.9f, 1.5f);
        if (frac > 0) fill({cx, sy + 40, cx + (right - cx) * std::min(frac, 1.0f), sy + 43}, converting ? kGold : kAsh, 0.9f, 1.5f);
    }
    if (g.music_list && !st.albums.empty() && !reading) music_list(st, lx, y + kMusicList, right);
}

// The song list (the music row's switch): every album in the radio's order, the folder's first (musiclib place), each
// song's place on the radio (the first kRadioSongs), its length and its state; what the radio will not list dimmed, why
// on the right (waiting for its conversion, past the radio's 64, a file that cannot be used and the reason)
void Painter::music_list(const musiclib::State &st, float lx, float y, float right)
{
    const float h = music_height(st, true) - kMusicList;
    fill({lx, y, right, y + h - 6}, kInk, 0.5f, 4);
    stroke({lx, y, right, y + h - 6}, kInk3, 0.9f, 4);
    wchar_t b[512];
    swprintf(b, 512, S(Str::MusicListNote), musiclib::kRadioSongs);
    text(b, {lx + 14, y + 8, right - 14, y + 46}, 12, kAsh, 0.85f);
    float yy = y + 50;
    const float top = g.page_scroll - 40, bottom = g.page_scroll + kH + 10; // what shows: only that is drawn
    const float nx = lx + 14, tx = lx + 52, sx = right - 300, dx = sx - 70; // number, title, length, state
    for (const musiclib::Album &a : st.albums) {
        if (yy + 30 > top && yy < bottom) {
            bool waits = false;
            for (const musiclib::SongRow &r : a.songs) waits |= r.state == musiclib::SongState::ToConvert;
            std::wstring tag;
            if (a.source == musiclib::Source::Folder) {
                swprintf(b, 512, S(Str::MusicTagFolder), (int)a.songs.size());
                tag = b;
                if (waits) tag += std::wstring(L" · ") + S(Str::MusicAlbumWaits);
            } else {
                tag = S(a.source == musiclib::Source::Saves ? Str::MusicTagSaves : Str::MusicTagCopy);
            }
            fill({lx + 8, yy + 27, right - 8, yy + 28}, kInk3, 0.8f);
            text(a.name, {nx, yy + 5, sx - 12, yy + 27}, 13.5f, kBone, a.in_game ? 1.0f : 0.6f, DWRITE_FONT_WEIGHT_SEMI_BOLD, nullptr,
                 DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
            text(tag, {sx, yy + 7, right - 14, yy + 27}, 12, waits ? kGold : kAsh, 0.85f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                 DWRITE_TEXT_ALIGNMENT_TRAILING, 0.0f, true);
        }
        yy += 30;
        for (const musiclib::SongRow &r : a.songs) {
            if (yy + 22 > top && yy < bottom) {
                const bool listed = r.radio > 0;
                const float al = listed ? 0.95f : 0.5f;
                text(listed ? std::to_wstring(r.radio) : std::wstring(L"\u2013"), {nx, yy + 2, tx - 8, yy + 22}, 12, kAsh, al,
                     DWRITE_FONT_WEIGHT_NORMAL, L"Segoe UI", DWRITE_TEXT_ALIGNMENT_TRAILING);
                text(r.title, {tx, yy + 2, dx - 12, yy + 22}, 12.5f, kBone, al, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                     DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
                if (r.ms) {
                    swprintf(b, 512, L"%u:%02u", r.ms / 60000, r.ms / 1000 % 60);
                    text(b, {dx, yy + 2, sx - 12, yy + 22}, 12, kAsh, al, DWRITE_FONT_WEIGHT_NORMAL, L"Segoe UI", DWRITE_TEXT_ALIGNMENT_TRAILING);
                }
                std::wstring what;
                uint32_t c = kAsh;
                switch (r.state) {
                case musiclib::SongState::Ready:
                    if (!listed && a.in_game) swprintf(b, 512, S(Str::MusicStPast), musiclib::kRadioSongs), what = b;
                    else what = S(Str::MusicStReady);
                    break;
                case musiclib::SongState::ToConvert: what = S(Str::MusicStToConvert), c = kGold; break;
                case musiclib::SongState::Unreadable: what = S(Str::MusicStUnreadable), c = kBlood; break;
                case musiclib::SongState::Failed: what = S(Str::MusicStFailed), c = kBlood; break;
                case musiclib::SongState::NoEncoder: what = S(Str::MusicStNoEncoder), c = kBlood; break;
                }
                text(what, {sx, yy + 2, right - 14, yy + 22}, 12, c, c == kAsh ? al : 0.95f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                     DWRITE_TEXT_ALIGNMENT_TRAILING, 0.0f, true);
            }
            yy += 22;
        }
    }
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
