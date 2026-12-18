// The console's Xbox Live dashboard: a program of the console's, of no game's module (games/games.cpp: owned by none),
// run for account creation (dashboard.cpp). Gathered by games/known_builds.cpp; moved from build_profile.h (docs/43
// stage 2), values unchanged.
#pragma once

#include "build_profile.h"
#include "games/game_ids.h"

// The Xbox Live part of the console's dashboard (C:\xodash\xonlinedash.xbe, XODASH 5971 on XDK 5849 libraries, title
// FFFE0000): Xbox Live account creation (Insignia: the gamertag). The player's own file, from their xemu hard disk image;
// never shipped. Plain D3D8 as the 2004 updater's (tables: tools/gen_aux_tables.py "XOD"). _rtinit 0x8159D / _cinit
// 0x81545, no fibers, QueryPerformanceCounter's rdtsc 0x7BA16 (work/ng04/profile_probe.py, 2026-11-04).
// The port runs a dashboard by its role (is_known_dashboard: dashboard.cpp, net/online.cpp): a second build given
// Program::Dashboard here is run and read the same way, so give it that only with its tables and its constants checked.
inline const uint32_t kXodQpc[] = {0x7BA16};
inline const BuildProfile kProfileXod = {
    "Xbox Dashboard 5971: xonlinedash.xbe (Xbox Live)",
    0xFFFE0000, 43, Game::XboxDashboard, Program::Dashboard,
    {{0x14CF60, 0x14CF6C}, {0x14CF70, 0x14CFE0}, {0x14CFE4, 0x14CFFC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x001439FC, 0, 0, kXodQpc, 1, 0x0007BA16, "XOD", L"Xbox Live",
};
