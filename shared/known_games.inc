// The games' hayabusa.ini sections: the one list of them, for the game programs (loader settings.cpp) and the launcher,
// both through shared/hayabusa_ini (project/docs/35 §7b: a game's section is registered with its other facts, not named
// in the shared code). A new game: one line here, its section the one its StubProgram (loader/src/games/) and its
// launcher GameInfo (launcher/src/games.cpp) give.
//
//   G(section, lacks, keys)
//     section  [section] in hayabusa.ini, in file order
//     lacks    the settings the game does not have, which it is not given when a file without sections is shared out
//              (hini::split_old_values): space-separated patterns, each "key", "prefix*" (every key starting so) or
//              "key!=value" (the key unless it has that value). A game's own list is a #define of its own here; a list
//              is not borrowed by a game it was not written for.
//     keys     its two keyboard players' default keys (padlayout.h; a game of one keyboard player does not use them)

// Ninja Gaiden: no second keyboard player, no four pads, no voice
#define LACKS_NINJA_GAIDEN "kp1_* kp2_* pad1_* pad2_* pad3_* pad4_* pad_ports pad_swap voice"
// Dead or Alive (DOA docs/07): 16:9 or 4:3 only, no screen flashes, none of Ninja Gaiden's own keys and pad remapping
#define LACKS_DEAD_OR_ALIVE "aspect!=16:9 move_flash kb_* padmap_*"
// 3 and Xtreme: no communicator either (BuildProfile::voice)
#define LACKS_DEAD_OR_ALIVE_3_X LACKS_DEAD_OR_ALIVE " voice"

G("black", LACKS_NINJA_GAIDEN, kPlayerKeys)
G("ng04", LACKS_NINJA_GAIDEN, kPlayerKeys)
G("doa1u", LACKS_DEAD_OR_ALIVE, kPlayerKeys)
G("doa2u", LACKS_DEAD_OR_ALIVE, kPlayerKeys)
G("doa3", LACKS_DEAD_OR_ALIVE_3_X, kPlayerKeys)
G("doax", LACKS_DEAD_OR_ALIVE_3_X, kPlayerKeys)
// Tenchu 3 (project/docs/40): 4:3 only (BuildProfile::widescreen_flag_43; run/t3_jp5: no widescreen setting read, no
// widescreen picture asked for), no screen flashes, two keyboard players and a remapping for each pad as Dead or
// Alive (since 1.2.4; what a player had set before is carried over: hini::carry_player_keys), no voice
#define LACKS_TENCHU "widescreen aspect move_flash kb_* padmap_* voice"
G("tenchu3", LACKS_TENCHU, kPlayerKeysStick)

#undef LACKS_NINJA_GAIDEN
#undef LACKS_DEAD_OR_ALIVE
#undef LACKS_DEAD_OR_ALIVE_3_X
#undef LACKS_TENCHU
