// The soundtrack database (st_db.h): read and written by the layout XAPI reads.
#include "audio/st_db.h"

#include <algorithm>
#include <cstring>

namespace stdb {
namespace {

constexpr size_t kBlock = 0x200;
constexpr uint32_t kTrackMagic = 0x21371, kGroupMagic = 0x31073;
constexpr size_t kGroupBase = 0x65; // the first song group's block

uint32_t rd(const std::vector<uint8_t> &d, size_t o) { return o + 4 <= d.size() ? d[o] | d[o + 1] << 8 | d[o + 2] << 16 | (uint32_t)d[o + 3] << 24 : 0; }
void wr(std::vector<uint8_t> &d, size_t o, uint32_t v)
{
    for (int i = 0; i < 4; i++) d[o + i] = (uint8_t)(v >> (8 * i));
}
std::u16string rd_name(const std::vector<uint8_t> &d, size_t o)
{
    std::u16string s;
    for (int i = 0; i < kNameUnits && o + 2 * i + 1 < d.size(); i++) {
        const char16_t c = (char16_t)(d[o + 2 * i] | d[o + 2 * i + 1] << 8);
        if (!c) break;
        s += c;
    }
    return s;
}
void wr_name(std::vector<uint8_t> &d, size_t o, const std::u16string &s)
{
    // a console's own name may fill all 32 units, with no zero after it (XAPI copies 32: kept as it is); a longer one cut
    const std::u16string n = s.size() <= (size_t)kNameUnits ? s : fit_name(s);
    for (size_t i = 0; i < n.size(); i++) d[o + 2 * i] = (uint8_t)n[i], d[o + 2 * i + 1] = (uint8_t)(n[i] >> 8);
}

} // namespace

std::u16string fit_name(const std::u16string &s)
{
    size_t n = std::min(s.size(), (size_t)kNameUnits - 1);
    if (n && n < s.size() && s[n - 1] >= 0xD800 && s[n - 1] < 0xDC00) n--; // a pair's first half
    return s.substr(0, n);
}

bool parse(const std::vector<uint8_t> &d, std::vector<Soundtrack> &out)
{
    out.clear();
    if (d.size() < kBlock) return false;
    const uint32_t count = std::min<uint32_t>(rd(d, 4), kMaxSoundtracks);
    for (uint32_t n = 0; n < count; n++) {
        const size_t t = (n + 1) * kBlock;
        if (t + kBlock > d.size() || rd(d, t) != kTrackMagic) break; // XFindNextSoundtrack ends there too
        Soundtrack st;
        st.id = rd(d, t + 4);
        st.name = rd_name(d, t + 0x160);
        const uint32_t songs = std::min<uint32_t>(rd(d, t + 8), kMaxSongs);
        for (uint32_t i = 0; i < songs; i++) {
            const size_t g = (kGroupBase + rd(d, t + 0xC + 4 * (i / kSongsPerGroup))) * kBlock;
            const uint32_t k = i % kSongsPerGroup;
            // XGetSoundtrackSongInfo's checks: the group's magic and its soundtrack (0x182659, 0x182675)
            if (g + kBlock > d.size() || rd(d, g) != kGroupMagic || rd(d, g + 4) != st.id) return false;
            Song s;
            s.id = rd(d, g + 0x10 + 4 * k);
            s.ms = rd(d, g + 0x28 + 4 * k);
            s.name = rd_name(d, g + 0x40 + 0x40 * k);
            st.songs.push_back(s);
        }
        out.push_back(std::move(st));
    }
    return true;
}

std::vector<uint8_t> build(const std::vector<Soundtrack> &tracks)
{
    const size_t n = std::min(tracks.size(), (size_t)kMaxSoundtracks);
    size_t groups = 0;
    for (size_t t = 0; t < n; t++)
        groups += (std::min(tracks[t].songs.size(), (size_t)kMaxSongs) + kSongsPerGroup - 1) / kSongsPerGroup;
    std::vector<uint8_t> d((kGroupBase + groups) * kBlock, 0);
    uint32_t next_track = 0, next_song = 0;
    wr(d, 0, 1);
    wr(d, 4, (uint32_t)n);
    size_t g = 0;
    for (size_t t = 0; t < n; t++) {
        const Soundtrack &st = tracks[t];
        const size_t songs = std::min(st.songs.size(), (size_t)kMaxSongs);
        const size_t r = (t + 1) * kBlock;
        wr(d, 0xC + 4 * t, st.id);
        wr(d, r, kTrackMagic);
        wr(d, r + 4, st.id);
        wr(d, r + 8, (uint32_t)songs);
        uint32_t total = 0;
        for (size_t i = 0; i < songs; i += kSongsPerGroup, g++) {
            const uint32_t place = (uint32_t)(i / kSongsPerGroup);
            wr(d, r + 0xC + 4 * place, (uint32_t)g);
            const size_t b = (kGroupBase + g) * kBlock;
            wr(d, b, kGroupMagic);
            wr(d, b + 4, st.id);
            wr(d, b + 8, place);
            wr(d, b + 0xC, 1); // as the dashboard's files have it (not read)
            for (size_t k = 0; k < kSongsPerGroup && i + k < songs; k++) {
                const Song &s = st.songs[i + k];
                wr(d, b + 0x10 + 4 * k, s.id);
                wr(d, b + 0x28 + 4 * k, s.ms);
                wr_name(d, b + 0x40 + 0x40 * k, s.name);
                total += s.ms;
                next_song = std::max(next_song, (s.id & 0xFFFF) + 1);
            }
        }
        wr(d, r + 0x15C, total);
        wr_name(d, r + 0x160, st.name);
        next_track = std::max(next_track, st.id + 1);
    }
    wr(d, 8, next_track);
    wr(d, 0x19C, next_song);
    return d;
}

} // namespace stdb
