#pragma once
// The music row's library (project/docs/42 §7): what the chosen music folder holds, which of its songs and the console's
// the game will list, and the conversion the player starts here; the work on a thread of its own. It uses the game
// program's own code and cache (shared/music_cache.h), so a song converted here the game finds, and the reverse.
#include <cstdint>
#include <string>
#include <vector>

namespace musiclib {

// Dead or Alive Xtreme's radio lists every song of the soundtrack database after its own 23, the music folder's first,
// then the console's (loader audio/soundtrack.cpp start; docs/42 §5). Its 64 (0x1C4314) is only a cache of the songs'
// names (0x1C4FD0 reads the others from the database). Its menu holds 10000 entries (0x3AF220 +0x648, set at 0xE3C51,
// refused past it at 0xB8880): 9977 of the player's songs. The database's own limits: shared/st_db.h.
constexpr int kRadioSongs = 10000 - 23;

enum class SongState {
    Ready,      // the game plays it (converted, or a WMA used as it is; a console soundtrack's song)
    ToConvert,  // waits for its conversion
    Unreadable, // not a music file Windows can read (or damaged)
    Failed,     // read, but its conversion failed
    NoEncoder,  // needs converting, and Windows cannot (no WMA encoder, or no Media Foundation at all)
};
struct SongRow {
    std::wstring title; // its title, else its file's name
    std::wstring file;  // the music file (empty: a console soundtrack's song)
    uint32_t ms = 0;    // 0: not known (a file Windows cannot read)
    SongState state = SongState::Ready;
    int radio = 0; // its place among the player's songs on the radio from the game's next start; 0: not listed
};
enum class Source { Folder, Saves, ConsoleCopy }; // a folder of music files; a soundtrack in the saves; one in the folder's ST.DB
struct Album {
    std::wstring name;
    Source source = Source::Folder;
    bool in_game = false; // listed from the game's next start: none of its songs still waits for a conversion
    std::vector<SongRow> songs;
};
enum class Phase { Idle, Reading, Converting };
struct State {
    Phase phase = Phase::Idle;
    std::wstring folder;   // the folder read (empty: none yet)
    bool missing = false;  // it is not there
    bool no_mf = false;    // Windows has no Media Foundation: only what is converted already, and the console's
    bool no_encoder = false; // Media Foundation without a WMA encoder: WMA files and the console's only
    int done = 0, total = 0;  // the phase's progress: files read, or songs converted
    std::wstring current;     // the song being converted
    std::vector<Album> albums; // in the game's order: the folder's, then the saves' soundtracks, then its ST.DB's
    // of the folder's songs: ready, waiting for a conversion, left out (unreadable, failed, no encoder)
    int ready = 0, to_convert = 0, left_out = 0;
    int radio = 0;            // songs the radio lists
    uint64_t convert_ms = 0;  // the length of the songs waiting for a conversion
    // seconds of music converted in a second: measured while converting; 60 before that (the game's own conversions on
    // an i7-1165G7 laptop, run/doax_st: MP3 86, M4A 53)
    double rate = 60;
    bool cancelled = false;   // the last conversion was cancelled (what it made is kept)
    bool elsewhere = false;   // the last conversion did not start: the game program was converting into the cache
    int converted = 0;        // songs the last conversion made
};

// The folder read again (the files in the cache or Windows' reading of them; no conversion): cache is the port's
// cache\music, hdd the save folder (its own soundtracks). Any work going on is stopped first. sync: done before it
// returns (--snap).
void read(const std::wstring &folder, const std::wstring &hdd, const std::wstring &cache, bool sync = false);
// The songs waiting for a conversion converted, in the list's order
void convert();
// The work stopped (a conversion's song in progress dropped), waited for
void cancel();
bool busy();
State state(); // a copy

// The disk space the waiting conversions take (192 kbps), and roughly how long they take, in seconds
uint64_t bytes_needed(const State &s);
uint32_t seconds_needed(const State &s);

// Tests (--music-sim, with --snap): the state shown as if the work were at that point
void simulate(Phase phase, int done, int total, const std::wstring &current, bool cancelled);

} // namespace musiclib
