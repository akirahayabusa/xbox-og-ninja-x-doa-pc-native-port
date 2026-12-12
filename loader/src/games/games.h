// What each game's own code (games/<game>/) offers the loader: installed from main.cpp as game_features.cpp's
// Patches say, for that game's programs only (docs/33 stage 2), and the hooks through which the shared code calls it
// while the game runs (docs/35 §2.4). The shared code includes this and nothing else of games/ (tools/check_layers.py).
#pragma once

#include <cstdint>
#include <string>

#include "games/patch_sites.h"

namespace padkeys { struct Pad; }

// What a game's disc file is to it (GameHooks::disc_file)
enum class DiscFile {
    Same,    // the folder's file of that name
    Other,   // another file of the same folder
    Missing, // none: the disc in the drive has no such file
};

// Where a running game's own code takes the shared code's place, and the shared code's ways it changes: filled by the
// game's install function, read by the shared code; an entry left as it is: the shared code's own way. One game runs
// at a time.
struct GameHooks {
    // The PC's keyboard and mouse into the pad (instead of padkeys::apply). focus: the game window is in front;
    // script_mx / script_my: this poll's scripted mouse counts (tests, --press "mx+N")
    void (*pc_input)(padkeys::Pad &pad, bool focus, int script_mx, int script_my) = nullptr;
    void (*script_key)(const std::string &key) = nullptr; // tests: --press "k:<key>", a key the game binds
    void (*test_hint)(int id) = nullptr;                  // tests: --press-file "hint:N", the game shows hint N
    float (*viewmodel_scale)() = nullptr;                 // the first-person view model's FOV scale (draw.cpp c200.xy; none: 1)
    // A disc file as the game sees it (kernel/k_file.cpp: opened, its attributes, a directory query for it). name: lower
    // case, without folders; folder: the host folder holding it. DiscFile::Other: `other` is the file's name instead.
    DiscFile (*disc_file)(const std::string &name, const std::wstring &folder, std::wstring &other) = nullptr;
    // The shared code's ways a game changes
    bool interval_two_every_vblank = false; // the presentation interval TWO shown at every vblank (d3d/device.cpp)
    float screen_offset_base = 0.53125f;    // the library's screen-space offset under the game's own (d3d/device.cpp)
};
extern GameHooks g_game_hooks;

// A game's own values, given as --game-option name=value and kept by the programs it starts (game_options.cpp): set one
// and the next program has it too. false: not given.
bool game_option(const char *name, std::wstring &value);
void game_option_set(const char *name, const std::wstring &value);

