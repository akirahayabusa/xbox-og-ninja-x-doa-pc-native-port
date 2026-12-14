#include "painter.h"

namespace launcher {


void Painter::install_page()
{
    const float x = kNavW + 56, w = 760;
    text(S(Str::NavInstall), {x, 64, x + 700, 116}, 32, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({x, 120, x + 36, 122}, kBlood);

    // from an image
    D2D1_RECT_F c = {x, 146, x + w, 146 + 214};
    float y = card(c, S(Str::FromImage), kHitHelpImage);
    bool busy = installing();
    auto row = [&](const wchar_t *label, const std::wstring &value, int hit, const wchar_t *btn, std::function<void()> act) {
        text(label, {c.left + 26, y, c.left + 110, y + 36}, 13.5f, kAsh);
        text(value.empty() ? S(Str::NotChosen) : value, {c.left + 112, y, c.right - 150, y + 36}, 13.5f,
             value.empty() ? kAsh : kBone, value.empty() ? 0.7f : 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
             DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        button(hit, {c.right - 136, y + 3, c.right - 20, y + 33}, btn, false, act, !busy);
        y += 42;
    };
    row(S(Str::Image), g.iso, kHitPickIso, S(Str::Choose), [] { choose_image(); });
    uint64_t avail = free_space(g.dest);
    bool room = g.iso_need && avail >= space_needed();
    if (g.iso_need) {
        wchar_t b[128];
        if (avail == kSpaceUnknown) swprintf(b, 128, S(Str::SpaceUnknown), space_needed() / 1073741824.0);
        else swprintf(b, 128, S(Str::Space), space_needed() / 1073741824.0, avail / 1073741824.0);
        text(std::wstring(b) + (room ? L"" : std::wstring(L"  \x00B7  ") + S(Str::NoSpace)), {c.left + 112, y, c.right - 20, y + 26},
             12.5f, room ? kAsh : kBlood);
    }
    y += 34;
    if (busy) { // progress
        double f = g.prog.total ? (double)g.prog.done / (double)g.prog.total : 0.0;
        D2D1_RECT_F bar = {c.left + 26, y + 6, c.right - 150, y + 14};
        fill(bar, kInk3, 1.0f, 4);
        if (f > 0) gradient({bar.left, bar.top, bar.left + (float)((bar.right - bar.left) * f), bar.bottom}, {bar.left, 0},
                            rgb(kBlood), {bar.right, 0}, rgb(kGold));
        wchar_t b[160];
        swprintf(b, 160, S(g.moving_games ? Str::Moving : Str::Installing), g.prog.files.load(), g.prog.file_count.load());
        std::wstring cur;
        {
            std::lock_guard<std::mutex> l(g.prog.lock);
            cur = g.prog.message;
        }
        wchar_t pct[64];
        swprintf(pct, 64, L"  \x00B7  %.1f / %.1f GB  \x00B7  %d%%", g.prog.done / 1073741824.0, g.prog.total / 1073741824.0, (int)(f * 100));
        // a game switch asked for meanwhile says why it did not happen, in place of the file (switch_module)
        const bool note = !g.install_note.empty();
        text(std::wstring(b) + pct + L"  \x00B7  " + (note ? g.install_note : cur), {c.left + 26, y + 18, c.right - 150, y + 44}, 12.5f,
             note ? kGold : kAsh, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        button(kHitCancel, {c.right - 136, y - 6, c.right - 20, y + 26}, S(Str::Cancel), false, [] { g.prog.cancel = true; });
    } else {
        button(kHitInstall, {c.left + 26, y - 6, c.left + 206, y + 34}, S(Str::StartInstall), true, [] { request_install(); }, room);
        if (!g.status.empty())
            text(g.status, {c.left + 222, y - 6, c.right - 20, y + 34}, 13, g.status_bad ? kBlood : kBone, g.status_bad ? 1.0f : 0.9f);
    }
    if (g.offer_delete && !busy)
        button(kHitDeleteIso, {c.left + 26, c.bottom - 46, c.left + 286, c.bottom - 16}, S(Str::DeleteImage), false, [] { if (g.offer_delete) g.ask = kAskDelete; });

    // the game folder: where an install goes and where the game starts from
    D2D1_RECT_F c2 = {x, 382, x + w, 382 + 128};
    float y2 = card(c2, S(Str::InstalledGame), kHitHelpInstalled);
    bool have = exists(g.game);
    text(folder_of(g.game), {c2.left + 26, y2, c2.right - 270, y2 + 30}, 13.5f, kBone, 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
         nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    bool is_default = _wcsicmp(folder_of(g.game).c_str(), default_game_folder().c_str()) == 0;
    button(kHitDefaultPath, {c2.right - 256, y2 + 1, c2.right - 146, y2 + 31}, S(Str::DefaultPath), false, [] { if (!installing()) set_game_folder(default_game_folder()); }, !busy && !is_default);
    button(kHitPickGame, {c2.right - 136, y2 + 1, c2.right - 20, y2 + 31}, S(Str::Change), false, [] { choose_existing(); }, !busy);
    text(!have ? std::wstring(S(Str::NotInstalledHere))
               : g.game_other ? std::wstring(S(kGames[first_game(games_of(g.game_edition))].is_this))
               : g.game_ok ? std::wstring(S(checked_text(g.game_edition)))
                          : std::wstring(S(Str::GameWrong)) + fault_text(g.game_check),
         {c2.left + 26, y2 + 36, c2.right - 20, y2 + 64}, 12.5f, !have ? kAsh : g.game_ok ? kGold : kBlood);

    float top = 526;
    if (game().extra == Extra::HurricanePacks) top = packs_card(x, w, top, busy);
    else if (game().extra == Extra::TitleUpdate) top = update_card(x, w, top, busy);
    migrate_card(x, w, library_card(x, w, top) + 14);
}

// Ninja Gaiden 2004: the Hurricane Packs (optional; they bring the 1.06 update). Returns where the next card goes.
float Painter::packs_card(float x, float w, float top, bool busy)
{
    if (!g.dlc_read) {
        g.dlc = install::dlc_status(save_hdd());
        g.content = install::installed_content(save_hdd(), game().title_id);
        g.dlc_read = true;
    }
    D2D1_RECT_F c3 = {x, top, x + w, top + 142};
    float y3 = card(c3, S(Str::DlcCard), kHitHelpDlc);
    text(S(Str::DlcFolder), {c3.left + 26, y3, c3.left + 110, y3 + 36}, 13.5f, kAsh);
    text(g.dlc_dir.empty() ? S(Str::NotChosen) : g.dlc_dir, {c3.left + 112, y3, c3.right - 276, y3 + 36}, 13.5f,
         g.dlc_dir.empty() ? kAsh : kBone, g.dlc_dir.empty() ? 0.7f : 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
         DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    // the installer extracted (a folder) or as its disc image (install.cpp install_dlc reads both). Only onto a checked
    // 2004 disc: the installer's update is chosen by the disc's region (none without a disc); the demo takes none.
    const bool demo = g.game_edition == install::Edition::Ng04JpDemo;
    const bool no_disc = !g.game_ok && !demo;
    const bool takes = !busy && !demo && !no_disc;
    button(kHitPickDlc, {c3.right - 136, y3 + 3, c3.right - 20, y3 + 33}, S(Str::DlcChooseFolder), false, [] {
        std::wstring d;
        if (!installing() && pick(true, &d)) {
            g.dlc_dir = d;
            g.dlc_result.clear();
            g.dlc_bad = false;
        }
    }, takes);
    button(kHitPickDlcImage, {c3.right - 262, y3 + 3, c3.right - 144, y3 + 33}, S(Str::Choose), false, [] {
        std::wstring d;
        if (installing() || !pick(false, &d)) return;
        HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        set_dlc_image(d);
        SetCursor(old);
    }, takes);
    y3 += 44;
    button(kHitInstallDlc, {c3.left + 26, y3, c3.left + 176, y3 + 36}, S(Str::DlcInstall), true, [] { if (!g.dlc_dir.empty() && !installing()) install_dlc_now(); }, takes && !g.dlc_dir.empty());
    // what is installed, for other players (the installer's layout)
    button(kHitExportDlc, {c3.left + 184, y3, c3.left + 284, y3 + 36}, S(Str::DlcExport), false, [] { if (!g.content.empty() && !installing()) export_dlc_now(); }, !busy && !g.content.empty());
    std::wstring st;
    bool have_dlc = g.dlc.update || g.dlc.pack1 || g.dlc.pack2;
    if (!g.dlc_result.empty()) st = g.dlc_result;
    else if (demo) st = S(Str::DlcDemo);
    else if (no_disc) st = S(Str::DlcNeedGame);
    else if (!have_dlc) {
        wchar_t b[128];
        swprintf(b, 128, S(Str::DlcNone), g.game_edition == install::Edition::Ng04Europe ? L"1.10" : L"1.02");
        st = b;
    } else {
        const wchar_t *sep = g_lang == Lang::Zh ? L"\x3001" : L", ";
        st = S(Str::DlcHave);
        if (g.dlc.update) st += std::wstring(S(update_label())) + (update_not_ours() ? S(Str::DlcUpdateNotOurs) : L"");
        if (g.dlc.pack1) st += std::wstring(g.dlc.update ? sep : L"") + S(Str::DlcPack1);
        if (g.dlc.pack2) st += std::wstring(g.dlc.update || g.dlc.pack1 ? sep : L"") + S(Str::DlcPack2);
    }
    // two lines at most (the update's name and whose it is, the packs)
    text(st, {c3.left + 296, y3, c3.right - 186, y3 + 36}, 13, g.dlc_bad ? kBlood : have_dlc && !no_disc ? kGold : kAsh, 1.0f,
         DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, false);
    // what is installed, to uninstall one (a confirmation first): the update, the packs, what the game downloaded
    std::vector<ListRow> rows;
    for (const install::ContentItem &c : g.content)
        rows.push_back({content_label(c), L"", content_size_text(c.bytes)});
    if (rows.empty()) rows.push_back({S(Str::UninstallNone), L"", L"", 0, true});
    wchar_t count[32];
    swprintf(count, 32, S(Str::UninstallCount), (int)g.content.size());
    drop_list(kHitUninstall, c3.right - 176, y3 + 2, {156, 320, 0, 0}, {S(Str::UninstallBox), L"", g.content.empty() ? L"" : count},
              rows, -1, L"", [](int row) { // asked first
                  if (row < 0 || row >= (int)g.content.size()) return;
                  const install::ContentItem &c = g.content[row];
                  g.uninstall_id = c.id;
                  g.uninstall_name = content_label(c);
                  g.uninstall_size = content_size_text(c.bytes);
                  g.ask = kAskUninstall;
              });
    return c3.bottom + 16;
}

// Dead or Alive Ultimate: its title update (optional): from a folder, export, uninstall (the Dead or Alive port's launcher
// 1.1.0's card; the state shares the packs card's: dlc_dir the folder chosen, dlc_result, dlc_bad, content)
float Painter::update_card(float x, float w, float top, bool busy)
{
    if (!g.dlc_read) {
        g.tu_state = install::update_state(save_hdd());
        g.content = install::installed_content(save_hdd(), game().title_id);
        g.dlc_read = true;
    }
    D2D1_RECT_F cu = {x, top, x + w, top + 142};
    float yu = card(cu, S(Str::TuCard), kHitHelpDlc);
    text(S(Str::TuSource), {cu.left + 26, yu, cu.left + 110, yu + 36}, 13.5f, kAsh);
    text(g.dlc_dir.empty() ? S(Str::NotChosen) : g.dlc_dir, {cu.left + 112, yu, cu.right - 150, yu + 36}, 13.5f,
         g.dlc_dir.empty() ? kAsh : kBone, g.dlc_dir.empty() ? 0.7f : 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
         DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    button(kHitPickDlc, {cu.right - 136, yu + 3, cu.right - 20, yu + 33}, S(Str::ChooseFolder), false, [] {
        std::wstring d;
        if (!installing() && pick(true, &d)) g.dlc_dir = d, g.dlc_result.clear(), g.dlc_bad = false;
    }, !busy);
    yu += 44;
    button(kHitInstallDlc, {cu.left + 26, yu, cu.left + 176, yu + 36}, S(Str::TuInstall), true,
           [] { if (!g.dlc_dir.empty() && !installing()) install_update_now(); }, !busy && !g.dlc_dir.empty());
    button(kHitExportDlc, {cu.left + 184, yu, cu.left + 284, yu + 36}, S(Str::TuExport), false,
           [] { if (!g.content.empty() && !installing()) export_update_now(); }, !busy && !g.content.empty());
    const bool known = g.tu_state == install::UpdateState::Known, other = g.tu_state == install::UpdateState::Other;
    std::wstring st = !g.dlc_result.empty() ? g.dlc_result : S(known ? Str::TuHave : other ? Str::TuOther : Str::TuNone);
    text(st, {cu.left + 296, yu, cu.right - 206, yu + 36}, 13, (g.dlc_result.empty() ? other : g.dlc_bad) ? kBlood : known ? kGold : kAsh,
         1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    // what is installed, to uninstall one (a confirmation first)
    std::vector<ListRow> rows;
    for (const install::ContentItem &c : g.content) rows.push_back({content_label(c), L"", content_size_text(c.bytes)});
    if (rows.empty()) rows.push_back({S(Str::UninstallNone), L"", L"", 0, true});
    wchar_t count[32];
    swprintf(count, 32, S(Str::UninstallCount), (int)g.content.size());
    drop_list(kHitUninstall, cu.right - 196, yu + 2, {176, 320, 0, 0}, {S(Str::UninstallBox), L"", g.content.empty() ? L"" : count},
              rows, -1, L"", [](int row) { // asked first
                  if (row < 0 || row >= (int)g.content.size()) return;
                  const install::ContentItem &c = g.content[row];
                  g.uninstall_id = c.id;
                  g.uninstall_name = content_label(c);
                  g.uninstall_size = content_size_text(c.bytes);
                  g.ask = kAskUninstall;
              });
    return cu.bottom + 16;
}

// The games at a glance (Dead or Alive's launcher had its four): installed or not; a click shows that game. Two columns,
// as many rows as the games need (the card was three rows high for six, and the seventh drew below it)
float Painter::library_card(float x, float w, float top)
{
    const int rows = (kGameCount + 1) / 2;
    D2D1_RECT_F c = {x, top, x + w, top + 50 + rows * 34 + 8};
    float y = card(c, S(Str::AllGames), help_id(Str::AllGames));
    for (int i = 0; i < kGameCount; i++) {
        const bool in = exists(game_path(i)), on = i == g.module, hov = g.hover == kHitLibrary + i;
        const float cx = c.left + 26 + (i % 2) * 360, cy = y - 4 + (i / 2) * 34;
        D2D1_RECT_F r = {cx - 8, cy, cx + 348, cy + 30};
        g_hits.push_back({kHitLibrary + i, r, [i] { switch_module(i); }});
        if (on || hov) fill(r, on ? kBlood : kBone, on ? 0.12f : 0.05f, 3);
        // not installed: its name dimmed, nothing after it (installed: the word and the shortcut)
        text(S(kGames[i].name), {cx, cy, cx + 196, cy + 30}, 13.5f, in || on ? kBone : kAsh, in || on ? 1.0f : 0.75f,
             on ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        if (in) text(S(Str::StateInstalled), {cx + 200, cy, cx + 262, cy + 30}, 12.5f, kGold, 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
                     nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        // installed: a desktop shortcut that starts it without the launcher (docs/37 §13); after a click, what happened
        if (in && g.shortcut[i]) text(S(g.shortcut[i] == 1 ? Str::ShortcutMade : Str::ShortcutFailed), {cx + 262, cy, cx + 346, cy + 30},
                                      12, g.shortcut[i] == 1 ? kGold : kBlood, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                                      DWRITE_TEXT_ALIGNMENT_CENTER, 0.0f, true);
        else if (in) button(kHitShortcut + i, {cx + 266, cy + 3, cx + 346, cy + 27}, S(Str::ShortcutButton), false,
                            [i] { g.shortcut[i] = make_shortcut(i, L"") ? 1 : 2; });
    }
    return c.bottom;
}

float Painter::migrate_card(float x, float w, float top)
{
    D2D1_RECT_F c = {x, top, x + w, top + 50 + 76};
    float y = card(c, S(Str::MigrateCard), help_id(Str::MigrateCard));
    const float lx = c.left + 26, right = c.right - 26;
    text(S(Str::MigrateNote), {lx, y - 6, right - 180, y + 44}, 12.5f, kBone, 0.85f);
    button(kHitMigrate, {right - 164, y - 2, right, y + 30}, S(Str::MigrateButton), false, [] { migrate_pick(); }, !installing() && !game_running()); // not during an install: it may change the game folder
    if (!g.migrate_result.empty())
        text(g.migrate_result, {lx, y + 44, right, y + 68}, 12.5f, g.migrate_bad ? kBlood : kGold, 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
             nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    return c.bottom;
}

} // namespace launcher
