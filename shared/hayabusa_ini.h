// hayabusa.ini with a section for each game (the user, 2026-12-12: "个性化的设置不能影响全局游戏", one game's settings do
// not change another's; project/docs/35 §7b, docs/37 §18 5.1). One file beside the programs:
//
//   # the settings ...                 <- the head: the keys every game shares (the global groups the user chose)
//   language = 1
//   online_upnp = 1
//   [black]                            <- each game's own, one section a game (shared/known_games.inc)
//   aspect = 16:9
//
// A game reads the head's global keys and its own section; never another game's. A file without sections (written
// before, or a black.ini carried over) is read as every game's starting values; the first write turns it into
// sections: each game gets the old values that apply to it, and the head keeps only the global keys.
// Used by the game programs (loader settings.cpp), the launcher and tests/shared_tests.cpp; nothing here touches a
// file except load, load_for_change and save.
#pragma once

#include "padlayout.h"

#include <string>
#include <utility>
#include <vector>

namespace hini {

struct File {
    std::vector<std::string> head; // the lines before the first section, without their line ends
    std::vector<std::pair<std::string, std::vector<std::string>>> sections; // [name] and its lines, in file order
};

// The games' sections, in file order (shared/known_games.inc)
const std::vector<const char *> &game_sections();
// A game's two keyboard players' default keys (kp1_*, kp2_*), one table for its program and the launcher
const padlayout::PlayerKeys &player_keys(const char *section);
// A key all games share (lives in the head)
bool is_global(const std::string &key);
// Whether a game's section keeps this line when the old values are shared out (a key or value the game does not
// have is left out: Dead or Alive has no wide shapes beyond 16:9, no screen flashes, no Ninja Gaiden key names; Ninja
// Gaiden no second keyboard player, no four pads, no voice)
bool applies(const char *section, const std::string &key, const std::string &value);

std::string key_of(const std::string &line);   // "" for a comment, a section header or a blank line
std::string value_of(const std::string &line); // after '=', spaces and the line end trimmed

// A new file's first lines (comments saying how it is laid out)
std::vector<std::string> new_head();

File parse(const std::vector<std::string> &lines);
std::vector<std::string> lines(const File &f); // the whole file again, one line each
bool load(const std::wstring &path, File *f);  // false: no file, or it cannot be read (f left empty)
// The file as it is now, to change and save. No file, or an empty one: a new one's head, true. There but not readable
// (another program has it open, a disk error): false, and it must not be saved over: its settings would be lost.
bool load_for_change(const std::wstring &path, File *f);
// The whole file, written beside it and then put in its place, so a write that fails half way (a full disk, the power)
// leaves the old one. false: not saved, the old one as it was (read-only, held open by another program)
bool save(const std::wstring &path, const File &f);

// The lines a game reads, in order (a later line of the same key wins): the head's global keys, then its section's
// own keys; the file not in sections yet: the head's lines, all of them
std::vector<std::string> lines_for(const File &f, const char *section);
// One key's value as that game reads it ("" when none)
std::string get(const File &f, const char *section, const std::string &key);
// Sets a key's whole line for a game: a global key in the head, any other in the game's section (made when missing).
// The file not in sections yet is first shared out (split_old_values).
void set_line(File &f, const char *section, const std::string &key, const std::string &line);
// The one-time change of a file without sections: every game a section with the old values that apply to it, the
// head left with its comments and the global keys. Nothing when the file has sections already.
void split_old_values(File &f);
// A game that got a second keyboard player and a remapping for each pad (it lacks kb_* now: Tenchu 3, since 1.2.4): the
// keys its one player had changed (kb_*) become player 1's (kp1_*), each taken from player 2 where that player has it by
// default, and its pads' one remapping (padmap_*) every pad's (pad1_* .. pad4_*). The old lines stay for an older version.
// Nothing where the old values are the defaults, nor once the section has a line of the new kind. load does this.
void carry_player_keys(File &f);

} // namespace hini
