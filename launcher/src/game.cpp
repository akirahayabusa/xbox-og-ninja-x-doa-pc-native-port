#include "app.h"
#include "command_line.h"
#include <knownfolders.h>
#include <shlobj.h>

namespace launcher {


// A game program's options as Play gives them (a desktop shortcut too): launcher.ini's hdd = the Xbox hard disk (default
// savedata next to the program); args = extra options (development: a log and a command file elsewhere), which then
// replace the default log in logs\; then the game. Display settings come from hayabusa.ini.
std::wstring game_options(int m, const std::wstring &game)
{
    std::wstring hdd = ini_get(L"hdd", (g.dir + L"\\savedata").c_str()), args = ini_get(L"args");
    std::wstring cmd = L"--hdd " + quoted(hdd) + L" ";
    if (args.empty()) {
        CreateDirectoryW((g.dir + L"\\logs").c_str(), nullptr);
        cmd += L"--log " + quoted(g.dir + L"\\logs\\" + kGames[m].log) + L" ";
    } else {
        cmd += args + L" ";
    }
    return cmd + quoted(game);
}

// A shortcut that starts game m as Play does, without the launcher: on the desktop (dir empty) or in dir, named by the
// game (its name in the language shown); replaces one of that name
bool make_shortcut(int m, const std::wstring &dir)
{
    std::wstring where = dir;
    if (where.empty()) {
        PWSTR desk = nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &desk))) return false;
        where = desk;
        CoTaskMemFree(desk);
    }
    std::wstring name = S(kGames[m].name);
    for (wchar_t &c : name)
        if (wcschr(L"\\/:*?\"<>|", c)) c = L' ';
    const std::wstring exe = game_exe_of(m), args = game_options(m, game_path(m));
    IShellLinkW *sl = nullptr;
    IPersistFile *pf = nullptr;
    bool ok = SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sl))) &&
              SUCCEEDED(sl->SetPath(exe.c_str())) && SUCCEEDED(sl->SetArguments(args.c_str())) &&
              SUCCEEDED(sl->SetWorkingDirectory(g.dir.c_str())) && SUCCEEDED(sl->SetIconLocation(exe.c_str(), 0)) &&
              SUCCEEDED(sl->SetDescription(S(kGames[m].name))) && SUCCEEDED(sl->QueryInterface(IID_PPV_ARGS(&pf))) &&
              SUCCEEDED(pf->Save((where + L"\\" + name + L".lnk").c_str(), TRUE));
    if (pf) pf->Release();
    if (sl) sl->Release();
    return ok;
}

// Moving in: a folder chosen, read into a plan, the plan confirmed (kAskMigrate), then done
void migrate_pick()
{
    std::wstring dir;
    if (installing() || !pick(true, &dir, nullptr)) return;
    std::wstring why;
    g.migrate_result.clear();
    if (!migrate::scan(dir, &g.migrate, &why)) {
        g.migrate_result = why, g.migrate_bad = true;
        return;
    }
    g.ask = kAskMigrate;
}
void migrate_now()
{
    if (installing()) return; // the install takes g.dest when it ends (install_finished); migrating may change it
    if (game_running()) {
        g.migrate_result = S(Str::GameRunning), g.migrate_bad = true;
        return;
    }
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    g.migrate_bad = !migrate::apply(g.migrate, &g.migrate_result);
    SetCursor(old);
    if (!g.migrate.move || !migrate::can_move(g.migrate)) return;
    // the games chosen to move here: on the worker, as an install (Play, the game switches and moving in wait for it;
    // closing asks); until each is moved, launcher.ini points at it where it was (apply)
    g.moved.clear();
    g.moving_games = true;
    g.prog.total = std::max<uint64_t>(1, g.migrate.move_bytes), g.prog.done = 0;
    g.prog.files = 0, g.prog.file_count = (int)g.migrate.moves.size();
    g.prog.cancel = false;
    g.prog.state = 1;
    g.install_note.clear();
    g.migrate_result += L"  " + std::wstring(S(Str::MoveStarted));
    const std::vector<migrate::GameMove> moves = g.migrate.moves;
    g.worker = std::thread([moves] { migrate::move_games(moves, g.prog, &g.moved); });
    SetTimer(g.hwnd, kTimerInstall, 100, nullptr);
}

