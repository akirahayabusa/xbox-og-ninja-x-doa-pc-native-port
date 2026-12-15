// The console's soundtrack database, TDATA\FFFE0000\MUSIC\ST.DB (the dashboard writes it when it copies a CD to the hard
// disk; the games' XAPI reads it: XFindFirstSoundtrack, XFindNextSoundtrack, XGetSoundtrackSongInfo, XOpenSoundtrackSong).
// Its layout as XAPI 5849 reads it (Dead or Alive Xtreme 0x18232D-0x182790; project/docs/42 §2), in 0x200-byte blocks:
//   block 0, the header:  +0x004 soundtrack count (XAPI reads at most 100), +0x00C the soundtrack ids [100],
//                         +0x008 the next soundtrack id and +0x19C the next song id (the dashboard's; XAPI reads neither)
//   block 1 + n, the n-th soundtrack (magic 0x21371 at +0): +0x004 id, +0x008 song count, +0x00C its song groups'
//                         numbers [84], +0x15C its total time (ms), +0x160 its name (32 UTF-16 units)
//   block 0x65 + g, song group g (magic 0x31073): +0x004 its soundtrack's id, +0x008 its place in the soundtrack (songs
//                         place * 6 .. place * 6 + 5), +0x010 the song ids [6], +0x028 their times (ms) [6], +0x040 their
//                         names [6][32 UTF-16 units]
// A song's file is MUSIC\%04x\%08x.WMA of (song id >> 16, song id) (XOpenSoundtrackSong, 0x182708).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace stdb {

constexpr int kMaxSoundtracks = 100;
constexpr int kGroupsPerTrack = 84;
constexpr int kSongsPerGroup = 6;
constexpr int kMaxSongs = kGroupsPerTrack * kSongsPerGroup; // 504
constexpr int kNameUnits = 32;                              // with its terminating zero

struct Song {
    uint32_t id = 0;
    uint32_t ms = 0;
    std::u16string name;
};

struct Soundtrack {
    uint32_t id = 0;
    std::u16string name;
    std::vector<Song> songs;
};

// The soundtracks of a database, read as XAPI reads them; false: not one (too short, a record without its magic)
bool parse(const std::vector<uint8_t> &db, std::vector<Soundtrack> &out);
// A database of these soundtracks (at most kMaxSoundtracks of kMaxSongs songs each; the rest left out). Their song
// groups numbered in order, each soundtrack's after the one before's.
std::vector<uint8_t> build(const std::vector<Soundtrack> &tracks);
// A name cut to fit with its zero after it (kNameUnits - 1 units, not in the middle of a surrogate pair); build cuts only
// names longer than kNameUnits (a console's database may have names of all 32 units)
std::u16string fit_name(const std::u16string &s);
// The same soundtrack in two databases (a console's MUSIC folder copied both into the saves and into the music folder):
// its id, name and song count the same
inline bool same(const Soundtrack &a, const Soundtrack &b) { return a.id == b.id && a.name == b.name && a.songs.size() == b.songs.size(); }

} // namespace stdb
