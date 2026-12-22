#include "painter.h"

namespace launcher {


// "Window 1600x900 · 16:9" / "Fullscreen · 16:9" / "Borderless · 4:3"
std::wstring Painter::display_summary()
{
    std::string fs = game_ini_saved("fullscreen"), win = game_ini_saved("window"); // what the game will use
    std::wstring s = S(fs == "2" ? Str::ModeFullscreen : fs == "1" ? Str::ModeBorderless : Str::ModeWindow);
    if (fs != "1" && fs != "2" && !win.empty() && win != "auto") {
        std::wstring w(win.begin(), win.end());
        size_t x = w.find(L'x');
        if (x != std::wstring::npos) w[x] = L'\u00D7';
        s += L" " + w;
    }
    return s + L"  \x00B7  " + aspect_name(aspect_index(true));
}

// A single aligned row (between Play and the summary, and under CPU cores): title, its "?" where it has one, when to use it,
// and the switch share one baseline. app.h owns the ids and the hayabusa.ini key, so draw and click stay in step.
void Painter::start_toggle(const StartToggle &t, D2D1_RECT_F f)
{
    bool on = game_ini(t.key) == "1";
    fill(f, kInk, 0.55f, 4);
    stroke(f, kInk3, 1.0f, 4);
    fill({f.left, f.top + 6, f.left + 2, f.bottom - 6}, kGold, 0.75f);
    const float row = f.top + 5;
    float after = f.left + 16 + measure(S(t.title), 14, DWRITE_FONT_WEIGHT_SEMI_BOLD) + 8;
    text(S(t.title), {f.left + 16, row, after, row + 30}, 14, kBone, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    if (const int help = help_id(t.title)) help_mark(help, after, row + 7, 8), after += 26;
    const float tag = all_games_tag(after, row + 5); // every game's
    if (t.note == Str::PassSchedulerAuto) text(S(t.note), {tag + 10, row, f.right - 132, row + 30}, 10, kGold, 0.95f); // no effect now
    else text(S(t.note), {tag + 10, row, f.right - 132, row + 30}, 10, kAsh, 0.82f);
    segmented(t.base, f.right - 122, row, {S(Str::On), S(Str::Off)}, on ? 0 : 1, [key = t.key](int i) {
        game_ini_set_now(key, i == 0 ? "1" : "0"); // at once (like CPU cores), not kept in g_pending: closing the launcher
                                                   // without starting the game keeps it; the game reads it at start
    }, 50);
}

void Painter::start_page()
{
    const float x = kNavW + 56;
    text(game().kicker, {x, 104, x + 600, 126}, 12.5f, kGold, 1.0f,
         DWRITE_FONT_WEIGHT_SEMI_BOLD, L"Segoe UI", DWRITE_TEXT_ALIGNMENT_LEADING, 2.6f);
    // the title with a soft shadow (the website's h1: text-shadow 0 2px 20px #000)
    // one line, 860 wide (Dead or Alive's): a longer title (Xtreme's) is set smaller rather than wrapped over the kicker
    const float tw = 860, tsize = std::min(46.0f, 46.0f * (tw - 4) / std::max(1.0f, measure(S(game().title), 46, DWRITE_FONT_WEIGHT_BLACK)));
    for (int i = 0; i < 3; i++)
        text(S(game().title), {x + 1.0f + i, 132.0f + 2 + i, x + tw, 196.0f + 2 + i}, tsize, 0x000000, 0.28f,
             DWRITE_FONT_WEIGHT_BLACK, title_font());
    text(S(game().title), {x, 132, x + tw, 196}, tsize, kBone, 1.0f, DWRITE_FONT_WEIGHT_BLACK, title_font());
    // the subtitle and the not-ready note cross the 2004 key art's logo: a shadow like the title's, and a dark plate
    for (int i = 0; i < 2; i++)
        text(S(game().subtitle), {x + 1.0f + i, 201.0f + i, x + 761 + i, 229.0f + i}, 17, 0x000000, 0.55f);
    text(S(game().subtitle), {x, 200, x + 760, 228}, 17, kAsh);

    // the start button
    // not during an install: the launcher closes when the game starts, and the install with it (half a folder; the
    // game started from it when it is the game's own folder installed again)
    const bool busy = installing(), have = exists(game_exe()) && exists(g.game) && !g.game_other;
    bool ready = !busy && have;
    D2D1_RECT_F b = {x, 268, x + 236, 326};
    g_hits.push_back({kHitStart, b, [] { request_start(); }});
    bool hov = g.hover == kHitStart;
    if (ready) {
        gradient(b, {0, b.top}, rgb(hov ? 0xe0484f : kBlood), {0, b.bottom}, rgb(hov ? 0xb82e37 : 0xa8262f));
        stroke(b, 0xe0484f, 0.9f, 0, 1);
    } else {
        fill(b, kInk3, 0.9f);
        stroke(b, kAsh, 0.35f);
    }
    if (icon_font())
        text(L"\xE768", {b.left + 26, b.top, b.left + 56, b.bottom}, 18, ready ? kBone : kAsh, 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
             icon_font());
    text(S(Str::Play), {b.left + 58, b.top, b.right - 16, b.bottom}, 20, ready ? kBone : kAsh, 1.0f, DWRITE_FONT_WEIGHT_BOLD,
         nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, g_lang == Lang::Zh ? 4.0f : 1.0f);
    if (ready && !g.launch_error.empty()) { // the last Play did not start the game (launch_game)
        D2D1_RECT_F n = {b.right + 10, b.top - 6, kW - 28, b.bottom + 2}; // three lines, above the switches under Play
        fill(n, kInk, 0.85f, 4);
        fill({n.left, n.top + 4, n.left + 3, n.bottom - 4}, kBlood, 0.9f);
        text(g.launch_error, {n.left + 14, n.top + 2, n.right - 10, n.bottom - 2}, 12.0f, kBone, 0.95f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
             DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, false);
    }
    if (!ready) {
        fill({b.right + 10, b.top, b.right + 430, b.bottom}, kInk, 0.78f, 4);
        text(S(busy ? (g.moving_games ? Str::MovingNoPlay : Str::InstallingNoPlay) : Str::NotReady), {b.right + 20, b.top, b.right + 420, b.bottom}, 13.5f, kAsh);
    } else {
        // The fixed game clock (hayabusa.ini timer_vblank): the console's 59.94 Hz, never lined up with the screen. Since
        // 2.3 the clock never waits on the screen, so this is a way to rule the lining-up out, not a speed fix. Off the
        // launcher in 2.3.1 (with a one-time reset to off), back in 2.3.1.2 at players' request (the user, 2026-12-07).
        start_toggle(kFixedClock, {x, 330, x + 620, 370});
    }

    // the summary card
    constexpr float kRow = 34;
    D2D1_RECT_F c = {x, 376, x + 620, 376 + 3 * kRow + 12};
    fill(c, kInk, 0.62f);
    stroke(c, kInk3);
    fill({c.left, c.top, c.left + 3, c.bottom}, kGold, 0.8f);
    std::wstring rows[3][2] = {{S(Str::Game), have ? folder_of(g.game) : S(Str::GameMissing)},
                               {S(Str::Gpu), gpu_label(gpu_choices()[gpu_choice_index(true)])},
                               {S(Str::Display), display_summary()}};
    for (int i = 0; i < 3; i++) {
        float y = c.top + 6 + i * kRow;
        text(rows[i][0], {c.left + 26, y, c.left + 130, y + kRow}, 13.5f, kAsh);
        text(rows[i][1], {c.left + 132, y, c.right - 20, y + kRow}, 14.5f, kBone, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
             DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        if (i < 2) fill({c.left + 26, y + kRow, c.right - 20, y + kRow + 1}, kInk3);
    }
    // CPU cores (hayabusa.ini multicore): one core like the Xbox (default), or Windows spreads the game's threads
    // (experimental). Saved at once: this page has no Save button.
    float cy = c.bottom + 14;
    text(S(Str::CpuMode), {x, cy, x + 130, cy + 30}, 13.5f, kAsh);
    segmented(kHitCpuMode, x + 130, cy, {S(Str::CpuSingle), S(Str::CpuAuto)}, game_ini("multicore") == "1" ? 1 : 0, [](int i) {
        game_ini_set_now("multicore", i == 0 ? "0" : "1"); // written at once: the Start page has no Save button
    }, 170);
    all_games_tag(x + 130 + 2 * 176 + 4, cy + 5);
    text(S(Str::CpuNote), {x + 130, cy + 34, x + 760, cy + 90}, 12, kAsh, 0.8f); // three lines
    start_toggle(game_ini("multicore") == "1" ? kPassSchedulerAuto : kPassScheduler, {x, cy + 98, x + 760, cy + 138}); // (the footer: kH - 44)

    wchar_t foot[160];
    swprintf(foot, 160, S(Str::Footer), L"" GAME_VERSION);
    text(foot, {x, kH - 44, x + 700, kH - 20}, 12, kAsh, 0.75f);
}

} // namespace launcher