// The games' move is over (or stopped): the shown game read again where launcher.ini now points, and what happened
static void moves_finished()
{
    g.moving_games = false;
    std::wstring moved, stayed;
    bool bad = false;
    for (const migrate::MoveResult &r : g.moved) {
        std::wstring names; // every game of that folder (1 and 2 Ultimate)
        for (int m = 0; m < kGameCount; m++)
            if (!wcscmp(kGames[m].folder_key, kGames[r.game].folder_key)) names += (names.empty() ? L"" : S(Str::ListComma)) + std::wstring(S(kGames[m].name));
        if (r.moved) moved += (moved.empty() ? L"" : S(Str::ListComma)) + names;
        wchar_t b[1024];
        if (!r.note.empty()) {
            swprintf(b, 1024, S(Str::MoveStayedLine), names.c_str(), r.note.c_str());
            stayed += (stayed.empty() ? L"" : L" ") + std::wstring(b);
            bad = true;
        }
    }
    std::wstring report;
    if (!moved.empty()) {
        wchar_t b[1024];
        swprintf(b, 1024, S(Str::MovedHere), moved.c_str());
        report = b;
    }
    g.migrate_result = report + (report.empty() || stayed.empty() ? L"" : L" ") + stayed;
    g.migrate_bad = bad;
    g.game = saved_game(); // the shown game's folder, moved or not (as choosing a game does)
    set_dest(folder_of(g.game));
    g.checked_game.clear();
    check_game();
}

void launch_game()
{
    if (resigning()) { // the game would read saves being written
        saves_result(false, S(Str::ResignBusy));
        MessageBeep(MB_ICONWARNING);
        return;
    }
    if (installing() || !exists(game_exe()) || !exists(g.game) || g.game_other) {
        MessageBeep(MB_ICONWARNING);
        return;
    }
    if (g.setup_proc) { // the dashboard or the Setup Assistant has the console open: a game beside it would write over what it makes
        g.launch_error = S(g.setup_is_dash ? Str::DashRunning : Str::RegisterRunning);
        MessageBeep(MB_ICONWARNING);
        return;
    }
    std::wstring cmd = quoted(game_exe()) + L" " + game_options(g.module, g.game);
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, g.dir.c_str(), &si, &pi)) {
        // an antivirus' block, the program gone or damaged: Windows' words for it, and what to do
        const DWORD e = GetLastError();
        wchar_t *why = nullptr;
        const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
        // in the launcher's language where Windows has it (an English launcher on a Chinese Windows), else Windows' own
        if (g_lang != Lang::En || !FormatMessageW(flags, nullptr, e, MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), (wchar_t *)&why, 0, nullptr))
            FormatMessageW(flags, nullptr, e, 0, (wchar_t *)&why, 0, nullptr);
        std::wstring w = why ? why : L"";
        if (why) LocalFree(why);
        while (!w.empty() && (w.back() == L'\n' || w.back() == L'\r' || w.back() == L' ')) w.pop_back();
        const size_t at = w.find(L"%1"); // some of Windows' texts name the program as %1
        if (at != std::wstring::npos) w.replace(at, 2, kGames[g.module].exe);
        wchar_t b[1024];
        swprintf(b, 1024, S(Str::LaunchFailed), w.c_str(), (unsigned)e);
        g.launch_error = b;
        MessageBeep(MB_ICONWARNING);
        return;
    }
    g.launch_error.clear();
    AllowSetForegroundWindow(pi.dwProcessId); // the game's window comes to the front (d3d/host.cpp ui_thread)
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    PostQuitMessage(0); // the game's window takes over
}

// --- install --------------------------------------------------------------------------------------------------------

std::wstring folder_of(const std::wstring &p) { return p.substr(0, p.find_last_of(L"\\/")); }

// The game folder's check (SHA-256 of default.xbe and its programs), redone only when the folder changes
void check_game()
{
    std::wstring dir = folder_of(g.game);
    if (dir == g.checked_game) return;
    g.checked_game = dir;
    g.game_check = exists(g.game) ? install::check_game(dir) : install::GameCheck{};
    g.game_ok = g.game_check.ok();
    g.game_edition = g.game_ok ? g.game_check.edition : install::Edition::None;
    g.game_other = g.game_ok && !(games_of(g.game_edition) & 1u << g.module);
    if (g.game_other) g.game_ok = false;
    saves::set_title(saves_title(), game().tdata_saves); // Dead or Alive 3's European disc files its saves under a title of its own
}

