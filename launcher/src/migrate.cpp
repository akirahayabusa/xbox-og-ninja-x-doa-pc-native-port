#include "migrate.h"

#include "app.h"

#include <shlobj.h>

namespace launcher {
namespace migrate {

namespace {

// A path from the old folder's launcher.ini: relative ones are from that folder
std::wstring from_dir(const std::wstring &dir, const std::wstring &p)
{
    return p.size() > 1 && (p[1] == L':' || p[0] == L'\\') ? p : dir + L"\\" + p;
}

std::wstring old_ini(const std::wstring &dir, const wchar_t *key)
{
    wchar_t v[1024] = L"";
    GetPrivateProfileStringW(L"launcher", key, L"", v, 1024, (dir + L"\\launcher.ini").c_str());
    return v;
}

bool read_bytes(const std::wstring &path, std::vector<char> *out)
{
    FILE *f = _wfopen(path.c_str(), L"rb");
    if (!f) return false;
    char b[4096];
    size_t n;
    out->clear();
    while ((n = fread(b, 1, sizeof b, f)) > 0) out->insert(out->end(), b, b + n);
    fclose(f);
    return true;
}

// A console in a save folder: there, registered (online_registered.txt: "serial = " and the EEPROM's 12 digits at
// 0x34, the loader's registered_here), and its gamertags when the game program can tell (--online-check)
Console console_in(const std::wstring &hdd)
{
    Console c;
    std::vector<char> ee, reg;
    c.have = read_bytes(hdd + L"\\online_eeprom.bin", &ee) && ee.size() >= 0x40 && exists(hdd + L"\\online_accounts.bin");
    if (!c.have) return c;
    c.registered = read_bytes(hdd + L"\\online_registered.txt", &reg) && reg.size() >= 21 && !memcmp(reg.data(), "serial = ", 9) &&
                   !memcmp(reg.data() + 9, ee.data() + 0x34, 12);
    if (exists(game_exe())) {
        auto r = online_tool(L"--online-check", L"migrate_check.txt", 10000, hdd);
        if (r.count("local") && r["local"][0] == "ok") c.accounts = r.count("local_account") ? (int)r["local_account"].size() : 0;
    }
    return c;
}

// Copies a folder (with what is in it) into `into`, keeping its name
bool copy_folder(const std::wstring &from, const std::wstring &into)
{
    SHCreateDirectoryExW(nullptr, into.c_str(), nullptr);
    std::wstring f = from, t = into;
    f.push_back(L'\0'); // SHFileOperation's lists end with two nulls
    t.push_back(L'\0');
    SHFILEOPSTRUCTW op = {};
    op.wFunc = FO_COPY;
    op.pFrom = f.c_str();
    op.pTo = t.c_str();
    op.fFlags = FOF_NOCONFIRMATION | FOF_NOCONFIRMMKDIR | FOF_NOERRORUI | FOF_SILENT;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
}

std::vector<std::wstring> subfolders(const std::wstring &dir)
{
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L".."))
            out.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return out;
}

// A game's backups folder (relative to the package; save_actions.cpp backup_root for the shown game)
std::wstring backups_of(int m, const std::wstring &title)
{
    return kGames[m].backups ? std::wstring(kGames[m].backups) : L"savedata_backups\\" + title;
}

// The titles a game's saves are kept under (Dead or Alive 3's European disc has its own: games.cpp saves_title)
std::vector<std::wstring> titles_of(int m)
{
    std::vector<std::wstring> t = {kGames[m].title_id};
    if (!wcscmp(kGames[m].key, L"doa3")) t.push_back(L"4D53002D");
    return t;
}

const wchar_t *const kConsoleFiles[] = {L"online_eeprom.bin", L"online_accounts.bin", L"online_registered.txt"};

std::wstring console_words(const Console &c)
{
    std::wstring s = S(c.registered ? Str::ConsoleRegistered : Str::ConsoleNotRegistered);
    if (c.accounts >= 0) {
        wchar_t b[64];
        swprintf(b, 64, S(Str::ConsoleAccounts), c.accounts);
        s += b;
    }
    return s;
}

std::wstring join(const std::vector<std::wstring> &v)
{
    std::wstring s;
    for (const std::wstring &x : v) s += (s.empty() ? L"" : S(Str::ListComma)) + x;
    return s;
}

// Windows' graphics preference for a program (Settings > Display > Graphics: "GpuPreference=n;"), kept by its path
const wchar_t kGpuKey[] = L"Software\\Microsoft\\DirectX\\UserGpuPreferences";
std::wstring gpu_pref(const std::wstring &exe)
{
    wchar_t v[128] = L"";
    DWORD size = sizeof v - sizeof(wchar_t), type = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, kGpuKey, exe.c_str(), RRF_RT_REG_SZ, &type, v, &size)) return L"";
    return v;
}

