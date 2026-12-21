// Tenchu 3's installs (games/modules.h).
#include "games/modules.h"

void install_tenchu(const GameInstall &)
{
    // Its co-op and versus are for two on one console: two keyboard players and a remapping for each pad, as Dead or
    // Alive has (the user, 2026-12-21)
    g_game_hooks.two_boards = true;
}