// What a check found wrong, in the player's language
std::wstring fault_text(const install::GameCheck &c)
{
    wchar_t b[160];
    switch (c.fault) {
    case install::Fault::Ok: return L"";
    case install::Fault::NoXbe: return S(Str::FaultNoXbe);
    case install::Fault::UnknownXbe: return S(Str::FaultUnknownXbe);
    case install::Fault::MissingFile: swprintf(b, 160, S(Str::FaultMissing), c.file.c_str()); return b;
    case install::Fault::OtherFile: swprintf(b, 160, S(Str::FaultOther), c.file.c_str()); return b;
    }
    return L"";
}

// A folder or a file (filter: the file types offered first, default disc images)
bool pick(bool folder, std::wstring *out, const COMDLG_FILTERSPEC *filter)
{
    IFileOpenDialog *d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return false;
    DWORD opt = 0;
    d->GetOptions(&opt);
    d->SetOptions(opt | FOS_FORCEFILESYSTEM | (folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
    COMDLG_FILTERSPEC spec[] = {filter ? *filter : COMDLG_FILTERSPEC{S(Str::ImageFilter), L"*.iso"}, {L"*.*", L"*.*"}};
    if (!folder) d->SetFileTypes(2, spec);
    bool ok = false;
    IShellItem *item = nullptr;
    PWSTR path = nullptr;
    if (SUCCEEDED(d->Show(g.hwnd)) && SUCCEEDED(d->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
        *out = path;
        ok = true;
    }
    if (path) CoTaskMemFree(path);
    release(item);
    release(d);
    return ok;
}
bool room_by_write(const std::wstring &dir)
{
    static std::wstring last_dir;
    static ULONGLONG last_at;
    static bool last_room;
    ULONGLONG now = GetTickCount64();
    if (dir == last_dir && last_at && now - last_at < 10000) return last_room;
    last_dir = dir, last_at = now ? now : 1;
    std::wstring path = dir + L"\\ngb_space_probe.tmp";
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (h == INVALID_HANDLE_VALUE) return last_room = false;
    std::vector<uint8_t> block(1u << 20);
    DWORD wrote = 0;
    last_room = WriteFile(h, block.data(), (DWORD)block.size(), &wrote, nullptr) && wrote == block.size() && FlushFileBuffers(h);
    CloseHandle(h);
    DeleteFileW(path.c_str());
    return last_room;
}
uint64_t free_space(std::wstring dir)
{
    ULARGE_INTEGER avail, size, free_on_disk;
    while (!dir.empty()) {
        if (GetDiskFreeSpaceExW(dir.c_str(), &avail, &size, &free_on_disk)) {
            if (avail.QuadPart) return avail.QuadPart; // free to us, as before (a quota / root-reserved space does not count)
            break;
        }
        size_t s = dir.find_last_of(L"\\/");
        if (s == std::wstring::npos) break;
        dir.resize(s);
    }
    return !dir.empty() && room_by_write(dir) ? kSpaceUnknown : 0;
}

bool installing() { return g.prog.state == 1; }

// The image chosen: checked inside before anything is written (install::identify_image). Only a good copy of this
// page's game can be installed; anything else says what it is and where it goes instead.
void set_image(const std::wstring &p)
{
    g.iso = p;
    g.offer_delete = false;
    const install::ImageInfo im = install::identify_image(p);
    g.iso_need = 0;
    g.status_bad = true;
    if (im.kind == install::ImageKind::NotXbox) g.status = S(Str::NotAnImage);
    else if (im.kind == install::ImageKind::DlcInstaller) g.status = S(Str::ImageIsDlc);
    else if (im.kind != install::ImageKind::Game) g.status = S(Str::ImageNotGame);
    else if (games_of(im.check.edition) && !(games_of(im.check.edition) & 1u << g.module)) {
        // another game's image: that game shown, the image chosen there (it installs into that game's folder), as Dead or
        // Alive's launcher did; Ninja Gaiden's asked the player to switch (docs/37 §4)
        const int m = game_for(games_of(im.check.edition));
        switch_module(m);
        if (g.module != m) { // not switched (an install running)
            g.status = S(kGames[m].is_this);
            return;
        }
        set_image(p);
        if (!g.status_bad) g.status = S(Str::ImageOther);
    }
    else if (!im.check.ok()) {
        wchar_t b[256];
        swprintf(b, 256, S(Str::ImageBroken), fault_text(im.check).c_str());
        g.status = b;
    } else {
        g.iso_need = im.bytes;
        g.status = S(checked_text(im.check.edition));
        g.status_bad = false;
    }
}

void choose_image()
{
    std::wstring p;
    if (installing() || !pick(false, &p)) return;
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT)); // reads default.xbe and its programs out of the image
    set_image(p);
    SetCursor(old);
}

// Bytes in a folder (all files below it)
uint64_t folder_size(const std::wstring &dir)
{
    uint64_t total = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) total += folder_size(dir + L"\\" + fd.cFileName);
        else total += ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return total;
}

