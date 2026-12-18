// Dead or Alive's builds (docs/35 §2.4): Dead or Alive Ultimate (DOA1, DOA2, the disc's start program, its updater and
// title update), Dead or Alive 3 (US, Europe, Japan, Asia) and Dead or Alive Xtreme Beach Volleyball. Gathered by
// games/known_builds.cpp; moved from the DOA port's loader/src/build_profile.h at doa-v1.1.0-final (3b92946), values unchanged.
// Each profile's SHA-256 (and the disc-1 aliases) is written above it for shared/known_xbes.inc (docs/35 step 5).
#pragma once

#include "build_profile.h"
#include "games/game_ids.h"
#include "games/patch_sites.h"

// DEAD OR ALIVE ULTIMATE (title 54430006, XBEs of 2004-09/10; XDK 5849, plain D3D8 / DSOUND: tables by name,
// tools/gen_aux_tables.py "DOA2" / "DOA1"). Each of the two discs has all of it: the same files but for the XBEs'
// signatures and certificates and a marker file, doa1.txt or doa2.txt, which tells default.xbe the game to start
// (docs/00, docs/01 of the DOA port project). Disc 2's programs are the profiles; disc 1's are them signed again (header
// and certificate only). Initializer tables from _rtinit / _cinit; rdtsc only in QueryPerformanceCounter; both games run
// on XAPI fibers.

// Where XPP keeps the Xbox Communicator's port bits, microphone and headphone (BuildProfile::voice, input/voice.cpp)
inline const VoicePorts kVoiceDoa2 = {0x003B8594, 0x003B85A0};
inline const VoicePorts kVoiceDoa1 = {0x00222794, 0x002227A0};
inline const VoicePorts kVoiceDoa2Tu = {0x003BBF74, 0x003BBF80};
inline const VoicePorts kVoiceDoa1Tu = {0x00222A94, 0x00222AA0};

// The calls where the saves ask XNetGetTitleXnAddr for the address they are encrypted with (games/patch_sites.h)
inline const PatchSites kPatchSitesDoa2 = {nullptr, nullptr, nullptr, false, 0x0002129C};
inline const PatchSites kPatchSitesDoa1 = {nullptr, nullptr, nullptr, false, 0x000A4786};
inline const PatchSites kPatchSitesDoa2Tu = {nullptr, nullptr, nullptr, false, 0x00021485};
inline const PatchSites kPatchSitesDoa1Tu = {nullptr, nullptr, nullptr, false, 0x000A49C6};

