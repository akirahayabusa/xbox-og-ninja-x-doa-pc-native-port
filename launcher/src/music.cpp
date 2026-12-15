// The music row's library (music.h; project/docs/42 §7).
#include "music.h"

#include "music_cache.h"
#include "st_db.h"

#include <windows.h>
#include <objbase.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>

namespace musiclib {
namespace {

// before g_worker: destroyed after it (its thread uses them until it is waited for)
std::mutex g_mu; // g_state
State g_state;
std::atomic<bool> g_cancel{false};
std::wstring g_cache;
// The work's thread, stopped and waited for at the latest when the program ends (a joinable std::thread destroyed would
// end it with std::terminate)
struct Worker {
    std::thread t;
    ~Worker()
    {
        g_cancel = true;
        if (t.joinable()) t.join();
    }
} g_worker;
std::thread &g_thread = g_worker.t;

bool file_there(const std::wstring &p)
{
    const DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
std::wstring w16(const std::u16string &s) { return std::wstring(s.begin(), s.end()); }

// COM for Media Foundation on this thread, undone at the end only when this made it (--snap reads on the window's own
// thread, whose COM is already there)
struct ComThread {
    const bool mine = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    ~ComThread() { if (mine) CoUninitialize(); }
};

SongState song_state(music::Result r, bool no_mf)
{
    switch (r) {
    case music::Result::Ready:
    case music::Result::Converted: return SongState::Ready;
    case music::Result::Unreadable: return SongState::Unreadable;
    case music::Result::ConvertFailed: return SongState::Failed;
    case music::Result::NoEncoder: return SongState::NoEncoder;
    default: return no_mf ? SongState::NoEncoder : SongState::ToConvert; // NotInCache, Cancelled
    }
}

// Which songs the game lists from its next start, and the counts, as the game program makes its list (loader
// audio/soundtrack.cpp start): the music folder's folders whose songs are all ready or left out, in order, then the
// saves' soundtracks, then the folder's ST.DB's. The database holds stdb::kMaxSoundtracks soundtracks: the console's
// are put in first, then the folders, one of more than stdb::kMaxSongs songs as several, while there is room; the
// radio's menu the first kRadioSongs of them all.
void place(State &s)
{
    s.ready = s.to_convert = s.left_out = s.radio = 0;
    s.convert_ms = 0;
    int tracks = 0; // the database's soundtracks taken: the console's first
    for (const Album &a : s.albums)
        if (a.source != Source::Folder) tracks++;
    tracks = std::min(tracks, stdb::kMaxSoundtracks);
    int console = 0; // the console's soundtracks met
    for (Album &a : s.albums) {
        bool waits = false, any = false;
        int ready = 0;
        for (const SongRow &r : a.songs) {
            waits |= r.state == SongState::ToConvert;
            any |= r.state == SongState::Ready;
            ready += r.state == SongState::Ready;
        }
        a.in_game = any && !waits;
        int room = 0; // of its ready songs, how many the database takes
        if (a.source != Source::Folder) {
            room = console++ < stdb::kMaxSoundtracks ? ready : 0;
        } else if (a.in_game) {
            const int parts = std::min((ready + stdb::kMaxSongs - 1) / stdb::kMaxSongs, stdb::kMaxSoundtracks - tracks);
            tracks += parts;
            room = parts * stdb::kMaxSongs;
        }
        for (SongRow &r : a.songs) {
            const bool in = a.in_game && r.state == SongState::Ready && room-- > 0;
            r.radio = in && s.radio < kRadioSongs ? ++s.radio : 0;
            if (a.source != Source::Folder) continue;
            if (r.state == SongState::Ready) s.ready++;
            else if (r.state == SongState::ToConvert) s.to_convert++, s.convert_ms += r.ms;
            else s.left_out++;
        }
    }
}

// The console's soundtracks the game adds after the folder's: the saves' own, then the music folder's ST.DB's (those
// not also in the saves; their songs whose files are there)
void console_albums(const std::wstring &folder, const std::wstring &hdd, std::vector<Album> &out)
{
    std::vector<stdb::Soundtrack> own, copied;
    const std::wstring own_db = hdd + L"\\Partition1\\TDATA\\FFFE0000\\MUSIC\\ST.DB", copied_db = folder + L"\\ST.DB";
    if (file_there(own_db)) stdb::parse(music::read_file(own_db), own);
    if (file_there(copied_db)) stdb::parse(music::read_file(copied_db), copied);
    for (const stdb::Soundtrack &t : own) {
        Album a{w16(t.name), Source::Saves, false, {}};
        for (const stdb::Song &sg : t.songs) a.songs.push_back({w16(sg.name), L"", sg.ms, SongState::Ready, 0});
        out.push_back(std::move(a));
    }
    for (const stdb::Soundtrack &t : copied) {
        if (std::any_of(own.begin(), own.end(), [&](const stdb::Soundtrack &o) { return stdb::same(o, t); })) continue;
        Album a{w16(t.name), Source::ConsoleCopy, false, {}};
        for (const stdb::Song &sg : t.songs) {
            wchar_t rel[32];
            swprintf(rel, 32, L"\\%04x\\%08x.wma", sg.id >> 16, sg.id);
            if (file_there(folder + rel)) a.songs.push_back({w16(sg.name), L"", sg.ms, SongState::Ready, 0});
        }
        out.push_back(std::move(a));
    }
}

void read_work(std::wstring folder, std::wstring hdd)
{
    ComThread com;
    State s;
    s.phase = Phase::Reading;
    s.folder = folder;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        s.rate = g_state.rate; // what was measured
        g_state = s;
    }
    const DWORD at = GetFileAttributesW(folder.c_str());
    s.missing = at == INVALID_FILE_ATTRIBUTES || !(at & FILE_ATTRIBUTE_DIRECTORY);
    std::vector<music::Folder> folders;
    if (!s.missing) {
        s.no_mf = !music::load_mf();
        s.no_encoder = !s.no_mf && !music::can_encode();
        music::scan(folder, music::leaf(folder), file_there(folder + L"\\ST.DB"), folders);
    }
    for (const music::Folder &f : folders) s.total += (int)f.files.size();
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_state.missing = s.missing, g_state.no_mf = s.no_mf, g_state.no_encoder = s.no_encoder, g_state.total = s.total;
    }
    // Look: each file in the cache, or read for its length and title (a WMA used as it is noted for the game). Without an
    // encoder Convert converts none: it notes them as left out, as the game would. Without Media Foundation: the cache only.
    const music::Mode mode = s.no_mf ? music::Mode::CacheOnly : s.no_encoder ? music::Mode::Convert : music::Mode::Look;
    for (const music::Folder &f : folders) {
        if (g_cancel) break; // read again, or the window closing
        Album a{f.name, Source::Folder, false, {}};
        for (const std::wstring &file : f.files) {
            if (g_cancel) break;
            music::Song sg;
            std::wstring key;
            const music::Result r = music::prepare(g_cache, file, mode, sg, key);
            std::wstring title = w16(sg.title);
            if (title.empty()) title = music::leaf(file).substr(0, music::leaf(file).find_last_of(L'.'));
            a.songs.push_back({title, file, sg.ms, song_state(r, s.no_mf), 0});
            std::lock_guard<std::mutex> lk(g_mu);
            g_state.done++;
        }
        s.albums.push_back(std::move(a));
    }
    if (!s.missing) console_albums(folder, hdd, s.albums);
    place(s);
    s.phase = Phase::Idle;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        s.done = g_state.done;
        s.rate = g_state.rate;
        g_state = s;
    }
}

