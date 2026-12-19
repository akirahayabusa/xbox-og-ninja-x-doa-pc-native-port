// What Ninja Gaiden Black's and Ninja Gaiden (2004)'s programs get before they start (games/modules.h), in this order:
//
//                         Ninja Gaiden Black          Ninja Gaiden (2004)
//                         main  arcade SNES           main  SNES  downloader updater
//  one controller port    x     x      x              x     x     x          x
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

#include <cmath>

void install_ninja_gaiden(const GameInstall &g)
{
    const BuildProfile &p = g.profile;
    const bool main = p.program == Program::Main;
    g_game_hooks.one_port = true; // one player
    // The SNES trilogy (x2.1's NinjaFCJ / NinjaFCU, 2004's NinjaTomoe / NinjaTrilogy; one code, these tables) never calls
    // SetMixBinHeadroom, so its bins keep the library's 1 (6 dB down, also on the console: the library writes all 32 to
    // the APU at start, x2.1 0x37EAB4), and it sets its one voice to -443. Measured 2026-11-23 (WASAPI loopback, first
    // stage, 20 s): xemu -31.9 dBFS RMS, the port -32.5, Black's chapter 1 -20.9 - barely audible next to the game. By
    // the user's choice it plays 10.5 dB up, the bins' 6 dB and the voice's 4.43 dB given back: about Black's level.
    if (p.program == Program::Snes) {
        g_game_hooks.output_gain = 2.0f * powf(10.0f, 443.0f / 2000.0f);
        logf("SNES trilogy: its sound %.1f dB up (the bins' headroom and the voice's -443 given back)",
             20.0f * log10f(g_game_hooks.output_gain));
    }
    // 2004's downloader draws a button picture into a small target, then writes its label beside it with XFONT (r760)
    if (p.program == Program::Downloader) g_game_hooks.cpu_render_targets = true;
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
