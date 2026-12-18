// What Ninja Gaiden Black's and Ninja Gaiden (2004)'s programs get before they start (games/modules.h), in this order:
//
//                         Ninja Gaiden Black          Ninja Gaiden (2004)
//                         main  arcade SNES           main  SNES  downloader updater
//  other screen shapes    x(1)                        x(1)
//  EXIT GAME row          Ngb(2)                      Ng04(2)
//  5.1 music fix          x
//  CPU textures kept      x     x      x              x     x     x          x
//  saved volumes          x                           x
//  HUD at the sides       x(1)                        x(1)
//  Live boxes cancel (3)  Ngb(2)                      Ng04(2)     Ng04(2)
//
// (1) where the build's address of it is known (BuildProfile::aspect_const, ::wide2d)
// (2) where the build has their addresses (BuildProfile::patch_sites, games/patch_sites.h)
// (3) only when the port's own Xbox Live dashboard cannot run (GameInstall::live_dash)
// The CPU textures, 5.1 music and saved volumes are found by their bytes in any build of theirs.
#include "games/modules.h"

#include "build_profile.h"
#include "common.h"
#include "d3d/dispatch.h"

void install_ninja_gaiden(const GameInstall &g)
{
    const BuildProfile &p = g.profile;
    const bool main = p.program == Program::Main;
    if (p.aspect_const) { // a widescreen shape other than 16:9 where the build's 16/9 constant is known
        install_ngb_aspect();
        g_game_hooks.other_shapes = true;
    }
    const PatchSites *s = p.patch_sites;
    if (s && s->ngb_exit_menu) install_ngb_exitmenu(*s->ngb_exit_menu); // the main menu's EXIT GAME row
    if (s && s->ng04_exit_menu) install_ng04_exitmenu(*s->ng04_exit_menu); // 2004's title menu: the same, its own way
    if (g.text_size) {
        if (main && p.game == Game::NinjaGaidenBlack) install_music51_fix(g.text_va, g.text_size); // six channels at -96 dB
        install_cpu_textures(g.text_va, g.text_size);
        if (main) install_saved_volumes(g.text_va, g.text_size); // at a cold start
        if (p.wide2d) xd3d::install_hud_probe((uint8_t *)(uintptr_t)g.text_va, g.text_size); // in play, as the game says
    }
    // Ⓐ in Ranking's Live boxes (and 2004's Master Ninja Tournament): the port's Xbox Live dashboard when it can run, else
    // cancel as Ⓑ
    if (!g.live_dash && s && (s->live_boxes || s->downloader)) install_live_boxes(*s);
}