void convert_work()
{
    ComThread com;
    uint64_t music_ms = 0, took_ms = 0; // for the rate
    music::CacheLock lock(g_cache); // the game program converting into the cache (started meanwhile): not now
    const bool mine = lock.try_take();
    {
        std::lock_guard<std::mutex> lk(g_mu);
        g_state.elsewhere = !mine;
        g_state.done = 0;
        g_state.total = g_state.to_convert;
        g_state.cancelled = false;
        g_state.converted = 0;
        if (!mine) {
            g_state.phase = Phase::Idle;
            return;
        }
        g_state.phase = Phase::Converting;
    }
    for (size_t ai = 0;; ai++) {
        std::vector<std::pair<size_t, std::wstring>> todo; // this album's songs waiting
        {
            std::lock_guard<std::mutex> lk(g_mu);
            if (ai >= g_state.albums.size()) break;
            const Album &a = g_state.albums[ai];
            for (size_t si = 0; si < a.songs.size(); si++)
                if (a.songs[si].state == SongState::ToConvert) todo.push_back({si, a.songs[si].file});
        }
        for (const auto &t : todo) {
            if (g_cancel) break;
            {
                std::lock_guard<std::mutex> lk(g_mu);
                g_state.current = g_state.albums[ai].songs[t.first].title.substr(0, 120); // (formatted into the row's line)
            }
            music::Song sg;
            std::wstring key;
            uint32_t took = 0;
            const music::Result r = music::prepare(g_cache, t.second, music::Mode::Convert, sg, key, &g_cancel, &took);
            if (r == music::Result::Cancelled) break;
            std::lock_guard<std::mutex> lk(g_mu);
            SongRow &row = g_state.albums[ai].songs[t.first];
            row.state = song_state(r, false);
            if (r == music::Result::Converted) {
                g_state.converted++;
                music_ms += sg.ms, took_ms += took;
                if (took_ms > 500) g_state.rate = (double)music_ms / took_ms;
            }
            g_state.done++;
        }
        if (g_cancel) break;
    }
    std::lock_guard<std::mutex> lk(g_mu);
    g_state.cancelled = g_cancel;
    g_state.current.clear();
    place(g_state);
    g_state.phase = Phase::Idle;
}

} // namespace