// DOA2.xbe: 30d5bd3ff363afb72ea4d5058537013e284df0930f1921d345aeaf44af288a0c (disc 1: 33d1088d4413615be9056d6c0c4865df1fb4c51fa47162d4262792e327f4ffbe)
inline const uint32_t kDoa2Qpc[] = {0x002BAD6F};
inline const BuildProfile kProfileDoa2 = {
    "DEAD OR ALIVE ULTIMATE: DOA2.xbe (Dead or Alive 2 Ultimate)",
    0x54430006, 46, Game::DeadOrAlive2, Program::Main,
    {{0x497580, 0x49758C}, {0x497590, 0x4976B0}, {0x4976B4, 0x4976CC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003B845C, 0x002BB809, 0x00F2A4C0, kDoa2Qpc, 1, 0x002BAD6F, "DOA2", L"Dead or Alive 2 Ultimate",
    false, nullptr, 0, nullptr, &kPatchSitesDoa2,
    nullptr, true, &kVoiceDoa2, true,
};
// Doa1.xbe: 938b6017aecbecacec39ddee93c8faa91d2fbacd972a317606ee7562c7653108 (disc 1: 8d4c14a7443f6d3aca4577fde7759abbb9863aeb97833f7f8af0054b59d40787)
inline const uint32_t kDoa1Qpc[] = {0x000ADB82};
inline const BuildProfile kProfileDoa1 = {
    "DEAD OR ALIVE ULTIMATE: Doa1.xbe (Dead or Alive 1 Ultimate)",
    0x54430006, 109, Game::DeadOrAlive1, Program::Main,
    {{0x2B2280, 0x2B228C}, {0x2B2290, 0x2B22D0}, {0x2B22D4, 0x2B22EC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0022265C, 0x000ADB02, 0x0096FA28, kDoa1Qpc, 1, 0x000ADB82, "DOA1", L"Dead or Alive 1 Ultimate",
    false, nullptr, 0, nullptr, &kPatchSitesDoa1,
    nullptr, true, &kVoiceDoa1, true,
};
// Their title update (TDATA\54430006\$u from Xbox Live; docs/09 of the DOA port): the disc's programs built again with the
// same libraries, further on by one shift; installed, it runs instead of the disc's.
// doa2.xbe: 4a9e2a25e129faced5ec2ceb1a6ff8a4b81eb271d5ea23474c67a37874d97b4e (DOA2.xbe, the libraries 0x39E0 further on)
inline const uint32_t kDoa2TuQpc[] = {0x002BE54F};
inline const BuildProfile kProfileDoa2Tu = {
    "DEAD OR ALIVE ULTIMATE: title update doa2.xbe (Dead or Alive 2 Ultimate)",
    0x54430006, 46, Game::DeadOrAlive2, Program::Main,
    {{0x49D500, 0x49D50C}, {0x49D510, 0x49D634}, {0x49D638, 0x49D650}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003BBE3C, 0x002BEFB7, 0x00F30900, kDoa2TuQpc, 1, 0x002BE54F, "DOA2TU", L"Dead or Alive 2 Ultimate",
    false, nullptr, 0, nullptr, &kPatchSitesDoa2Tu,
    nullptr, true, &kVoiceDoa2Tu, true,
};
// doa1.xbe: f4777aa2f252e8d3c9afcee4f875c98b96f5946bb2ab67c0cf8eeca1729b12c7 (Doa1.xbe, the libraries 0x300 further on)
inline const uint32_t kDoa1TuQpc[] = {0x000ADE62};
inline const BuildProfile kProfileDoa1Tu = {
    "DEAD OR ALIVE ULTIMATE: title update doa1.xbe (Dead or Alive 1 Ultimate)",
    0x54430006, 109, Game::DeadOrAlive1, Program::Main,
    {{0x2B2580, 0x2B258C}, {0x2B2590, 0x2B25D0}, {0x2B25D4, 0x2B25EC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0022295C, 0x000ADDE2, 0x0096FD20, kDoa1TuQpc, 1, 0x000ADE62, "DOA1TU", L"Dead or Alive 1 Ultimate",
    false, nullptr, 0, nullptr, &kPatchSitesDoa1Tu,
    nullptr, true, &kVoiceDoa1Tu, true,
};
// default.xbe: 07e468c8e535696e69764404427729a11b41fe21233695bb227bcb1ff97fa288 (disc 1: 7d449965fd0a46f64befaad699efea62ccb3b7c9f700497ff6eea726390aad2e)
// XAPI only: reads the marker file and starts DOA2.xbe or Doa1.xbe. No library section to hook, so no tables (nullptr: a
// name the games do not register stops the program, d3d/dispatch.cpp install_d3d_hooks).
inline const BuildProfile kProfileDoaBoot = {
    "DEAD OR ALIVE ULTIMATE: default.xbe (starts DOA2.xbe or Doa1.xbe)",
    0x54430006, 26, Game::DeadOrAlive2, Program::Boot,
    {{0, 0}, {0, 0}, {0, 0}},
    {nullptr},
    0, 0, 0, nullptr, 0, 0, nullptr, L"Dead or Alive Ultimate",
    false, nullptr, 0, nullptr, nullptr, nullptr, true, nullptr, true,
};
// update.xbe: e34e715e0078fea5d16ac65e8d368ed86f4c0ed8989d9ea1e9e43f6e1beb85fe
// "Online Updater Application" (libraries UPDATE and XONLINLS, XDK 5849, plain D3D8 / DSOUND): the game starts it when
// Xbox Live asks for the title update (Insignia does, docs/09). _rtinit 0x1A877 / _cinit 0x1A81F, no fibers; 37 fs sites;
// the rdtsc of .text is QueryPerformanceCounter's.
inline const uint32_t kDoaUpQpc[] = {0x00017DF4};
inline const BuildProfile kProfileDoaUpdater = {
    "DEAD OR ALIVE ULTIMATE: update.xbe (Xbox Live title updater)",
    0x54430006, 37, Game::DeadOrAlive2, Program::Updater,
    {{0x94160, 0x9416C}, {0x94170, 0x941B0}, {0x941B4, 0x941CC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0008CA34, 0, 0, kDoaUpQpc, 1, 0x00017DF4, "DOAUP", L"Dead or Alive Ultimate",
    false, nullptr, 0, nullptr, nullptr, nullptr, true, nullptr, true,
};

// The CRI middleware's lock in Dead or Alive 3 and Xtreme (BuildProfile::cri_lock, kernel/cri_lock.cpp), with the
// library's count wrappers of it (Dead or Alive 3: the stream joints'; Xtreme: the stream reader's 0x18B610 and the
// stream joints' 0x1931D0, which Get / Put / Unget of every ring buffer take). Found by their bytes in each build
// (2026-12-16); Xtreme's third such pair, 0x193EB0, counts the server's set-up, not the lock. Xtreme's server thread
// (0x189D60) runs its pass through 0x193E30; Dead or Alive 3 has no server thread (lanes 4 and 5 only).
inline const CriLockSites kCriLockDoa3 = {0x0016A450, 0x0016A490, {{0x0016C080, 0x0016C0A0, 0x00B24FD8}}};
inline const CriLockSites kCriLockDoa3Eu = {0x00192F40, 0x00192F80, {{0x001947D0, 0x001947F0, 0x0040D2D4}}};
inline const CriLockSites kCriLockDoa3Jp = {0x001925D0, 0x00192610, {{0x00193E60, 0x00193E80, 0x0040C894}}};
inline const CriLockSites kCriLockDoa3As = {0x0018F920, 0x0018F960, {{0x00191190, 0x001911B0, 0x00409234}}};
inline const CriLockSites kCriLockDoax = {0x00189C40, 0x00189C80,
                                          {{0x0018B610, 0x0018B630, 0x003B77A8}, {0x001931D0, 0x001931F0, 0x003B7F60}},
                                          0x00193E30};

// DEAD OR ALIVE 3 (title 54430001, XBE of 2001-10-26; D3D8 1.0.3925, DSOUND 3936, XAPI 3911, plain, not LTCG; xdk/3925).
// default.xbe: e523dd15d0765899a43a1824c023e0219d129e9a8b41e8213e4e645755d2bfa3
// Initializer tables from _rtinit (0x168411) and _cinit (0x1683B9); it runs on XAPI fibers. Its only rdtsc (0x1810D2) is
// in a function that does not use the result.
inline const BuildProfile kProfileDoa3 = {
    "DEAD OR ALIVE 3",
    0x54430001, 28, Game::DeadOrAlive3, Program::Main,
    {{0x219640, 0x21964C}, {0x219650, 0x2196F4}, {0x2196F8, 0x21970C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x001E59E0, 0x00164FEF, 0x00B228C8, nullptr, 0, 0, "DOA3", L"Dead or Alive 3",
    false, nullptr, 0, nullptr, nullptr, &kCriLockDoa3, true, nullptr, true,
};
// ... its European disc ("Dead or Alive 3 (Europe, Australia) (En,Ja,Fr,De,Es,It)"): the same game built again on
// 2002-02-14 with XDK 4134 (D3D8 1.0.4134; xdk/4134), published as title 4D53002D, PAL region. Its own addresses: the init
// tables at .data's start as the US disc's, XAPI's QueryPerformanceCounter (an rdtsc the US disc does not have),
// SwitchToFiber 0x18D343, the CRI lock (the same code as the US disc's).
// default.xbe: 2d1b63b072fdefcd97174afeb28a111ce9443633f3f2a12122a8dea3fca037ab
inline const uint32_t kDoa3EuQpc[] = {0x0018C0B8};
inline const BuildProfile kProfileDoa3Eu = {
    "DEAD OR ALIVE 3 (Europe)",
    0x4D53002D, 28, Game::DeadOrAlive3, Program::Main,
    {{0x252A60, 0x252A6C}, {0x252A70, 0x252B6C}, {0x252B70, 0x252B84}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x00211140, 0x0018D343, 0x0040ABB8, kDoa3EuQpc, 1, 0x0018C0B8, "DOA3EU", L"Dead or Alive 3",
    false, nullptr, 0, nullptr, nullptr, &kCriLockDoa3Eu, true, nullptr, true,
};
// ... its Japanese disc ("Dead or Alive 3 (Japan) (En,Ja,Fr,De,Es,It)"): the European disc's game built 6 days earlier
// (2002-02-08), title 54430001 as the US disc's. Its libraries are the European disc's 0x940 further back, byte for byte
// but addresses (tools/gen_aux_tables.py SAME_LIBRARIES); its own .text and .data addresses.
// default.xbe: 469cb086048020d04fbc45b05fd5c470b479f06013d77d736c0ea11df5de85df
inline const uint32_t kDoa3JpQpc[] = {0x0018B748};
inline const BuildProfile kProfileDoa3Jp = {
    "DEAD OR ALIVE 3 (Japan)",
    0x54430001, 28, Game::DeadOrAlive3, Program::Main,
    {{0x252060, 0x25206C}, {0x252070, 0x25216C}, {0x252170, 0x252184}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x00210800, 0x0018C9D3, 0x0040A178, kDoa3JpQpc, 1, 0x0018B748, "DOA3JP", L"Dead or Alive 3",
    false, nullptr, 0, nullptr, nullptr, &kCriLockDoa3Jp, true, nullptr, true,
};
// ... its Asian disc ("Dead or Alive 3 (Asia, Korea) (En,Fr,De,Es,It)"): built again on 2002-11-28, title 54430001; the
// European disc's libraries 0x3D40 further back, byte for byte but addresses, and its data files the European disc's
// byte for byte. Its own .text and .data addresses.
// default.xbe: c7a0371905698076e1a70854a46b042cd302c833b742f41b4d368f02671e390e
inline const uint32_t kDoa3AsQpc[] = {0x00188AA0};
inline const BuildProfile kProfileDoa3As = {
    "DEAD OR ALIVE 3 (Asia)",
    0x54430001, 28, Game::DeadOrAlive3, Program::Main,
    {{0x24EA80, 0x24EA8C}, {0x24EA90, 0x24EB48}, {0x24EB4C, 0x24EB60}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0020D400, 0x00189D2B, 0x00406B18, kDoa3AsQpc, 1, 0x00188AA0, "DOA3AS", L"Dead or Alive 3",
    false, nullptr, 0, nullptr, nullptr, &kCriLockDoa3As, true, nullptr, true,
};

// DEAD OR ALIVE XTREME BEACH VOLLEYBALL (title 54430007, XBE of 2003-01-10; XDK 4928, plain, not LTCG; xdk/4928)
// default.xbe: 053d44e885fa33c1d15d909a533f39dfbd976e97eeaf67e4fdef8438ea7e5c54
inline const uint32_t kDoaxQpc[] = {0x001830D3};
inline const BuildProfile kProfileDoax = {
    "DEAD OR ALIVE XTREME BEACH VOLLEYBALL",
    0x54430007, 35, Game::DeadOrAliveXtreme, Program::Main,
    {{0x281A20, 0x281A2C}, {0x281A30, 0x281EA0}, {0x281EA4, 0x281EB8}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x00231E54, 0x0018305A, 0x003B5258, kDoaxQpc, 1, 0x001830D3, "DOAX", L"Dead or Alive Xtreme Beach Volleyball",
    false, nullptr, 0, nullptr, nullptr, &kCriLockDoax, true, nullptr, true,
};
