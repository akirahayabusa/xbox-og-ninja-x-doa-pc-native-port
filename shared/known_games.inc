// The games' hayabusa.ini sections: the one list of them, for the game programs (loader settings.cpp) and the launcher,
// both through shared/hayabusa_ini (project/docs/35 §7b: a game's section is registered with its other facts, not named
// in the shared code). A new game: one line here, its section the one its StubProgram (loader/src/games/) and its
// launcher GameInfo (launcher/src/games.cpp) give.
//
//   G(section, lacks)
//     section  [section] in hayabusa.ini, in file order
//     lacks    the settings the game does not have, which it is not given when a file without sections is shared out
//              (hini::split_old_values): space-separated patterns, each "key", "prefix*" (every key starting so) or
//              "key!=value" (the key unless it has that value). A game's own list is a #define of its own here; a list
//              is not borrowed by a game it was not written for.

// Ninja Gaiden: no second keyboard player, no four pads, no voice
#define LACKS_NINJA_GAIDEN "kp1_* kp2_* pad1_* pad2_* pad3_* pad4_* pad_ports pad_swap voice"
// Dead or Alive (DOA docs/07): 16:9 or 4:3 only, no screen flashes, none of Ninja Gaiden's own keys and pad remapping
#define LACKS_DEAD_OR_ALIVE "aspect!=16:9 move_flash kb_* padmap_*"
// 3 and Xtreme: no communicator either (BuildProfile::voice)
#define LACKS_DEAD_OR_ALIVE_3_X LACKS_DEAD_OR_ALIVE " voice"

G("black", LACKS_NINJA_GAIDEN)
G("ng04", LACKS_NINJA_GAIDEN)
G("doa1u", LACKS_DEAD_OR_ALIVE)
G("doa2u", LACKS_DEAD_OR_ALIVE)
G("doa3", LACKS_DEAD_OR_ALIVE_3_X)
G("doax", LACKS_DEAD_OR_ALIVE_3_X)
// Tenchu 3 (project/docs/40): 4:3 only (BuildProfile::widescreen_flag_43; run/t3_jp5: no widescreen setting read, no
// widescreen picture asked for), no screen flashes, a port for each pad but one keyboard player and one remapping
// (the loader's default), no voice
#define LACKS_TENCHU "widescreen aspect move_flash kp1_* kp2_* pad1_* pad2_* pad3_* pad4_* voice"
G("tenchu3", LACKS_TENCHU)

#undef LACKS_NINJA_GAIDEN
#undef LACKS_DEAD_OR_ALIVE
#undef LACKS_DEAD_OR_ALIVE_3_X
#undef LACKS_TENCHU
