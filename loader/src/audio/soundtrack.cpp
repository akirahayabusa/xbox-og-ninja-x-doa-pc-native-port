// The player's music as the console's soundtracks (soundtrack.h; project/docs/42).
#include "audio/soundtrack.h"

#include "common.h"
#include "music_cache.h"
#include "st_db.h"

#include <windows.h>
#include <objbase.h>

#include <algorithm>
#include <cwctype>
#include <map>
#include <mutex>
#include <vector>

namespace soundtrack {
namespace {

std::mutex g_mu;
bool g_on;                                   // a music folder: ST.DB and the songs below come from here
std::wstring g_cache;                        // <the port's folder>\cache\music
std::wstring g_db;                           // the ST.DB the games read now
std::map<std::string, std::wstring> g_songs; // "\tdata\fffe0000\music\%04x\%08x.wma" -> the host file
std::vector<stdb::Soundtrack> g_tracks;      // what g_db holds
int g_db_version;

std::wstring lower(std::wstring s)
{
    for (wchar_t &c : s) c = (wchar_t)towlower(c);
    return s;
}
std::u16string u16(const std::wstring &w) { return std::u16string(w.begin(), w.end()); }
std::string song_path(uint32_t song)
{
    char b[64];
    snprintf(b, sizeof b, "\\tdata\\fffe0000\\music\\%04x\\%08x.wma", song >> 16, song);
    return b;
}
bool exists(const std::wstring &p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// A soundtrack id not in use, from want on: the song files' folder number is its low 16 bits (XOpenSoundtrackSong's
// "%04x\\%08x.WMA" of the song id's high and whole words), so ids stay within them
uint32_t free_id(uint32_t want)
{
    for (uint32_t id = want & 0xFFFF;; id = (id + 1) & 0xFFFF)
        if (std::none_of(g_tracks.begin(), g_tracks.end(), [&](const stdb::Soundtrack &t) { return t.id == id; })) return id;
}
// The same 16 bits for the same name each run: a soundtrack's and a song's ids stay when others are added or taken away
// (a game may keep them in its saves: Xtreme's playlists)
uint32_t stable16(const std::wstring &s)
{
    uint32_t h = 2166136261u;
    for (wchar_t c : s) h = (h ^ c) * 16777619u;
    return (h ^ h >> 16) & 0xFFFF;
}

// Under g_mu: g_tracks written as the next ST.DB, which the games' next look at it reads (XAPI opens it each time)
void publish()
{
    const std::vector<uint8_t> db = stdb::build(g_tracks);
    const std::wstring path = g_cache + L"\\ST_" + std::to_wstring(g_db_version++) + L".DB";
    if (!music::write_file(path, db.data(), db.size())) {
        logf("[soundtrack] cannot write %s (error %lu)", narrow(path).c_str(), GetLastError());
        return;
    }
    if (!g_db.empty()) DeleteFileW(g_db.c_str()); // fails while a game still reads it: then at the next start
    g_db = path;
}

// The worker's Media Foundation work (the encoder check, reading and converting files not in the cache) waits until the
// game has shown frames for music_convert_at seconds: beside the start it slowed it (DOAX on the integrated GPU, 200 songs
// not converted: first frame 0.73 -> 0.82 s with only the conversions waiting, 0.76 -> 0.86 s with nothing waiting;
// run/st_boot*). The songs in the cache are in the list from start() already, and a game that reads the list once at its
// start shows the songs converted in this run only from its next start anyway.
void wait_for_game()
{
    static bool waited;
    if (waited) return;
    waited = true;
    if (g_cfg.music_convert_at <= 0) return;
    const ULONGLONG t0 = GetTickCount64();
    while (g_frame_count.load() == 0 && GetTickCount64() - t0 < 60000) Sleep(100);
    Sleep((DWORD)g_cfg.music_convert_at * 1000);
    logf("[soundtrack] the music folder's files are looked at from now on (%d s after the game's first frame)",
         g_cfg.music_convert_at);
}

// A music file made ready (music_cache.h prepare), logged. cached_only: from the cache's note alone (no Media Foundation;
// at the start, before the game runs); without a WMA encoder only the files that need no conversion (the rest noted).
music::Result make_ready(const std::wstring &file, music::Song &r, std::vector<std::wstring> &used, bool cached_only = false)
{
    std::wstring key;
    uint32_t took = 0;
    const music::Result res = music::prepare(g_cache, file, cached_only ? music::Mode::CacheOnly : music::Mode::Convert, r, key, nullptr, &took);
    if (key.empty()) return res; // the file gone
    used.push_back(key);
    if (cached_only) return res;
    if (res == music::Result::Unreadable) logf("[soundtrack] %s: not a music file Windows can read", narrow(file).c_str());
    if (res == music::Result::ConvertFailed) logf("[soundtrack] %s: could not be converted", narrow(file).c_str());
    if (res == music::Result::Converted)
        logf("[soundtrack] %s: %.0f s converted in %lu ms", narrow(file).c_str(), r.ms / 1000.0, (unsigned long)took);
    return res;
}

// ---- The music folder ---------------------------------------------------------------------------------------------

// A folder's songs made ready, in its order; false (cached_only) when one is not in the cache yet. The files left out (noted
// in the cache: unreadable, not converted, no encoder) are left out at the start too: before 2026-12-15 one such file kept
// its folder out of every start.
bool folder_ready(const music::Folder &f, bool cached_only, std::vector<music::Song> &ready, std::vector<std::wstring> &names,
                  std::vector<std::wstring> &used, int &left_out)
{
    for (const std::wstring &file : f.files) {
        music::Song r;
        const music::Result res = make_ready(file, r, used, cached_only);
        if (music::usable(res)) ready.push_back(r), names.push_back(music::leaf(file));
        else if (res == music::Result::NotInCache) return false; // (cached_only)
        else left_out++;
    }
    return true;
}

// The folder's soundtrack(s) added to g_tracks (g_mu held), whole: one a folder (a second and more past the console's
// 504 songs). XGetSoundtrackSongInfo keeps the soundtrack and the song group it read last (0x2820C0, 0x281F00) and does
// not read them again, so one the game has seen must not change (docs/42). Returns the soundtracks added.
int add_folder(const music::Folder &f, const std::wstring &root, const std::vector<music::Song> &ready, const std::vector<std::wstring> &names)
{
    const std::wstring rel = lower(f.path.substr(std::min(f.path.size(), root.size())));
    int added = 0;
    for (size_t first = 0, part = 1; first < ready.size(); first += stdb::kMaxSongs, part++) {
        if (g_tracks.size() >= stdb::kMaxSoundtracks) break;
        stdb::Soundtrack t;
        t.id = free_id(stable16(rel + L"|" + std::to_wstring(part)));
        t.name = stdb::fit_name(u16(f.name));
        if (part > 1) t.name = stdb::fit_name(t.name.substr(0, 27)) + u" " + u16(std::to_wstring(part));
        std::vector<uint32_t> ids;
        for (size_t i = first; i < ready.size() && i < first + stdb::kMaxSongs; i++) {
            uint32_t low = stable16(lower(names[i]));
            while (std::find(ids.begin(), ids.end(), low) != ids.end()) low = (low + 1) & 0xFFFF;
            ids.push_back(low);
            stdb::Song s;
            s.id = t.id << 16 | low;
            s.ms = ready[i].ms;
            s.name = stdb::fit_name(ready[i].title);
            g_songs[song_path(s.id)] = ready[i].host;
            t.songs.push_back(s);
        }
        g_tracks.push_back(std::move(t));
        added++;
    }
    return added;
}

std::vector<std::wstring> g_started; // the folders whose soundtracks start() made from the cache

DWORD WINAPI worker(void *)
{
    { // host code: off the game's CPU, below the game
        DWORD_PTR proc = 0, sys = 0;
        GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys);
        if (g_game_cpu && (proc & ~g_game_cpu)) SetThreadAffinityMask(GetCurrentThread(), proc & ~g_game_cpu);
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    }
    wait_for_game();
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    music::CacheLock lock(g_cache); // held to the end: the launcher converting into the same cache is waited for
    if (!lock.try_take()) {
        logf("[soundtrack] the launcher is converting music into the cache: waiting for it");
        lock.take();
        logf("[soundtrack] the launcher's conversion ended");
    }
    if (!music::can_encode()) // asked first: it opens every WMA encoder
        logf("[soundtrack] Windows has no WMA encoder (Media Foundation without it: some Wine / Proton set-ups): the music "
             "folder's WMA files that need no conversion are used, the other music files are left out");
    const std::wstring root = g_cfg.music_dir;
    const DWORD at = GetFileAttributesW(root.c_str());
    if (at == INVALID_FILE_ATTRIBUTES || !(at & FILE_ATTRIBUTE_DIRECTORY)) { // a drive not there: its cache kept
        logf("[soundtrack] the music folder %s is not there: only the saves' own soundtracks", narrow(root).c_str());
        CoUninitialize();
        return 0;
    }
    std::vector<music::Folder> folders;
    music::scan(root, music::leaf(root), exists(root + L"\\ST.DB"), folders);
    int songs = 0, tracks = 0, left_out = 0;
    std::vector<std::wstring> used;
    for (const music::Folder &f : folders) {
        std::vector<music::Song> ready;
        std::vector<std::wstring> names;
        folder_ready(f, false, ready, names, used, left_out);
        songs += (int)ready.size();
        if (std::find(g_started.begin(), g_started.end(), f.path) != g_started.end()) continue; // in since the start
        std::lock_guard<std::mutex> lk(g_mu);
        const int added = add_folder(f, root, ready, names);
        tracks += added;
        if (added) publish(); // at the end: what the game has read stays as it was
    }
    logf("[soundtrack] the music folder: %d songs ready (%d soundtracks of them added now, for the next start in the games "
         "that read the list once), %d files left out", songs, tracks, left_out);
    if (const int n = music::prune(g_cache, used)) logf("[soundtrack] %d cache files of music no longer in the folder deleted", n);
    CoUninitialize();
    return 0;
}

} // namespace

void start(const std::wstring &hdd)
{
    if (g_cfg.music_dir.empty()) return;
    std::lock_guard<std::mutex> lk(g_mu);
    // beside the shader cache, not among the saves (their backups would carry it)
    CreateDirectoryW((g_cfg.port_dir + L"\\cache").c_str(), nullptr);
    g_cache = g_cfg.port_dir + L"\\cache\\music";
    CreateDirectoryW(g_cache.c_str(), nullptr);
    { // the databases and parts of a run before; the parts only while no one converts (the launcher may be: music.cpp)
        music::CacheLock lock(g_cache);
        const bool parts = lock.try_take();
        WIN32_FIND_DATAW fd;
        for (const wchar_t *pat : {L"\\ST_*.DB", L"\\*.part.wma"}) {
            if (!parts && !wcscmp(pat, L"\\*.part.wma")) continue;
            HANDLE h = FindFirstFileW((g_cache + pat).c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE) continue;
            do DeleteFileW((g_cache + L"\\" + fd.cFileName).c_str());
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    // the saves' own soundtracks, as they are (their songs where they are)
    std::vector<stdb::Soundtrack> own;
    const std::wstring own_db = hdd + L"\\Partition1\\TDATA\\FFFE0000\\MUSIC\\ST.DB";
    if (exists(own_db) && !stdb::parse(music::read_file(own_db), own)) logf("[soundtrack] %s: not read (not a soundtrack database)", narrow(own_db).c_str());
    g_tracks = own;
    // the music folder's own ST.DB (a console's MUSIC folder): its soundtracks after those, numbered anew
    std::vector<stdb::Soundtrack> copied;
    const std::wstring root = g_cfg.music_dir, copied_db = root + L"\\ST.DB";
    if (exists(copied_db) && !stdb::parse(music::read_file(copied_db), copied)) logf("[soundtrack] %s: not read (not a soundtrack database)", narrow(copied_db).c_str());
    int copied_songs = 0;
    for (stdb::Soundtrack t : copied) {
        if (g_tracks.size() >= stdb::kMaxSoundtracks) break;
        // the same soundtrack as one of the saves' (the console's MUSIC folder copied to both): once
        if (std::any_of(own.begin(), own.end(), [&](const stdb::Soundtrack &o) { return stdb::same(o, t); })) continue;
        const uint32_t id = free_id(t.id); // its own when free
        std::vector<stdb::Song> songs;
        for (stdb::Song s : t.songs) {
            wchar_t rel[32];
            swprintf(rel, 32, L"\\%04x\\%08x.wma", s.id >> 16, s.id);
            if (!exists(root + rel)) continue; // XOpenSoundtrackSong would fail: left out
            s.id = id << 16 | (s.id & 0xFFFF);
            g_songs[song_path(s.id)] = root + rel;
            songs.push_back(s);
        }
        t.id = id;
        t.songs = songs;
        copied_songs += (int)songs.size();
        g_tracks.push_back(std::move(t));
    }
    // the folders whose songs are all in the cache (converted in a run before): in now, before the game reads the list
    // (Dead or Alive Xtreme reads it once, at its start). Their ids after the console's (those keep theirs), their place
    // first: the game lists no more than 64 songs (0x1C4314), and the music put on the PC is what the player chose here.
    const DWORD t0 = GetTickCount();
    const size_t console_tracks = g_tracks.size();
    int cached_songs = 0;
    const DWORD at = GetFileAttributesW(root.c_str());
    if (at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY)) {
        std::vector<music::Folder> folders;
        music::scan(root, music::leaf(root), exists(copied_db), folders);
        std::vector<std::wstring> used;
        int left_out = 0;
        for (const music::Folder &f : folders) {
            std::vector<music::Song> ready;
            std::vector<std::wstring> names;
            if (!folder_ready(f, true, ready, names, used, left_out) || ready.empty()) continue;
            if (add_folder(f, root, ready, names)) g_started.push_back(f.path), cached_songs += (int)ready.size();
        }
    }
    std::rotate(g_tracks.begin(), g_tracks.begin() + console_tracks, g_tracks.end());
    size_t all = 0;
    for (const stdb::Soundtrack &t : g_tracks) all += t.songs.size();
    publish();
    g_on = true;
    logf("[soundtrack] %d songs of the music folder from the cache (%d folders) in %lu ms; %d songs in all%s",
         cached_songs, (int)g_started.size(), GetTickCount() - t0, (int)all,
         all > 64 ? " (Dead or Alive Xtreme's radio lists the first 64: the PC's folders, then the console's)" : "");
    const bool mf = music::load_mf();
    logf("[soundtrack] music folder %s: the saves' %d soundtracks, its ST.DB's %d (%d songs); its music files %s (cache %s)",
         narrow(root).c_str(), (int)own.size(), (int)copied.size(), copied_songs,
         mf ? "being made ready" : "left out: Windows' Media Foundation is not there", narrow(g_cache).c_str());
    if (mf) CloseHandle(CreateThread(nullptr, 0, worker, nullptr, 0, nullptr));
}

bool redirect(const std::string &rest, std::wstring &host)
{
    if (!g_on) return false;
    std::lock_guard<std::mutex> lk(g_mu);
    static std::vector<std::string> told; // each file's first open logged
    const bool first = std::find(told.begin(), told.end(), rest) == told.end();
    if (rest == "\\tdata\\fffe0000\\music\\st.db") {
        host = g_db;
        if (host.empty()) return false;
        if (std::find(told.begin(), told.end(), narrow(host)) == told.end()) {
            told.push_back(narrow(host));
            size_t n = 0;
            for (const stdb::Soundtrack &t : g_tracks) n += t.songs.size();
            logf("[soundtrack] the game reads the soundtracks: %d with %d songs (%s)", (int)g_tracks.size(), (int)n, narrow(host).c_str());
        }
        return true;
    }
    auto it = g_songs.find(rest);
    if (it == g_songs.end()) return false;
    host = it->second;
    if (first) {
        told.push_back(rest);
        logf("[soundtrack] song %s: %s", rest.c_str() + 22, narrow(host).c_str());
    }
    return true;
}

} // namespace soundtrack
