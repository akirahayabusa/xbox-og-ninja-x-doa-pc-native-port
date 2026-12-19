// BLACK's own code as the loader installs it (games.h install_black): its patches, and the hooks through which the
// shared code reaches its PC input, its tests and its view model while it runs (docs/35 §2.4).
#include "games/modules.h"

#include "common.h"
#include "games/black/fe/calls.h"
#include "games/black/fe/pages.h"
#include "games/black/fov.h"
#include "games/black/input/autoaim.h"
#include "games/black/input/bindings.h"
#include "games/black/input/mouselook.h"
#include "games/black/input/movies.h"
#include "games/black/timing.h"
#include "input/mouse.h"
#include "input/padkeys.h"

#include <cstring>

namespace {

// Mouse: movement since the previous poll (the game polls once per frame) becomes this frame's rotation
// (input/mouselook.cpp); buttons and the wheel are bindable keys (input/bindings.cpp). Returns the wheel notches.
int mouse_look(bool live, int script_mx, int script_my, int *raw_wheel)
{
    int dx, dy, wheel;
    mouse::take(&dx, &dy, &wheel);
    *raw_wheel = wheel; // the key bindings page takes the wheel with the mouse let go too
    if (!live) dx = dy = wheel = 0;
    dx += script_mx; // scripted moves work without focus
    dy += script_my;
    float k = 0.022f * g_cfg.mouse_sens; // degrees per count
    // The game's yaw rate is positive to the left and its pitch rate positive downwards (mouse dy > 0 = towards
    // the user = look down).
    mouselook_set_frame(-dx * k, (g_cfg.mouse_invert ? -dy : dy) * k);
    return wheel;
}

// Mouse look, the key bindings and the movie skip read BLACK's game objects (binding table 0x2F3BD4, the movie player
// at *0x2D45F0)
void pc_input(padkeys::Pad &p, bool focus, int script_mx, int script_my)
{
    bool live = focus && mouse::held();
    int raw_wheel;
    int wheel = mouse_look(live, script_mx, script_my, &raw_wheel);
    if (!bindings::capture_poll(focus, raw_wheel)) // while the key bindings page waits for a key, keys bind instead
        bindings::apply(p.buttons, p.analog, p.lx, p.ly, p.rx, p.ry, focus, live, wheel);
    movies_poll(p.buttons, p.analog, bindings::menu_select_held());
}

// Tests: show in-game hint N as BLACK does (FUN_0012B3C0: eax = N, arguments the HUD (*0x2D12E4 + 0xC) and a
// 16-byte vector it keeps at +0x22B0; FUN_0012C110 is the game's own caller). Hints 12, 13, 23, 87 and 24 stop the game
// until A (PRESS A TO CONTINUE).
void show_hint(int id)
{
    uint32_t root = *(const uint32_t *)(uintptr_t)0x002D12E4;
    uint32_t hud = root ? *(const uint32_t *)(uintptr_t)(root + 0xC) : 0;
    if (!hud) {
        logf("[input] tests: no HUD for hint %d", id);
        return;
    }
    alignas(16) float vec[4];
    memcpy(vec, (const void *)(uintptr_t)(hud + 0x22B0), sizeof vec);
    float *v = vec;
    uint32_t fn = 0x0012B3C0;
    logf("[input] tests: showing hint %d", id);
    __asm {
        push v
        push hud
        mov eax, id
        call fn
    }
}

// --skip-videos: a missing video is a fatal disc error, so the 9-second logo video plays instead of every other one
// (the title background AK_N stays)
DiscFile skip_videos(const std::string &name, const std::wstring &, std::wstring &other)
{
    bool xmv = name.size() > 4 && name.compare(name.size() - 4, 4, ".xmv") == 0;
    if (!xmv || name == "lo_n_us.xmv" || name == "ak_n.xmv") return DiscFile::Same;
    other = L"LO_n_US.xmv";
    return DiscFile::Other;
}

} // namespace

void install_black(const GameInstall &)
{
    g_game_hooks.one_port = true; // one player
    // The 1/8-pixel vertex snap (d3d/nv2a_vsh.cpp) came with BLACK's port for its destructible walls (163c55e); in
    // Ninja Gaiden it moved only the vertex-program path, and the shadow pass over fixed-function ground flickered
    g_cfg.vs_snap = true;
    install_timing_patches();
    install_mouselook_patches();
    install_autoaim_patch();
    install_fov_patch();
    install_fe_calls();
    if (g_cfg.pc_menus) { // the in-game PC SETTINGS pages, from the user's own front-end file
        std::wstring cache = g_cfg.port_dir + L"\\cache\\menus";
        if (fe_build_pages(host_full_path(g_cfg.game_dir), cache)) g_cfg.menu_cache = cache;
    }
    // BLACK runs at 30 fps and needs patches for 60; Ninja Gaiden Black is a 60 fps game as it is.
    if (g_cfg.fps == 60 && !install_60fps_patches()) g_cfg.fps = 30;
    g_game_hooks.interval_two_every_vblank = g_cfg.fps == 60; // its update uses frame time (d3d/device.cpp)
    g_game_hooks.screen_offset_base = 0.0f;
    g_game_hooks.pc_input = pc_input;
    g_game_hooks.script_key = bindings::script_hold;
    g_game_hooks.test_hint = show_hint;
    g_game_hooks.viewmodel_scale = fov_viewmodel_scale;
    if (g_cfg.skip_videos) g_game_hooks.disc_file = skip_videos;
}
