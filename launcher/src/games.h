// The games the launcher shows (docs/37 §2, §18 5.3): what differs between them is data here, so a page asks the shown
// game (game()) what it has instead of asking which game it is. Each game has its own program, folder, hayabusa.ini
// section, saves title and art; its series groups it under the brand (the two switches at the top left).
#pragma once

#include "install.h"
#include "saves.h"
#include "strings.h"

#include <string>

namespace launcher {

enum Series { kSeriesNg, kSeriesDoa, kSeriesTenchu, kSeriesCount };

// The games, in the switches' order (launcher.ini module = GameInfo::key)
enum GameId { kBlack, kNg04, kDoa1, kDoa2, kDoa3, kDoax, kTenchu3, kGameCount };

// What the install page offers besides the game: 2004's Hurricane Packs (and its update), Dead or Alive Ultimate's
// title update
enum class Extra { None, HurricanePacks, TitleUpdate };

struct SeriesInfo {
    const wchar_t *zh_name;    // the brand in Chinese (when a Chinese font is there), nullptr: the Latin one always
    const wchar_t *latin_name; // the brand in Latin capitals
    float latin_size;
    Str tab;                   // its name on the series switch (short: every series shares one row)
    Str name;                  // its name in a sentence
    const wchar_t *last_key;   // launcher.ini: the series' game shown last (shown again when the series is chosen)
    GameId first;              // the series' game before any was chosen
};

struct GameInfo {
    Series series;
    const wchar_t *key;        // launcher.ini module, --module
    const char *section;       // its hayabusa.ini section (shared/hayabusa_ini.h)
    const wchar_t *exe;        // its program beside the launcher
    const wchar_t *folder_key; // launcher.ini's key for where it is installed
    bool key_holds_folder;     // that key holds the folder (Dead or Alive's), else the path of its default.xbe
    const wchar_t *folder;     // its default folder, beside the launcher (the release layout)
    const wchar_t *xbe;        // the program the game program is given, in that folder (one disc holds 1 and 2 Ultimate)
    const wchar_t *title_id;   // its saves' title (UDATA\<title>; saves_title() has the exception)
    const wchar_t *backups;    // the save backups' folder beside the launcher; nullptr: savedata_backups\<saves title>
    const wchar_t *log;        // its log in logs\ (Dead or Alive's launcher kept one per game)
    const wchar_t *brand;      // the line under the brand (Latin capitals)
    const wchar_t *kicker;     // over the title on the Start page
    Str tab;                   // its name on the game switch
    Str name;                  // its full name (the window title)
    Str title, subtitle;       // the Start page's
    Str is_this;               // a folder holding it, found while another game is shown
    Str help_from_image;       // the install-from-image help
    int hero;                  // its key art (resource id); 0: none (Painter::no_art)
    float hero_h;              // how tall the key art is drawn (900 wide at the top right)
    Extra extra;
    // the back buffer it asks for at CreateDevice (loader d3d/device.cpp g_width x g_height, which the render scale
    // multiplies: setup_render_scale), as each build's log shows ("rendering at ... the Xbox's WxH"): the render sizes
    // the Graphics page lists
    int buffer_w = 720, buffer_h = 480;
    const int *aspects;        // the picture shapes offered, in the list's order (indexes into kAspects)
    int aspect_count;
    Str aspect_note;           // under the shapes' list
    bool shadow_pixels;        // shadow quality as the map's size (Ninja Gaiden's 128x128 base), else as its scale
    bool move_flash;           // the move glow setting (hayabusa.ini move_flash: Ninja Gaiden's)
    bool tdata_saves;          // TDATA holds saves too (saves::set_title)
    const saves::Signing *resign; // the Saves page's re-sign: the kinds of file the game signs, how and where (saves::
                               // resign; games.cpp kSign*, from the game's code), ended by an empty one; nullptr: none
    bool pad_ports;            // a port for each pad (not the loader's GameHooks::one_port): the ports card; else every pad is player 1's
    bool two_boards;           // and two keyboard players, a pad page each port (GameHooks::two_boards); else one of each
    bool online;               // has Xbox Live (XNET): the Online page's switch (docs/37 §4: not 3, not Xtreme; Tenchu 3 docs/40)
    bool voice;                // voice chat (BuildProfile::voice): its switch and the microphone / speaker lists
    bool upnp;                 // players connect to each other (matches): the UPnP switch (leaderboards alone need none)
    bool xrevive;              // xRevive's saves can be imported (where xRevive keeps the others' is not known)
    bool same_number;          // its saves are checked for two with one number (2004 names them SAVE GAME NOnn)
    bool soundtracks;          // plays the player's soundtracks (XAPI XFindFirstSoundtrack called: Xtreme only of the
                               // seven, work/doax_st/soundtrack_users.txt; docs/42): the Display page's music row
    unsigned english_for;      // the console languages (bit n: hayabusa.ini language n) it is known to show in English
                               // (tested by the Dead or Alive session, 2026-12-12); untested ones are not claimed
};

extern const SeriesInfo kSeries[]; // kSeriesCount (games.cpp checks both counts when it is built)
extern const GameInfo kGames[];    // kGameCount

const GameInfo &game(); // the shown one (g.module)
const SeriesInfo &series();
int game_by_key(const wchar_t *key);  // launcher.ini module (or --module): its index; unknown or empty: Black
unsigned games_of(install::Edition e); // the games a build holds (1 << GameId each; Ultimate's disc: 1 and 2)
int first_game(unsigned games);        // the first of them (kBlack for none)
int game_for(unsigned games);          // the one to show for them: the shown one, else its series' first, else the first
std::wstring saves_title();            // the shown game's saves title (some discs have their own: games.cpp kOwnTitles)
const saves::Signing *save_signing();  // what the shown game's re-sign signs (nullptr: none; Dead or Alive 3's US disc signs none)

} // namespace launcher