// The drive a path is on ("E:\", a mounted folder's own path): a folder moves on it by a rename
std::wstring volume_of(const std::wstring &path)
{
    wchar_t v[MAX_PATH] = L"";
    return GetVolumePathNameW(path.c_str(), v, MAX_PATH) ? std::wstring(v) : L"";
}

bool empty_folder(const std::wstring &dir)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool empty = true;
    do
        if (wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..")) empty = false;
    while (empty && FindNextFileW(h, &fd));
    FindClose(h);
    return empty;
}

// a inside b, or the same (paths without a trailing backslash)
bool within(const std::wstring &a, const std::wstring &b)
{
    return a.size() >= b.size() && !_wcsnicmp(a.c_str(), b.c_str(), b.size()) && (a.size() == b.size() || a[b.size()] == L'\\');
}

// A folder off the disk for good (a half-made copy of ours; never the player's)
void remove_tree(const std::wstring &dir)
{
    std::wstring f = dir;
    f.push_back(L'\0');
    SHFILEOPSTRUCTW op = {};
    op.wFunc = FO_DELETE;
    op.pFrom = f.c_str();
    op.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
    SHFileOperationW(&op);
}

// The old folder into the Recycle Bin (as an image after its install: the player can take it back)
bool recycle(const std::wstring &dir)
{
    std::wstring f = dir;
    f.push_back(L'\0');
    SHFILEOPSTRUCTW op = {};
    op.wFunc = FO_DELETE;
    op.pFrom = f.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted && !exists(dir);
}

struct CopyState {
    install::Progress *pr;
    uint64_t base; // the bytes of the files before this one
};
DWORD CALLBACK copy_progress(LARGE_INTEGER, LARGE_INTEGER done, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD, HANDLE, HANDLE, LPVOID c)
{
    CopyState *s = (CopyState *)c;
    s->pr->done = s->base + (uint64_t)done.QuadPart;
    return s->pr->cancel ? PROGRESS_CANCEL : PROGRESS_CONTINUE;
}

