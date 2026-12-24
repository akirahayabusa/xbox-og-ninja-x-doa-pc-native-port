// Tenchu: Return from Darkness / Tenchu 3 Kaiki no Shou's builds (K2 / From Software, 2004; project/docs/38-40). Gathered
// by games/known_builds.cpp. Every value below was read from the build's own XBE and symbols by project/tools/profile_facts.py
// (checked first against Dead or Alive 2 Ultimate's and Ninja Gaiden Black x2.1's profiles: every value the same), the
// four games' side by side (work/tenchu3/profile_facts.txt): the same QueryPerformanceCounter bytes, init tables of the
// same sizes and entries, g_DeviceType_Gamepad at the same place in XPP. XDK 5849 qfe 1, plain D3D8 / DSOUND (no xdk
// layer); no XAPI fibers (no SwitchToFiber of XAPI's shape); the only rdtsc outside the replaced sections is
// QueryPerformanceCounter's. The fs counts are the loader's byte scan's (profile_facts.py scans as patch_fs_accesses
// does; Japan's 42 is what the loader patched, run/t3_jp2 on). Each profile's SHA-256 is written above it for
// shared/known_xbes.inc.
#pragma once

#include "build_profile.h"
#include "games/game_ids.h"
#include "games/patch_sites.h"

// Its image ends at 0x01BE6000 (.data's virtual size 0x17A4D1C): the program's RESERVE (loader/CMakeLists.txt).
// 4:3 only (BuildProfile::widescreen_flag_43): it never reads the console's video settings (no ExQueryNonVolatileSetting
// 0x8 or 0x103 before its CreateDevice, which Dead or Alive 2 / 3 and Ninja Gaiden Black make; run/t3_jp5) and asks for
// no widescreen picture (CreateDevice flags 0x100), so shown as 16:9 its picture was stretched.

// The Japanese disc ("天誅 参 ～回帰ノ章～", title 46530005, From Software)
// default.xbe: a77bf685c53ea4914ef752db8165123bf3a5db62c0c028b546373ae34bc4b5be
inline const uint32_t kTenchu3JpQpc[] = {0x00304852};
constexpr BuildProfile tenchu3_japanese(const char *name, const wchar_t *title)
{
    return {
        name, 0x46530005, 42, Game::Tenchu3, Program::Main,
        {{0x434E20, 0x434E2C}, {0x434E30, 0x434F40}, {0x434F44, 0x434F5C}},
        0x003F84DC, 0, 0, kTenchu3JpQpc, 1, 0x00304852, "T3JP", title,
        false, nullptr, 0, nullptr, nullptr, nullptr, nullptr, true,
    };
}
inline const BuildProfile kProfileTenchu3Jp = tenchu3_japanese("TENCHU 3 (Japan)", L"\u5929\u8A85 \u53C2");
// Its Simplified Chinese translation (the user's, 2026-12-24): the Japanese program with 132 bytes changed, none of them
// code: the certificate's region (all regions) and, in .data, the glyph numbers of the Xbox Live friend states (docs/38).
// The same title id, so its saves are where the Japanese disc's are. A later version of the translation that changes only the disc's data files keeps this
// program; one that changes default.xbe again needs a row of its own.
// default.xbe: 7d8801430c295953cab197c815e88add64f134220af46c3310ef4b4c7fc0e3bc
inline const BuildProfile kProfileTenchu3Zh = tenchu3_japanese("TENCHU 3 (Simplified Chinese translation)", L"\u5929\u8BDB \u53C2");
// The American disc ("Tenchu: Return From Darkness", title 41560026, Activision): the Japanese game built again, its
// libraries 0x380 further back (tools/gen_aux_tables.py, Tenchu's row)
// default.xbe: 0d8203f74d9476dd93637bfbf3d75855b29daf576b752e77600d4ff8460a9d34
inline const uint32_t kTenchu3UsQpc[] = {0x00304222};
inline const BuildProfile kProfileTenchu3Us = {
    "TENCHU: RETURN FROM DARKNESS (USA)",
    0x41560026, 42, Game::Tenchu3, Program::Main,
    {{0x434BA0, 0x434BAC}, {0x434BB0, 0x434CC0}, {0x434CC4, 0x434CDC}},
    0x003F815C, 0, 0, kTenchu3UsQpc, 1, 0x00304222, "T3US", L"Tenchu: Return from Darkness",
    false, nullptr, 0, nullptr, nullptr, nullptr, nullptr, true,
};
// The European disc (title 41560036): its default.xbe starts UK.xbe or France.xbe, each the game built again for its
// language, the libraries 0x540 / 0x5C0 further back than the Japanese one's
// UK.xbe: 878032c73b27bf49a1acc6d6ad508a673a1045ec88489ff13fd0797a4231a3e3
inline const uint32_t kTenchu3UkQpc[] = {0x00304052};
inline const BuildProfile kProfileTenchu3Uk = {
    "TENCHU: RETURN FROM DARKNESS (Europe): UK.xbe",
    0x41560036, 42, Game::Tenchu3, Program::Main,
    {{0x4349C0, 0x4349CC}, {0x4349D0, 0x434AE0}, {0x434AE4, 0x434AFC}},
    0x003F7F9C, 0, 0, kTenchu3UkQpc, 1, 0x00304052, "T3UK", L"Tenchu: Return from Darkness",
    false, nullptr, 0, nullptr, nullptr, nullptr, nullptr, true,
};
// France.xbe: 5018d036a11f2f29b0f1877f08990ae7f176cb5577b5e17f6bf27831cd883600
inline const uint32_t kTenchu3FrQpc[] = {0x00303FD2};
inline const BuildProfile kProfileTenchu3Fr = {
    "TENCHU: RETURN FROM DARKNESS (Europe): France.xbe",
    0x41560036, 42, Game::Tenchu3, Program::Main,
    {{0x434880, 0x43488C}, {0x434890, 0x4349A0}, {0x4349A4, 0x4349BC}},
    0x003F7F1C, 0, 0, kTenchu3FrQpc, 1, 0x00303FD2, "T3FR", L"Tenchu: Return from Darkness",
    false, nullptr, 0, nullptr, nullptr, nullptr, nullptr, true,
};
// default.xbe: c837f74f64ff919dd40a0964588e67b8980d009056312d9faba089c9d7576ec0
// Only D3D8 and XAPI (no DSOUND, no XPP: no controller); which game it starts, and how it chooses, is to be seen at its
// first run (project/docs/40: not yet run)
inline const uint32_t kTenchu3EuBootQpc[] = {0x000116E1};
inline const BuildProfile kProfileTenchu3EuBoot = {
    "TENCHU: RETURN FROM DARKNESS (Europe): default.xbe (starts UK.xbe or France.xbe)",
    0x41560036, 20, Game::Tenchu3, Program::Boot,
    {{0x27D80, 0x27D88}, {0x27D8C, 0x27D94}, {0x27D98, 0x27DA0}},
    0, 0, 0, kTenchu3EuBootQpc, 1, 0x000116E1, "T3EU", L"Tenchu: Return from Darkness",
};