bool folder_empty(const std::wstring &dir)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool empty = true;
    do {
        if (wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..")) empty = false;
    } while (empty && FindNextFileW(h, &fd));
    FindClose(h);
    return empty;
}

// The space the install still needs: an existing copy's files are replaced in place
uint64_t space_needed() { return g.iso_need > g.dest_size ? g.iso_need - g.dest_size : 0; }

void set_dest(const std::wstring &d)
{
    g.dest = d;
    g.dest_size = folder_size(d);
}

// "Install" pressed: ask first when the folder already holds a game or other files
void request_install()
{
    if (installing() || !g.iso_need || free_space(g.dest) < space_needed()) return;
    if (game_running() && !folder_empty(g.dest)) { // it may be this folder's game: half of its files would be replaced under it
        g.status = S(Str::InstallGameRunning);
        g.status_bad = true;
        return;
    }
    if (exists(g.dest + L"\\default.xbe") && install::check_game(g.dest).ok()) g.ask = kAskOverwrite;
    else if (!folder_empty(g.dest)) g.ask = kAskNonEmpty;
    else start_install();
}

void start_install()
{
    if (installing() || !g.iso_need || free_space(g.dest) < space_needed()) return;
    if (g.worker.joinable()) g.worker.join();
    g.prog.done = 0;
    g.prog.files = 0;
    g.prog.cancel = false;
    g.prog.state = 1;
    g.status.clear();
    g.install_note.clear();
    g.offer_delete = false;
    std::wstring iso = g.iso, dest = g.dest;
    g.worker = std::thread([iso, dest] { install::extract(iso, dest, g.prog); });
    SetTimer(g.hwnd, kTimerInstall, 100, nullptr);
}

// The worker stopped (timer): take the result
void install_finished()
{
    KillTimer(g.hwnd, kTimerInstall);
    if (g.worker.joinable()) g.worker.join();
    g.install_note.clear();
    if (g.ask == kAskCloseInstalling) g.ask = 0; // the install it asked about is over
    if (g.moving_games) return moves_finished(); // the worker moved games in (migrate_now), it installed nothing
    int st = g.prog.state;
    if (st == 2) {
        g.game = game_in(g.dest);
        remember_game_folder(g.dest);
        g.status = S(Str::InstallDone);
        g.status_bad = false;
        g.offer_delete = true;
    } else if (st == 4) {
        g.status = S(Str::InstallCancelled);
        g.status_bad = false;
    } else if (g.prog.check_failed) { // every file written, the copy does not check out (a bad write)
        wchar_t b[256];
        swprintf(b, 256, S(Str::InstallCheckFailed), fault_text(install::check_game(g.dest)).c_str());
        g.status = std::wstring(S(Str::InstallFailed)) + b;
        g.status_bad = true;
    } else {
        std::lock_guard<std::mutex> l(g.prog.lock);
        g.status = std::wstring(S(Str::InstallFailed)) + g.prog.message;
        g.status_bad = true;
    }
    g.checked_game.clear(); // the folder changed, whatever the result: its line below is checked again
    check_game();
}

void delete_image()
{
    if (!g.offer_delete) return;
    std::wstring from = g.iso;
    from.push_back(L'\0'); // a double-null-terminated list
    SHFILEOPSTRUCTW op = {};
    op.hwnd = g.hwnd;
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    // to the Recycle Bin: the player can take it back; one too large for the bin is asked about, not deleted for good
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_WANTNUKEWARNING | FOF_SILENT;
    if (SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted) {
        g.status = S(Str::ImageDeleted);
        g.status_bad = false;
        g.offer_delete = false;
        g.iso.clear();
        g.iso_need = 0;
    } else {
        g.status = S(Str::ImageDeleteFailed);
        g.status_bad = true;
    }
}