void cancel()
{
    g_cancel = true;
    if (g_thread.joinable()) g_thread.join();
    g_cancel = false;
}

void read(const std::wstring &folder, const std::wstring &hdd, const std::wstring &cache, bool sync)
{
    cancel();
    g_cache = cache;
    CreateDirectoryW(cache.substr(0, cache.find_last_of(L'\\')).c_str(), nullptr); // <the port>\cache
    CreateDirectoryW(cache.c_str(), nullptr);
    {
        std::lock_guard<std::mutex> lk(g_mu); // busy from now (the window's timer looks before the thread runs)
        g_state.phase = Phase::Reading;
    }
    if (sync) read_work(folder, hdd);
    else g_thread = std::thread(read_work, folder, hdd);
}

void convert()
{
    if (busy()) return;
    if (g_thread.joinable()) g_thread.join();
    {
        std::lock_guard<std::mutex> lk(g_mu);
        if (g_state.to_convert == 0) return;
        g_state.phase = Phase::Converting; // busy from now
    }
    g_thread = std::thread(convert_work);
}

bool busy()
{
    std::lock_guard<std::mutex> lk(g_mu);
    return g_state.phase != Phase::Idle;
}

State state()
{
    std::lock_guard<std::mutex> lk(g_mu);
    return g_state;
}

uint64_t bytes_needed(const State &s) { return s.convert_ms * music::kBytesPerSecond / 1000; }

uint32_t seconds_needed(const State &s)
{
    uint64_t left = s.convert_ms; // while converting: what is still waiting
    if (s.phase == Phase::Converting) {
        left = 0;
        for (const Album &a : s.albums)
            for (const SongRow &r : a.songs)
                if (r.state == SongState::ToConvert) left += r.ms;
    }
    return (uint32_t)(left / 1000.0 / std::max(s.rate, 1.0) + 0.5);
}

void simulate(Phase phase, int done, int total, const std::wstring &current, bool cancelled)
{
    std::lock_guard<std::mutex> lk(g_mu);
    g_state.phase = phase;
    g_state.done = done, g_state.total = total;
    g_state.current = current;
    g_state.cancelled = cancelled;
}

} // namespace musiclib
