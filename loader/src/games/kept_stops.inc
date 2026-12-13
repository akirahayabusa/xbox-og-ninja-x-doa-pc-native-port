// The library stops kept as they are, written by hand (docs/41 §9; games/games.h KeptStop). The user's decision
// (2026-12-13): a function the port cannot reach is not implemented, but a player who reaches one must find in the log
// what was decided and why. One line a program's profile and function:
//   KEPT(profile, address, name, docs/41 section, why: the log's "kept stop:" line, one of the KEPT_WHY_ below)
//   KEPT_INDIRECT(profile, site, docs/41 section, why): a call through a register or memory, in code the game comes to,
//                                                      read by hand (its targets are no stop)
// A line is added only for a decision the user has seen (say which in the commit); project/tools/gen_reach_lists.py
// refuses to write the lists while a stop the games' code comes to has none, and tests/reach_test.cpp fails the build
// when a kept one is replaced or runs (take its line out).

// Why each is kept: the log's "kept stop:" line (undefined at the end)
#define KEPT_WHY_1 \
    "device rebuild (CDevice teardown), reached only when D3DDevice_Reset rebuilds the device; the user's " \
    "decision 2026-12-13: kept as a stop, an open item (U1)"
#define KEPT_WHY_2 \
    "memory unit close: only after a memory unit is reported inserted; none is"
#define KEPT_WHY_3 \
    "voice device open: only with both voice types reported present; none is"
#define KEPT_WHY_4 \
    "keyboard: needs an opened keyboard; none is reported"
#define KEPT_WHY_5 \
    "D3D volume texture, called only from D3DX functions with no caller and no stored address"
#define KEPT_WHY_6 \
    "called when the XACT engine cannot be created; the silent engine always is"

// Ninja Gaiden Black: the device rebuild (docs/41 §5, U1)
KEPT(kProfileNgbBasicX2, 0x003CDC90u, "FUN_003cdc90", "docs/41 §5 U1", KEPT_WHY_1)
KEPT(kProfileNgbHurricaneJp, 0x003CDC90u, "FUN_003cdc90", "docs/41 §5 U1", KEPT_WHY_1)
KEPT(kProfileNgbHurricaneX21, 0x003CDC90u, "FUN_003cdc90", "docs/41 §5 U1", KEPT_WHY_1)
KEPT(kProfileNgbJapanKorea, 0x003CDC90u, "FUN_003cdc90", "docs/41 §5 U1", KEPT_WHY_1)
KEPT(kProfileNgbUs, 0x003CDC90u, "FUN_003cdc90", "docs/41 §5 U1", KEPT_WHY_1)
KEPT(kProfileNgbUsRetail, 0x003CDC90u, "FUN_003cdc90", "docs/41 §5 U1", KEPT_WHY_1)
KEPT(kProfileNgbEurope, 0x003D0350u, "FUN_003d0350", "docs/41 §5 U1", KEPT_WHY_1)

// The Xbox Live dashboard: devices this port never reports (docs/41 §4)
KEPT(kProfileXod, 0x00145E7Bu, "FUN_00145e7b", "docs/41 §4", KEPT_WHY_2)
KEPT(kProfileXod, 0x0014C567u, "FUN_0014c567", "docs/41 §4", KEPT_WHY_3)
KEPT(kProfileXod, 0x0014C7A8u, "XInputGetDeviceDescription", "docs/41 §4", KEPT_WHY_4)
KEPT(kProfileXod, 0x0014C899u, "FUN_0014c899", "docs/41 §4", KEPT_WHY_4)
KEPT(kProfileXod, 0x0014C9AFu, "FUN_0014c9af", "docs/41 §4", KEPT_WHY_4)

// Dead or Alive 1 (and its title update): D3D volume textures, only from D3DX functions nothing calls (docs/41 §6)
KEPT(kProfileDoa1, 0x001684D0u, "FUN_001684d0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1, 0x001684E0u, "FUN_001684e0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1, 0x001687C0u, "FUN_001687c0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1, 0x001687E0u, "FUN_001687e0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1Tu, 0x001687D0u, "FUN_001687d0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1Tu, 0x001687E0u, "FUN_001687e0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1Tu, 0x00168AC0u, "FUN_00168ac0", "docs/41 §6", KEPT_WHY_5)
KEPT(kProfileDoa1Tu, 0x00168AE0u, "FUN_00168ae0", "docs/41 §6", KEPT_WHY_5)

// The 2004 downloader: its sound engine is silent (the user's decision 2026-12-13; docs/41 §7)
KEPT(kProfileNg04Downloader, 0x0007FE46u, "FUN_0007fe46", "docs/41 §7", KEPT_WHY_6)
KEPT(kProfileNg04DownloaderTu, 0x0007FE46u, "FUN_0007fe46", "docs/41 §7", KEPT_WHY_6)

// C++ array constructor iterators (call [esp+0x18], the constructor passed): every caller read by hand (docs/41 §8)
KEPT_INDIRECT(kProfileNg04Downloader, 0x000AEC12u, "docs/41 §8",
    "0xAEC00: constructors XNET 0x6D514 (XNET 0x6D59C-0x6D605); XPP 0xAEC63 passes the stop 0xAF9D8 but "
    "is in the stop 0xAEC22")
KEPT_INDIRECT(kProfileNg04DownloaderTu, 0x000AEC12u, "docs/41 §8",
    "0xAEC00: constructors XNET 0x6D514 (XNET 0x6D59C-0x6D605); XPP 0xAEC63 passes the stop 0xAF9D8 but "
    "is in the stop 0xAEC22")
KEPT_INDIRECT(kProfileNg04Updater, 0x0008CA0Du, "docs/41 §8",
    "0x8C9FB: constructors .text 0x24FC3, D3DX 0x551B3, XNET 0x7B314; XPP 0x8CA5E passes the stop 0x8DCF4 "
    "but is in the stop 0x8CA1D")
KEPT_INDIRECT(kProfileDoaUpdater, 0x0008CE8Du, "docs/41 §8",
    "0x8CE7B: constructors .text 0x24BB5, D3DX 0x54E53, XNET 0x7B314; XPP 0x8CEDE passes the stop 0x8E174 "
    "but is in the stop 0x8CE9D")

#undef KEPT_WHY_1
#undef KEPT_WHY_2
#undef KEPT_WHY_3
#undef KEPT_WHY_4
#undef KEPT_WHY_5
#undef KEPT_WHY_6
