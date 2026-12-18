// The games' ids (build_profile.h declares Game without its values: the shared code names none of them). A new game
// is a value here, a module in games/games.cpp kModules, and its profiles (tests/reach_test.cpp checks that every known
// build's game has exactly one module).
#pragma once

#include <cstdint>

// The game a build belongs to
enum class Game : uint8_t {
    Black,            // BLACK (Criterion / EA, 2006; 黑煞), the game black-pc -- this loader's origin -- was written for
    NinjaGaidenBlack, // Ninja Gaiden Black (忍者龙剑传 黑之章) and the builds patched from it
    NinjaGaiden2004,  // Ninja Gaiden (2004)
    XboxDashboard,    // the console's Xbox Live dashboard
    // Dead or Alive (Team Ninja; games/doa/, docs/35)
    DeadOrAlive1,     // Dead or Alive Ultimate's DOA1
    DeadOrAlive2,     // Dead or Alive Ultimate's DOA2
    DeadOrAlive3,     // Dead or Alive 3
    DeadOrAliveXtreme, // Dead or Alive Xtreme Beach Volleyball
    Tenchu3,          // Tenchu: Return from Darkness / Tenchu 3 Kaiki no Shou (K2 / From Software; games/tenchu/)
};
