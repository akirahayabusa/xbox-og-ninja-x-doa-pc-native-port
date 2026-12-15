// The player's music files made ready for the console's soundtracks (project/docs/42): which files count, the converted
// copies' cache (<the port's folder>\cache\music: <key>.wma and its note <key>.txt), a file's length and title, and the
// conversion to the console's WMA, all with Windows' Media Foundation, loaded at run time (Windows N / KN without the
// Media Feature Pack and some Wine / Proton set-ups have none, or no WMA encoder). The game program (loader
// audio/soundtrack.cpp) and the launcher (launcher/src/music.cpp) both use it: a song one converted the other finds.
#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace music {

// The console's own copies of a CD (a player's, 2026-12-15: format 0x161, 24000 bytes a second) are WMA 2 at 192 kbps,
// 44.1 kHz stereo: what a converted song is made as
constexpr uint32_t kKbps = 192, kRate = 44100, kBytesPerSecond = kKbps * 1000 / 8;
// In each converted song's cache name: a new converter makes them again
constexpr uint32_t kConverter = 1;

// Media Foundation loaded and started, once; false: not there. A thread using what follows calls CoInitializeEx first.
bool load_mf();
// Windows has a WMA encoder (asks Media Foundation for its WMA 2 types, which opens every WMA encoder: slow, so once and
// not beside a game's start). Needs load_mf.
bool can_encode();

bool is_music_file(const std::wstring &name);
std::wstring leaf(const std::wstring &path);
std::vector<uint8_t> read_file(const std::wstring &path); // at most 64 MB; empty: not read
bool write_file(const std::wstring &path, const void *data, size_t n);

// A folder with music files: its path, its name (the album's), its music files' paths in name order
struct Folder {
    std::wstring path, name;
    std::vector<std::wstring> files;
};
// Each folder from dir down with music files, in name order. skip_hex: dir's own 0000, 0001... skipped (the song folders of
// a console's soundtracks, beside its ST.DB).
void scan(const std::wstring &dir, const std::wstring &name, bool skip_hex, std::vector<Folder> &out);

struct Song {
    std::wstring host; // what the game opens: the file itself (a WMA the console plays as it is) or its converted copy
    uint32_t ms = 0;
    std::u16string title; // the file's title, else its name without the extension
};

enum class Mode {
    CacheOnly, // the cache's note alone: no Media Foundation
    Look,      // else the file read for its length and title; a WMA the console plays as it is made Ready (its note written)
    Convert,   // and the rest converted; without a WMA encoder (can_encode) none is: they are noted as NoEncoder
};
enum class Result {
    Ready,         // from the cache, or a WMA used as it is
    Converted,     // converted now (Mode::Convert)
    NotInCache,    // CacheOnly: no note; Look: needs converting (its length and title read)
    Unreadable,    // not a music file Windows can read (or the file is gone)
    ConvertFailed, // read, but the conversion failed
    NoEncoder,     // needs converting, and Windows has no WMA encoder
    Cancelled,     // *cancel set during the conversion: nothing kept
};
inline bool usable(Result r) { return r == Result::Ready || r == Result::Converted; }
// A file that will not be in the game (and is no longer waiting for a conversion): its folder goes without it
inline bool left_out(Result r) { return r == Result::Unreadable || r == Result::ConvertFailed || r == Result::NoEncoder; }

// A music file made ready in the cache folder `cache` (which must exist). key: its cache name (set unless the file is
// gone), for prune. cancel: read between the conversion's samples; convert_ms: how long a conversion took.
// A file left out is noted in the cache too (unreadable, failed, no encoder): CacheOnly gives that result, so a game's
// start lists its folder without it (before 2026-12-15 one such file kept its whole folder out of every start); Look and
// Convert try it again (a file read wrongly once, a Media Feature Pack installed since).
Result prepare(const std::wstring &cache, const std::wstring &file, Mode mode, Song &song, std::wstring &key,
               const std::atomic<bool> *cancel = nullptr, uint32_t *convert_ms = nullptr);

// The music cache files whose key is not in used (their music gone from the folder, or changed) deleted; how many
int prune(const std::wstring &cache, const std::vector<std::wstring> &used);

// Held by whoever converts into a cache folder (the game program's worker, the launcher's conversion), a mutex named after
// the folder: two programs never write the same song at once (one's failure could then be noted over the other's song),
// and the game's start clears half-written songs only while no one converts. Released when it goes; a holder that died
// leaves it to the next (an abandoned mutex is taken).
class CacheLock {
public:
    explicit CacheLock(const std::wstring &cache);
    ~CacheLock();
    CacheLock(const CacheLock &) = delete;
    CacheLock &operator=(const CacheLock &) = delete;
    bool try_take(); // without waiting; true: held
    void take();     // waiting for the other holder
private:
    void *h_ = nullptr;
    bool held_ = false;
};

} // namespace music
