// BLACK's build (Criterion / EA; the game black-pc, this loader's origin, was written for), gathered by
// games/known_builds.cpp. Moved from build_profile.h (docs/43 stage 2), values unchanged.
#pragma once

#include "build_profile.h"
#include "games/game_ids.h"

// BLACK (Criterion, NTSC-U): numbers from black-pc NOTES.md.
inline const BuildProfile kProfileBlack = {
    "BLACK NTSC-U",
    0x45410083,
    34,
    Game::Black, Program::Main,
    {{0x2964F0, 0x296B6C}, {0x296B70, 0x296B84}, {0, 0}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0027CF4C,
    0,
    0,
    nullptr,
    0,
    0,
    "BLACK",  // its HLE tables (games/black/hle_tables.cpp)
    L"BLACK", // its window title
};
