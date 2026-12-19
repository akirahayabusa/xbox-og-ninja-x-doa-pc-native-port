// Dead or Alive's own code as the loader installs it (games/modules.h install_dead_or_alive): the marker file of Dead or
// Alive Ultimate's disc in the drive, the console address its saves are encrypted with (docs/35 §2.4), and Xtreme's
// soundtracks.
// Moved from the DOA port's kernel/k_file.cpp (is_doa_marker, doa_marker) and kernel/ktable.cpp (install_save_console_id)
// at doa-v1.1.0-final.
#include "games/modules.h"

#include "build_profile.h"
#include "code_patch.h"
#include "common.h"

#include <cstring>
#include <string>
#include <windows.h>

namespace {

// Dead or Alive Ultimate's two discs hold the same files but one: doa1.txt or doa2.txt, which says which disc it is and
// so which game is the main one. 1 looks for d:\doa2.txt when a game is over and starts 2 if it is there (0x3A680: on
// that disc 1 only runs for 2's online lobby). One folder serves both discs here (it may hold either marker), so the
// disc in the drive is that of the game the player started: its marker is there to the game, the other one is not.
int g_disc; // 1 or 2

DiscFile disc_marker(const std::string &name, const std::wstring &folder, std::wstring &other)
{
    if (name != "doa1.txt" && name != "doa2.txt") return DiscFile::Same;
    if (name[3] != '0' + g_disc) return DiscFile::Missing;
    for (const wchar_t *f : {L"doa1.txt", L"doa2.txt"})
        if (GetFileAttributesW((folder + L"\\" + f).c_str()) != INVALID_FILE_ATTRIBUTES) {
            if (widen(name) == f) return DiscFile::Same;
            other = f;
            return DiscFile::Other;
        }
    return DiscFile::Missing;
}

// DOA2's saves are encrypted with the console's MAC address, which they ask XNetGetTitleXnAddr for: with online play
// the PC's own address made every save of the other way "damaged" (run/r030_load of the DOA port). So the saves have an
// address of their own, the same whether online play is on or not.
uint32_t __stdcall save_title_xnaddr(uint8_t *pxna)
{
    static const uint8_t mac[6] = {0x00, 0x50, 0xF2, 0x00, 0x00, 0x01}; // Microsoft's OUI, as Xbox consoles have; never change it
    memset(pxna, 0, 36);
    memcpy(pxna + 10, mac, 6);
    return 1; // XNET_GET_XNADDR_NONE
}

void install_disc_marker(const BuildProfile &p)
{
    // The game the player started; a program started from it keeps that disc (games.h game_option: the programs it
    // starts are given it, as DOA2 starts DOA1 for its online lobby)
    std::wstring given;
    if (game_option("doa_disc", given)) g_disc = _wtoi(given.c_str());
    else {
        g_disc = p.program != Program::Main ? 0 : p.game == Game::DeadOrAlive1 ? 1 : p.game == Game::DeadOrAlive2 ? 2 : 0;
        if (g_disc > 0) game_option_set("doa_disc", std::to_wstring(g_disc));
    }
    if (g_disc == 1 || g_disc == 2) {
        g_game_hooks.disc_file = disc_marker;
        logf("doa: disc %d in the drive (its marker doa%d.txt)", g_disc, g_disc);
    }
}

void install_save_address(uint32_t call)
{
    uint8_t *at = (uint8_t *)(uintptr_t)call;
    if (at[0] != 0xE8) { // a call rel32
        logf("doa: no call at 0x%08x, where the saves ask for the console's address: left as it is", call);
        return;
    }
    codepatch::branch(call, 0xE8, (const void *)&save_title_xnaddr);
    logf("doa: the saves' console address (0x%08x) is the port's own, with or without online play", call);
}

} // namespace

void install_dead_or_alive(const GameInstall &g)
{
    g_game_hooks.two_boards = true; // two can play on one keyboard (the user, 2026-12-04)
    install_disc_marker(g.profile);
    const PatchSites *s = g.profile.patch_sites; // Ultimate's: the call its saves ask the console's address with
    if (s && s->doa_save_xnaddr_call) install_save_address(s->doa_save_xnaddr_call);
    g_game_hooks.soundtracks = g.profile.game == Game::DeadOrAliveXtreme; // docs/42 §3
}