// About: the shader cache can grow over upgrades; deleting it is safe (the next start compiles again).
void clear_shader_cache()
{
    std::wstring dir = g.dir + L"\\cache\\shaders";
    if (GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(g.hwnd, S(Str::ClearCacheDone), S(Str::ClearCache), MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(g.hwnd, S(Str::ClearCacheConfirm), S(Str::ClearCache), MB_YESNO | MB_ICONWARNING) != IDYES) return;
    std::wstring from = dir;
    from.push_back(L'\0');
    SHFILEOPSTRUCTW op = {};
    op.hwnd = g.hwnd;
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    bool ok = SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
    MessageBoxW(g.hwnd, ok ? S(Str::ClearCacheDone) : S(Str::ClearCacheFailed), S(Str::ClearCache),
                MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONWARNING));
}

// The music row's library (musiclib, music.h): the folder read again, on its own thread (synchronously for --snap); ask:
// the folder was just chosen, so once it is read the conversion is offered (music_ended)
void music_refresh(bool ask)
{
    const std::string v = game_ini("music_dir");
    if (v.empty()) return;
    g.music_ask = ask && !g.snapping;
    musiclib::read(from_utf8(v), save_hdd(), g.dir + L"\\cache\\music", g.snapping);
    if (!g.snapping) SetTimer(g.hwnd, kTimerMusic, 150, nullptr);
}

std::wstring music_time(uint32_t seconds)
{
    wchar_t b[32];
    if (seconds < 90) swprintf(b, 32, S(Str::MusicSeconds), std::max(seconds, 1u));
    else swprintf(b, 32, S(Str::MusicMinutes), (seconds + 30) / 60);
    return b;
}

// Free space on the port's drive, where cache\music is (tests: --test-free GB)
uint64_t music_free() { return g.test_free_gb >= 0 ? (uint64_t)(g.test_free_gb * 1073741824.0) : free_space(g.dir); }

// Room on the port's drive for the waiting conversions, with 64 MB to spare (the drive also holds the saves and the
// shader cache); why: what the row says when there is not
bool music_space_ok(const musiclib::State &s, std::wstring *why)
{
    const uint64_t need = musiclib::bytes_needed(s), have = music_free();
    if (have >= need + (64ull << 20)) return true;
    if (why) {
        wchar_t b[256];
        swprintf(b, 256, S(Str::MusicNoSpace), content_size_text(need).c_str(), content_size_text(have).c_str());
        *why = b;
    }
    return false;
}

// Convert: asked first, saying how many songs, how long and how much space (kAskMusicConvert); nothing when it cannot
// start (the row says why: no space, no encoder, the game running)
void music_convert_request()
{
    const musiclib::State s = musiclib::state();
    if (musiclib::busy() || s.to_convert == 0 || s.no_mf || s.no_encoder || game_running() || !music_space_ok(s, nullptr)) {
        MessageBeep(MB_ICONWARNING);
        return;
    }
    if (s.cancelled) music_convert_start(); // Resume: the user agreed when it started, and stopped it themselves
    else g.ask = kAskMusicConvert;
}

void music_convert_start()
{
    musiclib::convert();
    SetTimer(g.hwnd, kTimerMusic, 150, nullptr); // the row redrawn while it runs, music_ended when done
}

// The music row's work ended: after a folder was chosen, the conversion offered when there is one to do and it can start
void music_ended()
{
    KillTimer(g.hwnd, kTimerMusic);
    const musiclib::State s = musiclib::state();
    if (g.music_ask && !g.ask && s.phase == musiclib::Phase::Idle && s.to_convert > 0 && !s.no_mf && !s.no_encoder &&
        !game_running() && music_space_ok(s, nullptr))
        g.ask = kAskMusicConvert;
    g.music_ask = false;
}

// Play: while the music converts, asked first (its songs would show only from the next start); then as before
void request_start()
{
    if (musiclib::state().phase == musiclib::Phase::Converting) g.ask = kAskMusicStart;
    else if (unsaved()) g.ask = kAskUnsavedStart; // the game reads the saved settings
    else launch_game();
}

