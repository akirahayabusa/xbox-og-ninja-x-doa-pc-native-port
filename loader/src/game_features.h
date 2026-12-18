// The running program's game and role (build_profile.h: BuildProfile::game, ::program). What a game's builds get before
// they start is its own (games/games.h install_game, games/modules.h).
//
// The running program is g_cfg.profile, set once from default.xbe's hash before anything is installed (main.cpp).
// A program with no profile is one the port does not know (the Insignia Setup Assistant, homebrew): it drives the
// hardware itself (nv2a_display.cpp, usb_ohci.cpp) and gets none of the games' patches.
#pragma once

#include "build_profile.h"

// The running program's game and role
bool running_game(Game g);
bool running_program(Program p);
bool running_unknown(); // no profile: a program the port does not know
