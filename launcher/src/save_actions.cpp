#include "app.h"

#include <filesystem>

namespace launcher {


// --- the Saves page -----------------------------------------------------------------------------------------------

// The Xbox hard disk the game uses (launcher.ini hdd, relative to the launcher's folder; default savedata beside it)
std::wstring save_hdd()
{
    std::wstring h = ini_get(L"hdd", (g.dir + L"\\savedata").c_str());
    if (h.size() < 2 || (h[1] != L':' && h[0] != L'\\')) h = g.dir + L"\\" + h;
    wchar_t full[1024]; // one written with / or .. (launcher.ini is the player's to edit): as the game program takes it
    const DWORD n = GetFullPathNameW(h.c_str(), 1024, full, nullptr);
    return n && n < 1024 ? std::wstring(full, n) : h;
}
// Each game's backups: Ninja Gaiden's folders as before, Dead or Alive's by saves title (as its launcher kept them)
std::wstring backup_root() { return g.dir + L"\\" + (game().backups ? std::wstring(game().backups) : L"savedata_backups\\" + saves_title()); }
// Whether a game runs: its window class (d3d/host.cpp; every game program's). Never while a picture is drawn (--snap): the
// pictures are compared with the earlier ones, and a test run of another game (the Dead or Alive checks) would show its note.
// --as-running (tests): drawn as if one did.
bool game_running() { return g.snapping ? g.as_running : FindWindowW(L"BlackLoaderWindow", nullptr) != nullptr; }
// With the folders above it: a game's saves may be set anywhere, and most games' backups are a folder of savedata_backups, itself
// not there before the first backup (CreateDirectory makes the last folder only, so the button did nothing)
void open_folder(const std::wstring &dir)
{
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    ShellExecuteW(g.hwnd, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void refresh_saves()
{
    g.slots = saves::slots(saves::our_root(save_hdd()));
    g.same_number.clear(); // 2004 names its saves "SAVE GAME NO01": how it files them is not checked here
    if (game().same_number) g.same_number = saves::same_number(g.slots);
    g.dup_rows.clear();
    for (auto &grp : g.same_number)
        for (saves::Slot &sl : grp) {
            sl.here = saves::signed_here(saves::our_root(save_hdd()), sl.folder); // a hint which one was copied in
            if ((int)g.dup_rows.size() < kDupRowsMax) g.dup_rows.push_back(sl);
        }
    g.dup_pick = -1; // rows may have moved: a confirmation open for one is closed
    if (g.ask == kAskRemoveDup) g.ask = 0;
    g.backups = saves::backups(backup_root());
    g.saves_read = true;
}

void saves_result(bool ok, const std::wstring &msg)
{
    g.save_status = msg;
    g.save_status_bad = !ok;
}

// 0 back up now; kAskRestore / kAskImport / kAskImportFolder / kAskExport once confirmed. What gets replaced is moved into a backup first.
void saves_action(int what)
{
    if (game_running()) return saves_result(false, S(Str::GameRunning));
    std::wstring ours = saves::our_root(save_hdd()), xr = saves::xrevive_root(ini_get(L"xrevive")), made, err;
    bool ok = false;
    Str done = Str::BackupDone;
    if (what == 0) ok = saves::backup(ours, backup_root(), L"", &made, &err);
    if (what == kAskRestore && g.restore_index >= 0 && g.restore_index < (int)g.backups.size())
        ok = saves::replace(g.backups[g.restore_index].dir, ours, backup_root(), L"before-restore", &made, &err), done = Str::RestoreDone;
    if (what == kAskImport) ok = saves::replace(xr, ours, backup_root(), L"before-import", &made, &err), done = Str::ImportDone;
    if (what == kAskImportFolder) {
        if (g.import_root.empty()) return saves_result(false, S(Str::ImportNone));
        ok = saves::replace(g.import_root, ours, backup_root(), L"before-import", &made, &err), done = Str::ImportDone;
    }
    if (what == kAskExport) ok = saves::replace(ours, xr, backup_root(), L"xrevive-before-export", &made, &err), done = Str::ExportDone;
    if (what == kAskRemoveDup) { // one of the saves claiming a slot number: checked again on the disk, to the Recycle Bin
        if (g.dup_pick < 0 || g.dup_pick >= (int)g.dup_rows.size()) return refresh_saves();
        const saves::Slot rm = g.dup_rows[g.dup_pick];
        bool changed = false;
        ok = saves::remove_duplicate(ours, rm.folder, rm.name, &err, &changed);
        wchar_t r[1024];
        if (ok) swprintf(r, 1024, S(Str::RemoveDupDone), rm.name.c_str(), rm.folder.c_str());
        else if (changed) swprintf(r, 1024, S(Str::RemoveDupChanged), err.c_str());
        else swprintf(r, 1024, S(Str::SavesFailed), err.c_str());
        saves_result(ok, r);
        refresh_saves();
        return;
    }
    if (what == kAskResign) {
        int n = 0;
        if (!save_signing()) return;
        ok = saves::resign(ours, backup_root(), save_signing(), &n, &made, &err);
        wchar_t r[1024];
        if (ok && n) swprintf(r, 1024, S(Str::ResignDone), n, made.c_str());
        else if (ok) wcscpy_s(r, S(Str::ResignNone));
        else swprintf(r, 1024, S(Str::SavesFailed), err.c_str());
        saves_result(ok, r);
        refresh_saves();
        return;
    }
    wchar_t b[1024];
    swprintf(b, 1024, S(ok ? (made.empty() && done != Str::BackupDone ? Str::SavesDoneNoneMoved : done) : Str::SavesFailed),
             ok ? made.c_str() : err.c_str());
    saves_result(ok, b);
    refresh_saves();
}

} // namespace launcher