// The music row's Clear: music_dir off (a change to save, as the page's others) and the converted songs deleted now
void clear_music()
{
    const std::wstring dir = g.dir + L"\\cache\\music";
    unsigned long long bytes = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do bytes += (unsigned long long)fd.nFileSizeHigh << 32 | fd.nFileSizeLow;
        while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    wchar_t size[32], ask[512];
    swprintf(size, 32, L"%.0f MB", bytes / 1048576.0);
    swprintf(ask, 512, S(Str::MusicClearConfirm), size);
    if (MessageBoxW(g.hwnd, ask, S(Str::MusicRow), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    musiclib::cancel(); // a conversion or a reading going on: its files are about to go
    game_ini_set("music_dir", "");
    if (GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring from = dir;
    from.push_back(L'\0');
    SHFILEOPSTRUCTW op = {};
    op.hwnd = g.hwnd;
    op.wFunc = FO_DELETE;
    op.pFrom = from.c_str();
    op.fFlags = FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    if (SHFileOperationW(&op) || op.fAnyOperationsAborted)
        MessageBoxW(g.hwnd, S(Str::MusicClearFailed), S(Str::MusicRow), MB_OK | MB_ICONWARNING);
}

// The game folder ("Change"): where an install goes and where the game starts from
void set_game_folder(const std::wstring &dir)
{
    g.game = game_in(dir);
    remember_game_folder(dir);
    set_dest(dir);
    g.checked_game.clear();
    check_game();
}

// The game shown (the switches under the brand): its folder, check, saves and install page. remember: launcher.ini keeps
// the choice (not with --module, a test's)
void switch_module(int m, bool remember)
{
    if (m == g.module) return;
    if (resigning()) { // it works on this game's saves (saves::set_title)
        MessageBeep(MB_ICONWARNING);
        return;
    }
    if (installing()) { // the install's folder and game are the shown game's (install_finished): its progress says why
        g.install_note = S(g.moving_games ? Str::MovingNoSwitch : Str::InstallingNoSwitch);
        show_page(kInstall);
        return;
    }
    g.module = m;
    g_text_series = game().series;
    if (remember) {
        ini_set(L"module", kGames[m].key);
        ini_set(series().last_key, kGames[m].key);
    }
    update_title();
    g.game = saved_game();
    set_dest(folder_of(g.game));
    g.checked_game.clear();
    check_game();
    g.iso.clear();
    g.iso_need = 0;
    g.status.clear();
    g.offer_delete = false;
    g.saves_read = false;
    g.save_status.clear();
    g.restore_index = -1;
    g.dlc_read = false;
    g.dlc_result.clear();
    g.dlc_bad = false;
    g.dlc_dir.clear();
    g.launch_error.clear();
    g.list_open = 0;
    g.help = 0;
}

// The series switch: the series' game shown last (launcher.ini), else its first
void switch_series(int s)
{
    if (s == game().series) return;
    int m = game_by_key(ini_get(kSeries[s].last_key).c_str());
    if (kGames[m].series != s) m = kSeries[s].first;
    switch_module(m, true);
}

// The title update on the 2004 hard disk by whose it is (install.cpp DlcStatus): the US disc's 1.06, the European 1.14
Str update_label()
{
    switch (g.dlc.update_for) {
    case install::Edition::Ng04: return Str::DlcUpdate;
    case install::Edition::Ng04Europe: return Str::DlcUpdateEu;
    default: return Str::DlcUpdateUnknown;
    }
}

// Whether that update is not the installed disc's (the disc does not run it: the loader's title_update.h)
bool update_not_ours() { return g.dlc.update && g.dlc.update_for != g.game_edition && install::is_ng04(g.game_edition); }

// Ninja Gaiden 2004: the Hurricane Packs installer chosen as a disc image. A game's image, or no Xbox image at all, is
// turned away here, before Install (install.cpp identify_image).
void set_dlc_image(const std::wstring &p)
{
    const install::ImageKind k = install::identify_image(p).kind;
    g.dlc_result.clear();
    g.dlc_bad = k == install::ImageKind::NotXbox || k == install::ImageKind::Game;
    if (g.dlc_bad) {
        g.dlc_result = S(k == install::ImageKind::Game ? Str::DlcIsGame : Str::NotAnImage);
        g.dlc_dir.clear();
    } else {
        g.dlc_dir = p;
    }
}

// Content the game is using (TDATA, UDATA, its update) is not changed under it: false, with the reason on the card
static bool content_free()
{
    if (!game_running()) return true;
    g.dlc_result = S(Str::GameRunningContent);
    g.dlc_bad = true;
    return false;
}

// Ninja Gaiden 2004: the Hurricane Packs' installer content onto the Xbox hard disk (install.cpp install_dlc)
void install_dlc_now()
{
    if (!g.game_ok || !content_free()) return; // the update is chosen by the installed disc's region (the card's button is off then)
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    const install::DlcResult r = install::install_dlc(g.dlc_dir, save_hdd(), g.game_edition);
    SetCursor(old);
    g.dlc_read = false;
    if (r.state == install::DlcResult::NotInstaller) g.dlc_result = S(Str::DlcNotInstaller);
    else if (r.state == install::DlcResult::Failed) g.dlc_result = std::wstring(S(Str::DlcFailed)) + r.error;
    else if (!r.update) g.dlc_result = S(Str::DlcDonePacksOnly);
    else {
        wchar_t b[256];
        swprintf(b, 256, S(Str::DlcDone), S(g.game_edition == install::Edition::Ng04Europe ? Str::DlcUpdateEu : Str::DlcUpdate));
        g.dlc_result = b;
    }
    g.dlc_bad = r.state != install::DlcResult::Done;
}

std::wstring content_size_text(uint64_t bytes)
{
    wchar_t b[32];
    if (bytes >= (1ull << 20)) swprintf(b, 32, L"%.1f MB", bytes / 1048576.0);
    else swprintf(b, 32, L"%u KB", (unsigned)((bytes + 1023) / 1024));
    return b;
}

// Ninja Gaiden 2004: everything installed, into a folder another player installs from (install.cpp export_dlc)
void export_dlc_now()
{
    std::wstring dir, made, err;
    if (!pick(true, &dir)) return;
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    bool ok = install::export_dlc(save_hdd(), dir, &made, &err);
    SetCursor(old);
    wchar_t b[1024];
    swprintf(b, 1024, S(ok ? Str::DlcExported : Str::DlcExportFailed), ok ? made.c_str() : err.c_str());
    g.dlc_result = b;
    g.dlc_bad = !ok;
}

// One installed item off the Xbox hard disk (2004: the update, a pack, content the game downloaded; Dead or Alive
// Ultimate: its update)
void uninstall_now()
{
    if (!content_free()) return;
    std::wstring err;
    bool ok = install::remove_content(save_hdd(), game().title_id, g.uninstall_id, &err);
    g.dlc_read = false;
    wchar_t b[1024];
    swprintf(b, 1024, S(ok ? Str::UninstallDone : Str::UninstallFailed), ok ? g.uninstall_name.c_str() : err.c_str());
    g.dlc_result = b;
    g.dlc_bad = !ok;
}

// An installed item's name in the list: the update by whose it is, else the name its package gives
std::wstring content_label(const install::ContentItem &c)
{
    if (c.id != L"$u") return c.name;
    return S(game().extra == Extra::TitleUpdate ? Str::TuRow : update_label());
}

// Dead or Alive Ultimate: its title update from a folder onto the Xbox hard disk (install.cpp install_update)
void install_update_now()
{
    if (!content_free()) return;
    std::wstring err;
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    bool ok = install::install_update(g.dlc_dir, save_hdd(), &err);
    SetCursor(old);
    g.dlc_read = false;
    g.dlc_result = ok ? std::wstring(S(Str::TuDone)) : std::wstring(S(Str::TuFailed)) + err;
    g.dlc_bad = !ok;
}

// Dead or Alive Ultimate: the update into a folder another player installs from (install.cpp export_update). dir: asked
// when empty
void export_update_now(std::wstring dir)
{
    std::wstring made, err;
    if (dir.empty() && !pick(true, &dir)) return;
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    bool ok = install::export_update(save_hdd(), dir, &made, &err);
    SetCursor(old);
    wchar_t b[1024];
    swprintf(b, 1024, S(ok ? Str::TuExported : Str::TuExportFailed), ok ? made.c_str() : err.c_str());
    g.dlc_result = b;
    g.dlc_bad = !ok;
}

void choose_existing()
{
    std::wstring dir;
    if (!installing() && pick(true, &dir)) set_game_folder(dir);
}

} // namespace launcher
