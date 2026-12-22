#include "painter.h"

namespace launcher {


// Saves: where they are, backups, and xRevive's saves (saves.cpp does the files)
void Painter::saves_page()
{
    if (!g.saves_read) refresh_saves();
    const float x = kNavW + 56, w = 800;
    text(S(Str::NavSaves), {x, 46, x + 700, 98}, 32, kBone, 1.0f, DWRITE_FONT_WEIGHT_BOLD);
    fill({x, 102, x + 36, 104}, kBlood);
    const float lx = x + 26, vx = x + 150, bw = 150;
    auto value = [&](const std::wstring &s, float y, float right, bool dim) {
        text(s, {vx, y, right, y + 32}, 13.5f, dim ? kAsh : kBone, dim ? 0.75f : 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
             DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    };
    // where the saves are
    // the same-number warning (saves.h same_number): the advice, then each number on a line and under it each of its
    // saves (name, time, folder, signed elsewhere) with its Remove
    const float dup_text_w = w - 46.0f - 96.0f; // the save lines leave room for their button
    const float dup_head_h = g.dup_rows.empty() ? 0.0f
        : 16.5f * std::ceil(measure(S(Str::SavesDup), 12.5f, DWRITE_FONT_WEIGHT_NORMAL) / (w - 46.0f) + 0.001f);
    const float dup_h = g.dup_rows.empty() ? 0.0f
        : 10.0f + dup_head_h + 20.0f * (float)g.same_number.size() + 26.0f * (float)g.dup_rows.size();
    D2D1_RECT_F c = {x, 116, x + w, 116 + 50 + 2 * 40 + 6 + dup_h};
    float y = card(c, S(Str::SavesCard), help_id(Str::SavesCard));
    text(S(Str::SavesWhere), {lx, y, vx - 10, y + 32}, 13.5f, kAsh);
    value(save_hdd(), y, c.right - bw - 30, false);
    button(kHitOpenSaves, {c.right - bw - 20, y, c.right - 20, y + 32}, S(Str::OpenFolder), false, [] { open_folder(save_hdd()); });
    y += 40;
    text(S(Str::SavesContents), {lx, y, vx - 10, y + 32}, 13.5f, kAsh);
    std::wstring sum = S(Str::SavesNone);
    if (!g.slots.empty()) {
        wchar_t b[256];
        swprintf(b, 256, S(Str::SavesSummary), (int)g.slots.size(), g.slots[0].name.c_str(), when(g.slots[0].time).c_str());
        sum = b;
    }
    value(sum, y, c.right - 20, g.slots.empty());
    if (!g.dup_rows.empty()) {
        float dy = y + 40;
        text(S(Str::SavesDup), {lx, dy, c.right - 20, dy + dup_head_h}, 12.5f, kBlood, 1.0f); // wraps
        dy += dup_head_h;
        size_t row = 0;
        long number = -1;
        for (; row < g.dup_rows.size(); row++) {
            const saves::Slot &sl = g.dup_rows[row];
            long n = wcstol(sl.name.c_str(), nullptr, 10);
            if (n != number) { // the number's own line
                number = n;
                wchar_t b[64];
                swprintf(b, 64, S(Str::SavesDupGroup), (int)n);
                text(b, {lx, dy, c.right - 20, dy + 20}, 12.5f, kBlood, 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
                dy += 20;
            }
            wchar_t e[640];
            swprintf(e, 640, S(Str::SavesDupSlot), sl.name.c_str(), when(sl.time).c_str(), sl.folder.c_str(),
                     sl.here ? L"" : S(Str::SavesDupForeign));
            text(e, {lx, dy, lx + dup_text_w, dy + 24}, 12.5f, kBlood, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                 DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
            button(kHitDupRemove + (int)row, {c.right - 20 - 84, dy + 1, c.right - 20, dy + 23}, S(Str::SavesDupRemove), false, [row = (int)row] {
                    if (game_running()) saves_result(false, S(Str::GameRunning)); // the game keeps its own list of the slots
                    else g.dup_pick = row, g.ask = kAskRemoveDup;
                });
            dy += 26;
        }
    }
    // backups
    const int shown = std::min<int>(3, (int)g.backups.size());
    D2D1_RECT_F c2 = {x, c.bottom + 12, x + w, c.bottom + 12 + 50 + 40 + std::max(1, shown) * 34 + 8};
    y = card(c2, S(Str::BackupCard), help_id(Str::BackupCard));
    button(kHitBackupNow, {lx, y, lx + bw, y + 32}, S(Str::BackupNow), true, [] { saves_action(0); }, !g.slots.empty());
    button(kHitOpenBackups, {lx + bw + 12, y, lx + 2 * bw + 52, y + 32}, S(Str::OpenBackups), false, [] { open_folder(backup_root()); });
    if (save_signing())
        button(kHitResign, {lx + 2 * bw + 64, y, lx + 3 * bw + 64, y + 32}, S(Str::ResignBtn), false, [] { g.ask = kAskResign; }, !g.slots.empty() && !resigning());
    y += 42;
    if (!shown) text(S(Str::NoBackups), {lx, y, c2.right - 20, y + 30}, 13, kAsh, 0.75f);
    for (int i = 0; i < shown; i++) {
        const saves::Backup &bk = g.backups[i];
        Str kind = bk.note == L"before-restore" ? Str::NoteBeforeRestore : bk.note == L"before-import" ? Str::NoteBeforeImport
                 : bk.note == L"before-resign" ? Str::NoteBeforeResign : bk.note == L"before-migrate" ? Str::NoteBeforeMigrate
                 : bk.note == L"xrevive-before-export" ? Str::NoteXreviveBefore
                                                       : Str::NoteByHand;
        wchar_t b[64];
        swprintf(b, 64, S(Str::BackupSlots), bk.slots);
        text(when(bk.time), {lx, y, lx + 170, y + 30}, 13, kBone);
        text(S(kind), {lx + 175, y, lx + 420, y + 30}, 12.5f, kAsh, 0.85f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
             DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        text(b, {lx + 425, y, c2.right - 130, y + 30}, 12.5f, kAsh, 0.85f);
        button(kHitRestore + i, {c2.right - 120, y + 1, c2.right - 20, y + 29}, S(Str::RestoreBtn), false, [i = (int)i] {
            g.restore_index = i;
            if (game_running()) saves_result(false, S(Str::GameRunning));
            else g.ask = kAskRestore;
        });
        y += 34;
    }
    // from another folder: an earlier copy of the port, or any folder with an Xbox hard disk's UDATA (the Dead or Alive
    // port's launcher had it; every game since the merge, docs/37 §4)
    D2D1_RECT_F ci = {x, c2.bottom + 12, x + w, c2.bottom + 12 + 50 + 50};
    y = card(ci, S(Str::ImportCard), help_id(Str::ImportCard));
    text(S(Str::ImportNote), {lx, y - 4, ci.right - bw - 34, y + 38}, 12.5f, kAsh, 0.85f);
    button(kHitImportFolder, {ci.right - bw - 20, y, ci.right - 20, y + 32}, S(Str::ChooseFolder), false, [] {
        std::wstring dir;
        if (game_running()) saves_result(false, S(Str::GameRunning));
        else if (pick(true, &dir)) {
            g.import_root = saves::find_root(dir);
            if (g.import_root.empty()) saves_result(false, S(Str::ImportNone));
            else g.save_status.clear(), g.ask = kAskImportFolder;
        }
    });
    // xRevive (Black only: where it keeps Ninja Gaiden 2004's saves is not known here; Dead or Alive has none)
    float bottom = ci.bottom;
    if (!game().xrevive && game().series == kSeriesNg) {
        text(S(Str::NoXreviveNg04), {x, ci.bottom + 12, x + w, ci.bottom + 36}, 12.5f, kAsh, 0.85f);
        bottom = ci.bottom + 36;
    }
    std::wstring xr = ini_get(L"xrevive");
    bool xr_ok = !xr.empty() && saves::has_saves(saves::xrevive_root(xr));
    D2D1_RECT_F c3 = {x, ci.bottom + 12, x + w, ci.bottom + 12 + 50 + 2 * 40 + 4};
    if (game().xrevive) {
    y = card(c3, S(Str::XreviveCard), help_id(Str::XreviveCard));
    text(S(Str::XreviveFolder), {lx, y, vx - 10, y + 32}, 13.5f, kAsh);
    value(xr.empty() ? std::wstring(S(Str::NotChosen)) : xr + (xr_ok ? L"" : std::wstring(L"  \x00B7  ") + S(Str::XreviveNoSaves)),
          y, c3.right - bw - 30, xr.empty() || !xr_ok);
    button(kHitPickXrevive, {c3.right - bw - 20, y, c3.right - 20, y + 32}, S(Str::ChooseFolder), false, [] {
        std::wstring dir;
        if (pick(true, &dir)) {
            ini_set(L"xrevive", dir);
            g.save_status.clear();
        }
    });
    y += 40;
    button(kHitImport, {lx, y, lx + 180, y + 32}, S(Str::ImportX), false, [] { if (game_running()) saves_result(false, S(Str::GameRunning)); else g.ask = kAskImport; }, xr_ok);
    button(kHitExport, {lx + 192, y, lx + 372, y + 32}, S(Str::ExportX), false, [] { if (game_running()) saves_result(false, S(Str::GameRunning)); else g.ask = kAskExport; }, !xr.empty() && !g.slots.empty());
    bottom = c3.bottom;
    }
    if (!g.save_status.empty())
        text(g.save_status, {x, bottom + 8, x + w, bottom + 32}, 12.5f, g.save_status_bad ? kBlood : kGold, 1.0f,
             DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
}

std::wstring Painter::when(long long t)
{
    if (t <= 0) return L"";
    time_t tt = (time_t)t;
    tm lt;
    localtime_s(&lt, &tt);
    wchar_t b[32];
    wcsftime(b, 32, L"%Y-%m-%d %H:%M", &lt);
    return b;
}

} // namespace launcher
