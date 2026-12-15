#include "game_features.h"

#include "common.h"
#include "games/games.h"

GameHooks g_game_hooks; // games/games.h

bool running_game(Game g) { return g_cfg.profile && g_cfg.profile->game == g; }
bool running_program(Program p) { return g_cfg.profile && g_cfg.profile->program == p; }
bool running_unknown() { return !g_cfg.profile; }

// Every program the port knows, and what it gets:
//
//                         BLACK  Ninja Gaiden Black          Ninja Gaiden (2004)                     Dashboard
//                                main  arcade SNES           main  SNES  downloader updater
//  BLACK's own patches      x
//  other screen shapes           x(1)                         x(1)
//  HUD at the sides              x(1)                         x(1)
//  EXIT GAME row                 Ngb(3)                       Ng04(3)
//  5.1 music fix                 x
//  CPU textures kept             x     x      x               x     x     x          x            x
//  saved volumes                 x                            x
//  Live boxes cancel (2)         Ngb(3)                       Ng04(3)     Ng04(3)
//
// and Dead or Alive Xtreme the player's music as its soundtracks (the only one of the seven whose code lists them)
//
// (1) where the build's address of it is known (BuildProfile::aspect_const, ::wide2d)
// (2) only when the port's own Xbox Live dashboard cannot run (main.cpp)
// (3) where the build has their addresses (BuildProfile::patch_sites, games/patch_sites.h)
Patches patches_for(const BuildProfile *p)
{
    Patches r;
    if (!p) return r;
    r.black = p->game == Game::Black;
    r.aspect = p->aspect_const != 0;
    r.hud_probe = p->wide2d != nullptr;
    r.cpu_textures = p->game != Game::Black;
    const bool main = p->program == Program::Main;
    // at the build's addresses (games/patch_sites.h): only the builds that have them
    if (const PatchSites *s = p->patch_sites) {
        r.ngb_exit_menu = s->ngb_exit_menu;
        r.ng04_exit_menu = s->ng04_exit_menu;
        r.doa_save_xnaddr_call = s->doa_save_xnaddr_call;
        if (s->live_boxes || s->downloader) r.live_boxes = s;
    }
    switch (p->game) {
    case Game::NinjaGaidenBlack:
        if (main) r.music51 = true, r.saved_volumes = true; // found by their bytes in any build
        break;
    case Game::NinjaGaiden2004:
        if (main) r.saved_volumes = true; // found by its bytes in any build
        break;
    case Game::DeadOrAliveXtreme:
        r.soundtracks = true; // docs/42 §3
        [[fallthrough]];
    case Game::DeadOrAlive1:
    case Game::DeadOrAlive2:
    case Game::DeadOrAlive3:
        r.doa = true;
        break;
    case Game::Black:
    case Game::XboxDashboard:
    case Game::Tenchu3: // none of its own yet (project/docs/40: each is added when a run shows it is needed)
        break;
    }
    return r;
}
