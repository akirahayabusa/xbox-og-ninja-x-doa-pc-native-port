#include "hayabusa_ini.h"

#include "keynames.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>

#include <cstdio>
#include <cstring>

namespace hini {

namespace {

// The keys every game shares (the user, 2026-12-12: the online console and its network, the graphics card, the
// console's language and sound, the CPU cores and the fixed clock; UPnP and the voice devices with the online group).
// online_lan / online_lan_ip: this PC's network like UPnP (the user did not name them; docs/37 §18).
// The graphics card is Windows' per-program preference, not a hayabusa.ini key (the launcher writes every program's).
const char *const kGlobal[] = {
    "language",       "audio_mode",        "audio_ac3",       "audio_dts",          // the console's language and sound
    "online_eeprom",  "online_hdd",        "online_dns",      "online_dns_mode",    // the online console, its DNS
    "online_insigniadns", "online_lan",    "online_lan_ip",   "online_upnp",        // and this PC's network
    "voice_microphone", "voice_speaker",                                            // the voice devices
    "multicore",      "timer_vblank",      "pass_scheduler",                        // the CPU cores, the fixed clock, the thread order
    "music_dir",                                       // the player's music as the console's soundtracks (2026-12-15)
};

// Each game's section and the settings it does not have (known_games.inc)
struct Game {
    const char *section;
    const char *lacks;
    const padlayout::PlayerKeys *keys;
};
const Game kGames[] = {
#define G(section, lacks, keys) {section, lacks, &padlayout::keys},
#include "known_games.inc"
#undef G
};

const std::vector<const char *> kSections = [] {
    std::vector<const char *> v;
    for (const Game &g : kGames) v.push_back(g.section);
    return v;
}();

// Whether one of known_games.inc's patterns ("key", "prefix*", "key!=value") takes this setting away
bool lacks(const std::string &pattern, const std::string &key, const std::string &value)
{
    if (!pattern.empty() && pattern.back() == '*') return !key.compare(0, pattern.size() - 1, pattern, 0, pattern.size() - 1);
    const size_t ne = pattern.find("!=");
    if (ne != std::string::npos) return key == pattern.substr(0, ne) && value != pattern.substr(ne + 2);
    return key == pattern;
}

std::string trim(const std::string &s)
{
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

// "[name]" -> name; "" when the line is no section header
std::string header_of(const std::string &line)
{
    std::string t = trim(line);
    return t.size() > 2 && t.front() == '[' && t.back() == ']' ? trim(t.substr(1, t.size() - 2)) : "";
}

// The launcher and a game may have the file at the same moment: a few short tries before giving up
constexpr int kTries = 10;
constexpr DWORD kTryWaitMs = 20;

const std::vector<std::string> *section_lines(const File &f, const char *section)
{
    for (const auto &s : f.sections)
        if (s.first == section) return &s.second;
    return nullptr;
}

} // namespace

const std::vector<const char *> &game_sections() { return kSections; }

const padlayout::PlayerKeys &player_keys(const char *section)
{
    for (const Game &g : kGames)
        if (!strcmp(g.section, section)) return *g.keys;
    return padlayout::kPlayerKeys;
}

bool is_global(const std::string &key)
{
    for (const char *k : kGlobal)
        if (key == k) return true;
    return false;
}

bool applies(const char *section, const std::string &key, const std::string &value)
{
    for (const Game &g : kGames) {
        if (strcmp(g.section, section)) continue;
        const std::string list = g.lacks;
        for (size_t at = 0; at < list.size();) {
            size_t end = list.find(' ', at);
            if (end == std::string::npos) end = list.size();
            if (end > at && lacks(list.substr(at, end - at), key, value)) return false;
            at = end + 1;
        }
        return true;
    }
    return true; // not a game's section: split_old_values gives only games' sections
}

std::string key_of(const std::string &line)
{
    std::string t = trim(line);
    if (t.empty() || t[0] == '#' || t[0] == ';' || t[0] == '[') return "";
    size_t eq = t.find('=');
    if (eq == std::string::npos) return "";
    return trim(t.substr(0, eq));
}

std::string value_of(const std::string &line)
{
    size_t eq = line.find('=');
    return eq == std::string::npos ? "" : trim(line.substr(eq + 1));
}

std::vector<std::string> new_head()
{
    return {"# XBOX OG NINJA x DOA settings (written by the launcher, the games' menus and on exit).",
            "# The lines before the first [section] are every game's; each [game] holds that game's own."};
}

File parse(const std::vector<std::string> &in)
{
    File f;
    for (const std::string &raw : in) {
        std::string l = raw;
        while (!l.empty() && (l.back() == '\r' || l.back() == '\n')) l.pop_back();
        std::string h = header_of(l);
        if (!h.empty()) f.sections.push_back({h, {}});
        else (f.sections.empty() ? f.head : f.sections.back().second).push_back(l);
    }
    return f;
}

std::vector<std::string> lines(const File &f)
{
    std::vector<std::string> out = f.head;
    for (const auto &s : f.sections) {
        out.push_back("[" + s.first + "]");
        out.insert(out.end(), s.second.begin(), s.second.end());
    }
    return out;
}

bool load(const std::wstring &path, File *f)
{
    *f = File();
    FILE *fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"r") || !fp) return false;
    std::vector<std::string> in;
    char buf[1024];
    while (fgets(buf, sizeof buf, fp)) in.push_back(buf);
    const bool whole = !ferror(fp);
    fclose(fp);
    if (!whole) return false; // part of the file is not its settings
    *f = parse(in);
    carry_player_keys(*f);
    return true;
}