// Copies the files of from into to (made), counting the bytes into pr; false at the first failure (*why) or a cancel
bool copy_tree(const std::wstring &from, const std::wstring &to, install::Progress &pr, std::wstring *why)
{
    if (!CreateDirectoryW(to.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return *why = to, false;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((from + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        const std::wstring f = from + L"\\" + fd.cFileName, t = to + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ok = copy_tree(f, t, pr, why);
            continue;
        }
        {
            std::lock_guard<std::mutex> l(pr.lock);
            pr.message = fd.cFileName;
        }
        CopyState s = {&pr, pr.done.load()};
        BOOL cancel = FALSE;
        if (!CopyFileExW(f.c_str(), t.c_str(), copy_progress, &s, &cancel, COPY_FILE_FAIL_IF_EXISTS)) ok = false, *why = f;
        else pr.done = s.base + ((uint64_t)fd.nFileSizeHigh << 32 | fd.nFileSizeLow);
    } while (ok && !pr.cancel && FindNextFileW(h, &fd));
    FindClose(h);
    return ok && !pr.cancel;
}

} // namespace

bool scan(const std::wstring &dir_in, Plan *p, std::wstring *why)
{
    *p = Plan();
    std::wstring dir = dir_in;
    while (dir.size() > 3 && (dir.back() == L'\\' || dir.back() == L'/')) dir.pop_back();
    p->dir = dir;
    if (!_wcsicmp(dir.c_str(), g.dir.c_str())) return *why = S(Str::MigrateSame), false;
    for (int m = 0; m < kGameCount; m++)
        if (exists(dir + L"\\" + kGames[m].exe)) p->series[kGames[m].series] = true;
    if (!p->series[0] && !p->series[1]) return *why = S(Str::MigrateNotPort), false;
    auto in_series = [&](int m) { return p->series[kGames[m].series]; };

    // settings: hayabusa.ini, or an older Ninja Gaiden port's black.ini
    for (const wchar_t *name : {kSettingsFile, L"black.ini"})
        if (p->settings.empty() && exists(dir + L"\\" + name)) p->settings = dir + L"\\" + name;
    if (!p->settings.empty()) {
        hini::File f;
        hini::load(p->settings, &f);
        for (const std::string &l : hini::lines(f)) p->setting_lines += !hini::key_of(l).empty();
    }

    // saves and backups, per title (1 and 2 Ultimate share one)
    std::wstring hdd = old_ini(dir, L"hdd");
    p->hdd = hdd.empty() ? dir + L"\\savedata" : from_dir(dir, hdd);
    if (!_wcsicmp(p->hdd.c_str(), save_hdd().c_str())) return *why = S(Str::MigrateSame), false;
    std::vector<std::wstring> seen, seen_backups;
    for (int m = 0; m < kGameCount; m++) {
        if (!in_series(m)) continue;
        for (const std::wstring &t : titles_of(m)) {
            if (std::find(seen.begin(), seen.end(), t) != seen.end()) continue;
            seen.push_back(t);
            saves::set_title(t, kGames[m].tdata_saves);
            if (saves::has_saves(saves::our_root(p->hdd))) p->saves.push_back({m, t});
            const std::wstring b = backups_of(m, t);
            if (std::find(seen_backups.begin(), seen_backups.end(), b) != seen_backups.end()) continue;
            seen_backups.push_back(b);
            for (const std::wstring &sub : subfolders(dir + L"\\" + b))
                if (!exists(g.dir + L"\\" + b + L"\\" + sub)) p->backups.push_back(b + L"\\" + sub);
        }
    }
    saves::set_title(saves_title(), game().tdata_saves); // the shown game's again

    // games installed there and not here (one launcher.ini key may serve two games: 1 and 2 Ultimate)
    std::vector<std::wstring> keys;
    for (int m = 0; m < kGameCount; m++) {
        const GameInfo &gi = kGames[m];
        if (!in_series(m) || exists(game_path(m)) || std::find(keys.begin(), keys.end(), gi.folder_key) != keys.end()) continue;
        const std::wstring v = old_ini(dir, gi.folder_key);
        std::wstring xbe = v.empty() ? dir + L"\\" + gi.folder + L"\\" + gi.xbe : gi.key_holds_folder ? from_dir(dir, v) + L"\\" + gi.xbe : from_dir(dir, v);
        if (!exists(xbe)) continue;
        keys.push_back(gi.folder_key);
        p->games.push_back({m, gi.key_holds_folder ? xbe.substr(0, xbe.size() - wcslen(gi.xbe) - 1) : xbe});
    }

    // where each game would move: its default folder here, when that is empty (or not there) and apart from the old one
    p->move_free = g.test_free_gb >= 0 ? (uint64_t)(g.test_free_gb * 1073741824.0) : free_space(g.dir);
    for (const auto &t : p->games) {
        GameMove mv;
        mv.game = t.first;
        mv.from = kGames[t.first].key_holds_folder ? t.second : t.second.substr(0, t.second.find_last_of(L"\\/"));
        mv.to = g.dir + L"\\" + kGames[t.first].folder;
        mv.same_drive = !_wcsicmp(volume_of(mv.from).c_str(), volume_of(g.dir).c_str());
        if (mv.from.size() <= 3 || within(mv.from, mv.to) || within(mv.to, mv.from) || within(g.dir, mv.from))
            mv.blocked = S(Str::MoveNotApart); // a drive's root, or the folders inside each other: nothing to move apart
        else if (exists(mv.to) && !empty_folder(mv.to))
            mv.blocked = S(Str::MoveNotEmpty);
        if (mv.blocked.empty() && !mv.same_drive) mv.bytes = folder_size(mv.from), p->move_bytes += mv.bytes;
        p->moves.push_back(mv);
    }

    // the graphics preference: each game's old program's (Ninja Gaiden Black's oldest package: "Ninja Gaiden Black Any.exe")
    for (int m = 0; m < kGameCount; m++) {
        if (!in_series(m) || !gpu_pref(game_exe_of(m)).empty()) continue;
        std::wstring v = gpu_pref(dir + L"\\" + kGames[m].exe);
        if (v.empty() && m == kBlack) v = gpu_pref(dir + L"\\Ninja Gaiden Black Any.exe");
        if (!v.empty()) p->gpu.push_back({m, v});
    }

    // the online console
    p->old_console = console_in(p->hdd);
    p->here_console = console_in(save_hdd());
    if (p->old_console.have && p->here_console.have) {
        std::vector<char> a, b;
        read_bytes(p->hdd + L"\\online_eeprom.bin", &a);
        read_bytes(save_hdd() + L"\\online_eeprom.bin", &b);
        p->consoles = a == b ? Consoles::Same : Consoles::Both;
    } else {
        p->consoles = p->old_console.have ? Consoles::OnlyOld : p->here_console.have ? Consoles::OnlyHere : Consoles::None;
    }
    if (p->consoles == Consoles::Both) { // registered, then more accounts, then Ninja Gaiden's (the user, 2026-12-12)
        const Console &o = p->old_console, &h = p->here_console;
        if (o.registered != h.registered) p->keep_old = o.registered;
        else if (o.accounts >= 0 && h.accounts >= 0 && o.accounts != h.accounts) p->keep_old = o.accounts > h.accounts;
        else p->keep_old = p->series[kSeriesNg];
    }
    if (!p->setting_lines && p->saves.empty() && p->backups.empty() && p->games.empty() && p->gpu.empty() && p->consoles != Consoles::OnlyOld &&
        p->consoles != Consoles::Both)
        return *why = S(Str::MigrateNothing), false;
    return true;
}

std::wstring describe(const Plan &p)
{
    std::wstring s;
    wchar_t b[1024];
    auto line = [&](Str fmt, const std::wstring &a) {
        swprintf(b, 1024, S(fmt), a.c_str());
        s += b;
        s += L"\n";
    };
    line(Str::MigrateFrom, p.dir);
    if (p.setting_lines) {
        std::vector<std::wstring> series;
        for (int i = 0; i < kSeriesCount; i++)
            if (p.series[i]) series.push_back(S(kSeries[i].name));
        line(Str::MigrateSettings, join(series));
    }
    if (!p.saves.empty()) {
        std::vector<std::wstring> names;
        for (const auto &t : p.saves) names.push_back(S(kGames[t.first].name));
        line(Str::MigrateSaves, join(names));
    }
    if (!p.backups.empty()) line(Str::MigrateBackups, std::to_wstring(p.backups.size()));
    if (!p.games.empty()) {
        std::vector<std::wstring> names;
        for (const auto &t : p.games) // every game in that folder (1 and 2 Ultimate share one)
            for (int m = 0; m < kGameCount; m++)
                if (!wcscmp(kGames[m].folder_key, kGames[t.first].folder_key)) names.push_back(S(kGames[m].name));
        line(Str::MigrateGames, join(names));
    }
    if (!p.moves.empty()) { // the choice is the confirmation's control (below); what each way does
        for (const GameMove &mv : p.moves) {
            std::wstring names; // every game in that folder (1 and 2 Ultimate share one)
            for (int m = 0; m < kGameCount; m++)
                if (!wcscmp(kGames[m].folder_key, kGames[mv.game].folder_key)) names += (names.empty() ? L"" : S(Str::ListComma)) + std::wstring(S(kGames[m].name));
            wchar_t how[256];
            if (!mv.blocked.empty()) swprintf(how, 256, S(Str::MoveCannot), mv.blocked.c_str());
            else if (mv.same_drive) swprintf(how, 256, L"%ls", S(Str::MoveSameDrive));
            else swprintf(how, 256, S(Str::MoveOtherDrive), mv.bytes / 1073741824.0);
            swprintf(b, 1024, S(Str::MoveLine), names.c_str(), mv.to.c_str(), how);
            s += b;
            s += L"\n";
        }
        s += S(Str::MoveWarn);
        s += L"\n";
        if (p.move_bytes) {
            swprintf(b, 1024, S(p.move_bytes <= p.move_free ? Str::MoveSpace : Str::MoveNoSpace), p.move_bytes / 1073741824.0,
                     p.move_free == kSpaceUnknown ? 0.0 : p.move_free / 1073741824.0);
            s += b;
            s += L"\n";
        }
    }
    if (!p.gpu.empty()) {
        std::vector<std::wstring> names;
        for (const auto &t : p.gpu) names.push_back(S(kGames[t.first].name));
        line(Str::MigrateGpu, join(names));
    }
    if (p.consoles == Consoles::OnlyOld) line(Str::MigrateConsoleCopy, console_words(p.old_console));
    if (p.consoles == Consoles::Same) line(Str::MigrateConsoleSame, L"");
    if (p.consoles == Consoles::Both) line(Str::MigrateConsoleBoth, L"");
    s += S(Str::MigrateUntouched);
    if (unsaved()) s += S(Str::MigrateUnsaved);
    return s;
}

// The console choice's two rows (the confirmation's control)
std::wstring console_choice(const Plan &p, bool old)
{
    wchar_t b[256];
    swprintf(b, 256, S(old ? Str::MigrateKeepOld : Str::MigrateKeepHere), console_words(old ? p.old_console : p.here_console).c_str());
    return b;
}

bool can_move(const Plan &p)
{
    bool any = false;
    for (const GameMove &mv : p.moves) any = any || mv.blocked.empty();
    return any && (p.move_bytes == 0 || p.move_free == kSpaceUnknown || p.move_bytes <= p.move_free);
}

void move_games(const std::vector<GameMove> &moves, install::Progress &pr, std::vector<MoveResult> *out)
{
    for (const GameMove &mv : moves) {
        MoveResult r;
        r.game = mv.game;
        const GameInfo &gi = kGames[mv.game];
        const std::wstring point = gi.key_holds_folder ? mv.to : mv.to + L"\\" + gi.xbe; // launcher.ini's value
        if (!mv.blocked.empty() || pr.cancel) {
            r.note = pr.cancel ? S(Str::MoveCancelled) : mv.blocked;
        } else if (mv.same_drive) {
            RemoveDirectoryW(mv.to.c_str()); // an empty folder of that name (made by an earlier package) is in the way
            if (MoveFileExW(mv.from.c_str(), mv.to.c_str(), 0)) {
                ini_set(gi.folder_key, point);
                r.moved = true;
            } else {
                r.note = S(Str::MoveInUse); // a file open (the old launcher, a game), or the folder not ours to move
            }
        } else {
            std::wstring why;
            {
                std::lock_guard<std::mutex> l(pr.lock);
                pr.message.clear();
            }
            const bool made = !exists(mv.to);
            if (!copy_tree(mv.from, mv.to, pr, &why)) {
                remove_tree(mv.to); // the half-made copy (the folder was not there, or empty: as it was)
                if (!made) CreateDirectoryW(mv.to.c_str(), nullptr);
                wchar_t b[1024];
                swprintf(b, 1024, S(Str::MoveCopyFailed), why.c_str());
                r.note = pr.cancel ? S(Str::MoveCancelled) : b;
            } else if (!install::check_game(mv.to).ok()) { // the copy does not check out: it goes, the game stays
                remove_tree(mv.to);
                if (!made) CreateDirectoryW(mv.to.c_str(), nullptr);
                r.note = S(Str::MoveCheckFailed);
            } else {
                ini_set(gi.folder_key, point); // pointed at before the old one goes
                r.moved = true;
                if (!recycle(mv.from)) {
                    wchar_t b[1024];
                    swprintf(b, 1024, S(Str::MoveOldStays), mv.from.c_str());
                    r.note = b;
                }
            }
        }
        pr.files = pr.files + 1;
        out->push_back(r);
    }
    pr.state = pr.cancel ? 4 : 2;
}

bool apply(const Plan &p, std::wstring *report)
{
    std::vector<std::wstring> done, failed;
    if (unsaved()) save_settings(); // the page's changes first: the old values go over what is saved

    // settings: each game of its series takes the lines that apply to it; a shared key only where there is none here
    if (!p.settings.empty()) {
        hini::File old, now;
        bool ok = hini::load(p.settings, &old);
        ok = hini::load_for_change(settings_path(), &now) && ok;
        for (int m = 0; ok && m < kGameCount; m++) {
            if (!p.series[kGames[m].series]) continue;
            const char *s = kGames[m].section;
            for (const std::string &l : hini::lines_for(old, s)) {
                const std::string k = hini::key_of(l);
                if (k.empty()) continue;
                if (hini::is_global(k) ? hini::get(now, s, k).empty() : hini::applies(s, k, hini::value_of(l))) hini::set_line(now, s, k, l);
            }
        }
        (ok && hini::save(settings_path(), now) ? done : failed).push_back(S(Str::MigratedSettings));
    }

    // saves: this folder's moved into a backup, then the old folder's copied in
    bool saves_ok = true;
    for (const auto &t : p.saves) {
        saves::set_title(t.second, kGames[t.first].tdata_saves);
        std::wstring made, err;
        saves_ok = saves::replace(saves::our_root(p.hdd), saves::our_root(save_hdd()), g.dir + L"\\" + backups_of(t.first, t.second),
                                  L"before-migrate", &made, &err) && saves_ok;
    }
    saves::set_title(saves_title(), game().tdata_saves);
    if (!p.saves.empty()) (saves_ok ? done : failed).push_back(S(Str::MigratedSaves));
    bool backups_ok = true;
    for (const std::wstring &b : p.backups) {
        const std::wstring to = g.dir + L"\\" + b.substr(0, b.rfind(L'\\'));
        backups_ok = copy_folder(p.dir + L"\\" + b, to) && backups_ok;
    }
    if (!p.backups.empty()) (backups_ok ? done : failed).push_back(S(Str::MigratedBackups));

    // games: launcher.ini points at them; the shown game, when it is one of them, is read again (its Play button, the
    // install folder), as choosing a game does
    for (const auto &t : p.games) {
        ini_set(kGames[t.first].folder_key, t.second);
        if (!wcscmp(kGames[t.first].folder_key, game().folder_key)) {
            g.game = saved_game();
            set_dest(folder_of(g.game));
        }
    }
    if (!p.games.empty()) done.push_back(S(Str::MigratedGames));

    // the graphics preference: by the program's path, so the old folder's does not hold for this one's
    if (!p.gpu.empty()) {
        bool ok = true;
        for (const auto &t : p.gpu)
            ok = !RegSetKeyValueW(HKEY_CURRENT_USER, kGpuKey, game_exe_of(t.first).c_str(), REG_SZ, t.second.c_str(),
                                  (DWORD)((t.second.size() + 1) * sizeof(wchar_t))) && ok;
        (ok ? done : failed).push_back(S(Str::MigratedGpu));
    }

    // the online console: the old one copied in (when none is here, or the player kept it over this one: this one's
    // files moved into savedata\online_console_before_migrate (2, 3, ...: an earlier one stays) first, and back should the
    // old one not come in whole); the dashboard when there is none here
    const std::wstring hdd = save_hdd();
    if (p.consoles == Consoles::OnlyOld || (p.consoles == Consoles::Both && p.keep_old)) {
        bool ok = true;
        SHCreateDirectoryExW(nullptr, hdd.c_str(), nullptr);
        const std::wstring kept = hdd + L"\\online_console_before_migrate";
        std::wstring keep = kept;
        for (int i = 2; exists(keep); i++) keep = kept + std::to_wstring(i);
        if (p.consoles == Consoles::Both) {
            SHCreateDirectoryExW(nullptr, keep.c_str(), nullptr);
            for (const wchar_t *f : kConsoleFiles)
                if (exists(hdd + L"\\" + f))
                    ok = MoveFileExW((hdd + L"\\" + f).c_str(), (keep + L"\\" + f).c_str(), 0) && ok;
        }
        std::vector<std::wstring> copied;
        for (const wchar_t *f : kConsoleFiles)
            if (ok && exists(p.hdd + L"\\" + f)) {
                copied.push_back(hdd + L"\\" + f);
                ok = CopyFileW((p.hdd + L"\\" + f).c_str(), copied.back().c_str(), FALSE) != 0;
            }
        if (!ok) { // half of one console and half of another is none: this one's back as it was
            for (const std::wstring &f : copied) DeleteFileW(f.c_str());
            for (const wchar_t *f : kConsoleFiles)
                if (exists(keep + L"\\" + f)) MoveFileExW((keep + L"\\" + f).c_str(), (hdd + L"\\" + f).c_str(), 0);
            RemoveDirectoryW(keep.c_str()); // (empty now; one that is not stays)
        }
        if (ok && !exists(hdd + L"\\Partition2\\xodash\\xonlinedash.xbe") && exists(p.hdd + L"\\Partition2\\xodash\\xonlinedash.xbe"))
            for (const wchar_t *f : {L"xodash", L"fonts", L"Audio", L"xboxdash.xbe"})
                if (exists(p.hdd + L"\\Partition2\\" + f)) ok = copy_folder(p.hdd + L"\\Partition2\\" + f, hdd + L"\\Partition2") && ok;
        (ok ? done : failed).push_back(S(Str::MigratedConsole));
    }

    g.online_for.clear(); // look again: the console, the saves, the games
    g.saves_read = false;
    g.dlc_read = false;
    g.checked_game.clear(); // the game's folder may be the same path as before, with a game in it now
    check_game();
    wchar_t b[1024];
    if (failed.empty()) swprintf(b, 1024, S(Str::MigrateDone), join(done).c_str());
    else swprintf(b, 1024, S(Str::MigrateFailed), join(failed).c_str());
    *report = b;
    return failed.empty();
}

} // namespace migrate
} // namespace launcher