// BLACK (games/black/): its patches (timing, mouse look, auto-aim, FOV, front end, PC SETTINGS, 60 fps) and hooks
// The release's programs (the stub's NGB_GAME, loader/stub/stub.c): which game one started without a game on the
// command line looks for, and what it tells the player when it finds none or another program's (games/<game>/programs.cpp)
struct StubProgram {
    int id;                    // NGB_GAME; 0: the program for any game (its own messages, no game refused)
    const char *exe;           // its file name, for the log
    uint32_t title_id;         // its game's; 0: any
    const wchar_t *ini_key;    // launcher.ini [launcher]'s key for the installed game's program
    const char *ini_section;   // hayabusa.ini's section for this game's own settings (shared/hayabusa_ini.h game_sections)
    // the package's seed\<this>\ and the learned cache\<this>\ (common.h seed_dir, learned_dir): one per set of games
    // recorded together (Ninja Gaiden's two as in 3.0.0; Dead or Alive Ultimate's disc; 3; Xtreme), so a game warms up
    // only what is its own (project/docs/35 section 5d)
    const wchar_t *seed;
    const wchar_t *const *paths; // else these beside the program, the first one if none is there
    size_t path_count;
    std::string (*not_found)(const std::string &path, const std::string &err);
    std::string (*wrong_game)(const std::string &path); // found: another program's game
    // Dead or Alive's: launcher.ini's value is the game's folder and this its program's file in it (Dead or Alive 1 and 2
    // share one disc, game_dou: Doa1.xbe, DOA2.xbe); nullptr: the value is the program's own path (Ninja Gaiden's)
    const wchar_t *xbe = nullptr;
    const wchar_t *hdd_default = nullptr; // the saves' folder when launcher.ini has no hdd (beside the program if relative)
    // the cache partitions' folder in the saves' (cache_<this>, --cache-dir): one per disc, its games' install is one;
    // nullptr: the saves' own (Ninja Gaiden's)
    const wchar_t *cache = nullptr;
};
const StubProgram *stub_program(int id); // nullptr: no such program (games/games.cpp: every game's)
const StubProgram *stub_program_for_title(uint32_t title_id);
const StubProgram *this_program(); // the one this process runs as (main.cpp)
// The program for another game of the same disc (Dead or Alive Ultimate: a game over in 1 starts 2): the one with self's
// launcher.ini key whose xbe is this file name (case ignored). nullptr: none, or self has no xbe (Ninja Gaiden's).
// kernel/k_misc.cpp relaunch starts that game in it, so it runs with its own settings, icon and GPU choice.
const StubProgram *stub_program_for_xbe(const StubProgram *self, const wchar_t *xbe);
struct StubPrograms {
    const StubProgram *data;
    size_t count;
};
// Each game's, as games/games.cpp lists them: its programs and its HLE tables (d3d/dispatch.h, docs/35 §5b)
StubPrograms ninja_gaiden_programs(); // games/ninja_gaiden/programs.cpp
StubPrograms doa_programs();          // games/doa/programs.cpp
StubPrograms tenchu_programs();       // games/tenchu/programs.cpp
void register_black_hle();            // games/black/hle_tables.cpp
void register_ninja_gaiden_hle();     // games/ninja_gaiden/aux_tables.cpp: x2.1's (games/ngb/) and the generated ones
void register_doa_hle();              // games/doa/doa_tables.cpp
void register_tenchu_hle();           // games/tenchu/tenchu_tables.cpp

// Every game's HLE tables registered, once (games/games.cpp; called by install_d3d_hooks)
void register_game_hle();

// A library stop kept as it is (games/kept_stops.inc, docs/41 §9): the user's decision not to implement a function the
// port cannot reach. Read when one is reached (d3d/dispatch.cpp, its log line) and by tests/reach_test.cpp.
struct BuildProfile;
struct KeptStop {
    const BuildProfile *profile;
    uint32_t addr;
    const char *name;
    const char *where; // its docs/41 section
    const char *why;
};
struct KeptStops {
    const KeptStop *data;
    size_t count;
};
KeptStops kept_stops();
const KeptStop *kept_stop(const BuildProfile *profile, uint32_t addr); // nullptr: not kept

void install_black();

// Dead or Alive (games/doa/doa.cpp)
void install_doa();                           // Dead or Alive Ultimate's disc in the drive: its marker file (disc_file)
void install_doa_save_address(uint32_t call); // the console address Dead or Alive Ultimate's saves are encrypted with

// Ninja Gaiden Black (games/ngb/)
void install_ngb_exitmenu(const NgbExitMenuSites &s); // the main menu's EXIT GAME row (ngb_exitmenu.cpp)
void install_ngb_aspect();   // hayabusa.ini aspect 16:10 / 21:9 (ngb_aspect.cpp)
void install_music51_fix(uint32_t text_va, uint32_t text_size); // the music player's six channels at -96 dB (ngb_music51.cpp)

// Ninja Gaiden (2004) (games/ng04/)
void install_ng04_exitmenu(const Ng04ExitMenuSites &s); // the title menu's EXIT GAME row (ng04_exitmenu.cpp)

// Both Ninja Gaiden games (games/ninja_gaiden/)
// Ⓐ cancels the Xbox Live boxes (Black's Ranking, 2004's Master Ninja Tournament) instead of opening the dashboard; 2004's
// downloader goes back instead (ngb_livedash.cpp)
void install_live_boxes(const PatchSites &s);
void install_cpu_textures(uint32_t text_va, uint32_t text_size); // the ripple textures Ninja Gaiden makes on the CPU, made once, then copied (ngb_cpu_textures.cpp)
void install_saved_volumes(uint32_t text_va, uint32_t text_size); // the saved sound volumes at a cold start (ngb_sound_boot.cpp)