bool load_for_change(const std::wstring &path, File *f)
{
    for (int i = 0; i < kTries; i++) {
        if (i) Sleep(kTryWaitMs);
        if (load(path, f)) {
            if (f->head.empty() && f->sections.empty()) f->head = new_head();
            return true;
        }
        if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) continue;
        const DWORD e = GetLastError();
        if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND) continue;
        f->head = new_head();
        return true;
    }
    return false;
}

bool save(const std::wstring &path, const File &f)
{
    const std::wstring part = path + L".tmp";
    FILE *fp = nullptr;
    for (int i = 0; i < kTries && !fp; i++) { // another program saving has it open for a moment
        if (i) Sleep(kTryWaitMs);
        if (_wfopen_s(&fp, part.c_str(), L"w")) fp = nullptr;
    }
    if (!fp) return false;
    for (const std::string &l : lines(f)) fprintf(fp, "%s\n", l.c_str());
    bool ok = !ferror(fp) && fflush(fp) == 0 && _commit(_fileno(fp)) == 0; // on the disk before it takes the old one's place
    ok = fclose(fp) == 0 && ok;
    for (int i = 0; ok; i++) {
        if (MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
        ok = i + 1 < kTries;
        if (ok) Sleep(kTryWaitMs);
    }
    DeleteFileW(part.c_str());
    return false;
}

std::vector<std::string> lines_for(const File &f, const char *section)
{
    if (f.sections.empty()) return f.head; // not in sections yet: the old values are every game's
    std::vector<std::string> out;
    for (const std::string &l : f.head)
        if (is_global(key_of(l))) out.push_back(l);
    if (const auto *own = section_lines(f, section))
        for (const std::string &l : *own) {
            std::string k = key_of(l);
            if (!k.empty() && !is_global(k)) out.push_back(l); // a global key in a section is not that game's to change
        }
    return out;
}

std::string get(const File &f, const char *section, const std::string &key)
{
    std::string v;
    for (const std::string &l : lines_for(f, section))
        if (key_of(l) == key) v = value_of(l);
    return v;
}

void split_old_values(File &f)
{
    if (!f.sections.empty()) return;
    std::vector<std::string> head, old;
    for (const std::string &l : f.head) {
        std::string k = key_of(l);
        (k.empty() || is_global(k) ? head : old).push_back(l);
    }
    if (old.empty()) return; // nothing of a game's own: sections come with the first game key written
    f.head = head;
    for (const char *s : kSections) {
        std::vector<std::string> mine;
        for (const std::string &l : old)
            if (applies(s, key_of(l), value_of(l))) mine.push_back(l);
        f.sections.push_back({s, mine});
    }
}

void carry_player_keys(File &f)
{
    using namespace padlayout;
    for (auto &s : f.sections) {
        if (applies(s.first.c_str(), "kb_a", "")) continue; // one keyboard player: these lines are its own
        const uint16_t(&second)[kInputs][2] = player_keys(s.first.c_str())[1];
        uint16_t keys[kInputs][2];
        memcpy(keys, kDefaults, sizeof keys);
        std::vector<std::string> add;
        bool carried = false;
        for (const std::string &l : s.second) {
            const std::string k = key_of(l), v = value_of(l);
            carried |= !k.compare(0, 4, "kp1_") || !k.compare(0, 4, "kp2_") ||
                       (k.size() > 5 && !k.compare(0, 3, "pad") && k[3] >= '1' && k[3] <= '4' && k[4] == '_');
            for (int i = 0; i < kInputs; i++) {
                if (k == std::string("kb_") + kIni[i]) {
                    const size_t comma = v.find(',');
                    keys[i][0] = keynames::from_ini(v.substr(0, comma));
                    keys[i][1] = comma == std::string::npos ? 0 : keynames::from_ini(v.substr(comma + 1));
                } else if (k == std::string("padmap_") + kIni[i] && v != kIni[i]) {
                    for (char p = '1'; p <= '4'; p++) add.push_back(std::string("pad") + p + "_" + kIni[i] + " = " + v);
                }
            }
        }
        if (carried) continue;
        auto line = [&add](const char *prefix, int i, const uint16_t (&k)[2]) {
            add.push_back(std::string(prefix) + kIni[i] + " = " + keynames::ini_name(k[0]) + (k[1] ? "," + keynames::ini_name(k[1]) : ""));
        };
        if (memcmp(keys, kDefaults, sizeof keys)) {
            for (int i = 0; i < kInputs; i++) line("kp1_", i, keys[i]);
            for (int i = 0; i < kInputs; i++) { // one key means one input: player 2's go where player 1 has them
                uint16_t left[2] = {0, 0};
                int n = 0;
                for (uint16_t k : second[i]) {
                    bool taken = false;
                    for (const auto &a : keys) taken |= k && (a[0] == k || a[1] == k);
                    if (k && !taken) left[n++] = k;
                }
                if (memcmp(left, second[i], sizeof left)) line("kp2_", i, left);
            }
        }
        size_t at = s.second.size();
        while (at > 0 && trim(s.second[at - 1]).empty()) at--;
        s.second.insert(s.second.begin() + at, add.begin(), add.end());
    }
}

void set_line(File &f, const char *section, const std::string &key, const std::string &line)
{
    split_old_values(f);
    std::vector<std::string> *in = nullptr;
    if (is_global(key)) in = &f.head;
    else {
        for (auto &s : f.sections)
            if (s.first == section) in = &s.second;
        if (!in) {
            f.sections.push_back({section, {}});
            in = &f.sections.back().second;
        }
    }
    bool done = false;
    std::vector<std::string> kept;
    for (std::string &l : *in) {
        if (key_of(l) == key) {
            if (done) continue; // a second line of the key (a hand edit): one value is left
            l = line;
            done = true;
        }
        kept.push_back(l);
    }
    if (done) *in = std::move(kept);
    else {
        // after the last line that is not blank, so a section's lines stay together
        size_t at = in->size();
        while (at > 0 && trim((*in)[at - 1]).empty()) at--;
        in->insert(in->begin() + at, line);
    }
}

} // namespace hini
