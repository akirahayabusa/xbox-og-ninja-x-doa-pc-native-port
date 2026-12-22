#include "painter.h"

namespace launcher {


// Graphics: how the picture is made
void Painter::graphics_page()
{
    D2D1_RECT_F c;
    float y = settings_page(Str::NavGraphics, Str::Rendering, game().move_flash ? 15 : 14, &c); // rows (+1: the move glow, 2.2.36)
    const float lx = c.left + 26, cx = c.left + 210;
    auto label = [&](Str s) { setting_label(s, lx, y, cx); };
    label(Str::Resolution);
    resolution_list(cx, y - 2, c.right - 26);
    y += 40;
    label(Str::ShadowQuality);
    shadow_list(cx, y - 2);
    y += 40;
    label(Str::ShadowSoft); // hayabusa.ini shadowsoft: the shadow map's percentage-closer filtering (loader d3d/nv2a_psh.cpp)
    segmented(kHitShadowSoft, cx, y, {S(Str::On), S(Str::Off)}, game_ini("shadowsoft") == "0" ? 1 : 0, on_off("shadowsoft"), 72);
    y += 40;
    label(Str::TexFilter);
    aniso_list(cx, y - 2);
    y += 40;
    label(Str::AntiAlias);
    aa_list(cx, y - 2);
    {
        // MSAA 4x / 8x with a render scale of 3x or more: measured on the iGPU (chapter 1) 4x 9.8-15 ms and 8x 24 ms
        // a frame against 5.7 off, the game slowing down; at 1x-2x it costs at most 0.8 ms (docs/04 3.28)
        std::string rd = game_ini("render"), sc = game_ini("scale");
        int msaa = atoi(game_ini("msaa").c_str());
        double scale = sc.empty() ? 3.0 : atof(sc.c_str());
        if (msaa >= 4 && (rd.empty() || rd == "scale") && scale >= 3.0)
            text(S(Str::AaHeavy), {cx + 212, y, c.right - 20, y + 30}, 12, kGold, 0.95f);
    }
    y += 40;
    label(Str::VSync); // hayabusa.ini vsync: off by default (frames paced by the Xbox vblank alone)
    segmented(kHitVsync, cx, y, {S(Str::On), S(Str::Off)}, game_ini("vsync") == "1" ? 0 : 1, on_off("vsync"), 72);
    text(S(Str::VSyncNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::Exclusive60); // hayabusa.ini exclusive_60hz: 60 Hz in borderless and exclusive + vsync on a faster screen (on unless 0)
    segmented(kHitExcl60, cx, y, {S(Str::On), S(Str::Off)}, game_ini("exclusive_60hz") == "0" ? 1 : 0, on_off("exclusive_60hz"), 72);
    text(S(Str::Exclusive60Note), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::PresentEarly); // hayabusa.ini low_latency_present: the Present before the vblank wait (off unless 1, since 2.2.34)
    segmented(kHitPresent, cx, y, {S(Str::On), S(Str::Off)}, game_ini("low_latency_present") == "1" ? 0 : 1, on_off("low_latency_present"), 72);
    text(S(Str::PresentEarlyNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::AboveNormal); // hayabusa.ini above_normal: the process above ordinary programs while in front (loader process_priority.h; off unless 1)
    segmented(kHitAboveNormal, cx, y, {S(Str::On), S(Str::Off)}, game_ini("above_normal") == "1" ? 0 : 1, on_off("above_normal"), 72);
    text(S(Str::AboveNormalNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::PassScheduler); // hayabusa.ini pass_scheduler: one game thread at a time by the console's rules (loader kernel/pass.h; off unless 1)
    segmented(kHitPassScheduler, cx, y, {S(Str::On), S(Str::Off)}, game_ini("pass_scheduler") == "1" ? 0 : 1, on_off("pass_scheduler"), 72);
    if (game_ini("multicore") == "1") // CPU cores Automatic (Start page): it has no effect, said where it matters
        text(S(Str::PassSchedulerAuto), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kGold, 0.95f);
    else
        text(S(Str::PassSchedulerNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::SeamFill);
    segmented(kHitSeam, cx, y, {S(Str::On), S(Str::Off)}, game_ini("seamfill") == "1" ? 0 : 1, on_off("seamfill"), 72); // off unless set (2.2.32)
    y += 40;
    label(Str::EffectsNative);
    segmented(kHitFx, cx, y, {S(Str::On), S(Str::Off)}, game_ini("effectsnative") == "1" ? 0 : 1, on_off("effectsnative"), 72);
    if (game().move_flash) {
        y += 40;
        label(Str::MoveFlash); // hayabusa.ini move_flash: the glow of the wall-run slash and some techniques (on unless 0)
        segmented(kHitMoveFlash, cx, y, {S(Str::On), S(Str::Off)}, game_ini("move_flash") == "0" ? 1 : 0, on_off("move_flash"), 72);
        text(S(Str::MoveFlashNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    }
    y += 40;
    label(Str::PerfHud); // hayabusa.ini perfhud: the loader's overlay (d3d/perfhud.cpp)
    segmented(kHitHud, cx, y, {S(Str::On), S(Str::Off)}, game_ini("perfhud") == "1" ? 0 : 1, on_off("perfhud"), 72);
    text(S(Str::PerfHudNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);
    y += 40;
    label(Str::CompileBudget); // hayabusa.ini compile_budget: ms a frame compiled at once, the rest on threads (-1 off; experimental)
    {
        std::string b = game_ini("compile_budget");
        segmented(kHitBudget, cx, y, {S(Str::On), S(Str::Off)}, !b.empty() && atof(b.c_str()) >= 0 ? 0 : 1, [](int i) { game_ini_set("compile_budget", i == 0 ? "4" : "-1"); }, 72);
    }
    text(S(Str::CompileBudgetNote), {cx + 2 * 78 + 12, y, c.right - 20, y + 30}, 12, kAsh, 0.7f);

    D2D1_RECT_F c2 = {c.left, c.bottom + 14, c.right, c.bottom + 14 + 92};
    float y2 = card(c2, S(Str::GpuCard), help_id(Str::GpuCard), true);
    gpu_list(cx, y2, c2.right - 26);

    D2D1_RECT_F c3 = {c.left, c2.bottom + 14, c.right, c2.bottom + 14 + 100};
    float y3 = card(c3, S(Str::ClearCache));
    text(S(Str::ClearCacheNote), {lx, y3, c3.right - 280, y3 + 48}, 12.5f, kAsh, 0.8f);
    button(kHitClearCache, {c3.right - 246, y3, c3.right - 26, y3 + 32}, S(Str::ClearCacheButton), false, [] { clear_shader_cache(); });
}

// Anti-aliasing: off, FXAA (hayabusa.ini aa = 1, the default) or MSAA 2x / 4x / 8x (msaa; the highest Direct3D 9 counts
// the cards here offer, host: MSAA sample counts in the log)
void Painter::aa_list(float x, float y)
{
    int msaa = atoi(game_ini("msaa").c_str()), sel = game_ini("aa") == "0" ? 0 : 1;
    std::vector<ListRow> rows = {{S(Str::AnisoOff), L""}, {L"FXAA", S(Str::AaFxaaRow)}};
    for (int i = 0; i < 3; i++) {
        rows.push_back({L"MSAA " + std::to_wstring(kMsaaLevels[i]) + L"\u00D7", S(Str::AaMsaaRow)});
        if (msaa == kMsaaLevels[i]) sel = 2 + i;
    }
    drop_list(kHitAa, x, y, {200, 380, 110, 0}, {rows[sel].a, L"", L""}, rows, sel, S(Str::AaNote), [](int row) { // off, FXAA, MSAA 2x / 4x / 8x
        if (row < 0 || row >= 5) return;
        game_ini_set("aa", row == 1 ? "1" : "0");
        game_ini_set("msaa", row >= 2 ? std::to_string(kMsaaLevels[row - 2]) : std::string("0"));
    });
}

// Texture filtering: off (as the game sets: linear) or anisotropic 2x-16x (hayabusa.ini aniso)
void Painter::aniso_list(float x, float y)
{
    std::string v = game_ini("aniso");
    int cur = v.empty() ? 1 : atoi(v.c_str()), sel = 0;
    std::vector<ListRow> rows = {{S(Str::AnisoOff), S(Str::ShadowXbox)}};
    for (int i = 1; i < 5; i++) {
        rows.push_back({std::to_wstring(kAnisoLevels[i]) + L"\u00D7", S(Str::AnisoRow)});
        if (cur == kAnisoLevels[i]) sel = i;
    }
    drop_list(kHitAniso, x, y, {200, 340, 90, 0}, {rows[sel].a, L"", L""}, rows, sel, S(Str::AnisoNote), [](int row) { if (row >= 0 && row < 5) game_ini_set("aniso", std::to_string(kAnisoLevels[row])); });
}

// Shadow quality: the game's 128x128 shadow map made at 1, 4, 8 or 16 times its size (hayabusa.ini shadow; 4 by default)
void Painter::shadow_list(float x, float y)
{
    std::string v = game_ini("shadow");
    int cur = v.empty() ? 4 : atoi(v.c_str());
    // the map's size (Ninja Gaiden: 128x128 on the Xbox), or its scale (Dead or Alive: each game's own size)
    const bool px = game().shadow_pixels;
    std::vector<ListRow> rows = {{S(Str::ShadowLow), S(Str::ShadowXbox), px ? L"128\u00D7128" : L"1\u00D7"},
                                 {S(Str::ShadowMid), S(Str::ShadowDefault), px ? L"512\u00D7512" : L"4\u00D7"},
                                 {S(Str::ShadowHigh), L"", px ? L"1024\u00D71024" : L"8\u00D7"},
                                 {S(Str::ShadowUltra), L"", px ? L"2048\u00D72048" : L"16\u00D7"}};
    int sel = 1;
    for (int i = 0; i < 4; i++)
        if (cur == kShadowScales[i]) sel = i;
    drop_list(kHitShadow, x, y, {200, 340, 90, 0}, {rows[sel].a, L"", rows[sel].c}, rows, sel, S(Str::ShadowNote), [](int row) { if (row >= 0 && row < 4) game_ini_set("shadow", std::to_string(kShadowScales[row])); });
}

// Render resolution: a list of the window's size and 1x - 10x, each with its size in 16:9 and in 4:3 (the
// current aspect's brighter). hayabusa.ini: render = native, or render = scale + scale = N. A "render = 1080" from
// the game's own PC SETTINGS shows as 1080p until a choice here replaces it.
void Painter::resolution_list(float x, float y, float right)
{
    int asp = aspect_index(), wasp = asp == 3 ? 0 : asp; // the widescreen column: the chosen shape (16:9 when 4:3)
    bool wide = asp != 3, any_wide = false; // a game with only 4:3 (Tenchu 3) has no widescreen column
    for (int i = 0; i < game().aspect_count; i++) any_wide |= game().aspects[i] != 3;
    std::string rd = game_ini("render"), sc = game_ini("scale");
    double scale = sc.empty() ? 3.0 : atof(sc.c_str());
    std::vector<ListRow> rows;
    rows.push_back({S(Str::ResWindow), S(Str::ResWindowNote), L"", 0});
    for (int i = 1; i <= kMaxScale; i++) {
        std::wstring a = std::to_wstring(i) + L"\u00D7";
        if (i == 1) a += S(Str::ResOriginal);
        if (i == 3) a += S(Str::ResDefault);
        rows.push_back({a, any_wide ? aspect_name(wasp) + L"  " + render_size(i, wasp) : L"", L"4:3  " + render_size(i, 3), wide ? 1 : 2});
    }
    int sel = -1;
    ListRow shown;
    if (rd == "native") sel = 0;
    else if (rd.empty() || rd == "scale") {
        if (scale == std::floor(scale) && scale >= 1 && scale <= kMaxScale) sel = (int)scale;
        wchar_t b[16];
        swprintf(b, 16, L"%g\u00D7", scale);
        shown = {b, L"", render_size(scale, asp), 0};
    } else
        shown = {std::wstring(rd.begin(), rd.end()) + L"p", L"", L"", 0};
    if (sel >= 0) {
        shown = rows[sel];
        if (sel) shown = {shown.a, L"", wide ? shown.b : shown.c, 0}; // the box: the current aspect's size only
    }
    drop_list(kHitResList, x, y, {240, 440, 140, 290}, shown, rows, sel, S(Str::ResFooter), [](int row) {
        if (row == 0) {
            game_ini_set("render", "native");
            game_ini_set("render_factor", "1.00"); // the in-game PC SETTINGS can leave 1.5 or 2 (x the window)
        }
        if (row >= 1 && row <= kMaxScale) {
            game_ini_set("render", "scale");
            game_ini_set("scale", std::to_string(row));
        }
    });
}

// The graphics card: the cards that can be chosen (gpu_choices), and what Windows calls each choice
void Painter::gpu_list(float x, float y, float right)
{
    std::vector<ListRow> rows;
    for (const GpuChoice &ch : gpu_choices())
        rows.push_back({gpu_label(ch), L"", ch.pref ? S(ch.pref == 2 ? Str::GpuHigh : Str::GpuLow) : L"", 0});
    int sel = gpu_choice_index();
    drop_list(kHitGpu, x, y, {440, 440, 0, 0}, rows[sel], rows, sel, L"", [](int row) { if (row >= 0 && row < (int)gpu_choices().size()) set_gpu_preference(gpu_choices()[row].pref); });
}

} // namespace launcher
