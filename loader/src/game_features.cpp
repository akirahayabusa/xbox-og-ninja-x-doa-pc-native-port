#include "game_features.h"

#include "common.h"
#include "games/games.h"

GameHooks g_game_hooks; // games/games.h

bool running_game(Game g) { return g_cfg.profile && g_cfg.profile->game == g; }
bool running_program(Program p) { return g_cfg.profile && g_cfg.profile->program == p; }
bool running_unknown() { return !g_cfg.profile; }
