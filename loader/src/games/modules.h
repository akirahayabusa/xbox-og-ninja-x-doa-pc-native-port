// Each game's own installs, for games/ only: the module's entry (games/games.cpp kModules) and what it is made of. The
// shared code sees install_game (games.h) and none of these (tools/check_layers.py).
#pragma once

#include "games/game_ids.h"
#include "games/games.h"
#include "games/patch_sites.h"

#include <cstdint>

// BLACK (games/black/black.cpp): timing, mouse look, auto-aim, FOV, front end, PC SETTINGS, 60 fps, the vertex snap
void install_black(const GameInstall &g);

// Ninja Gaiden Black and Ninja Gaiden (2004), every program of theirs (games/ninja_gaiden/install.cpp)
void install_ninja_gaiden(const GameInstall &g);
// ... made of: Black (games/ngb/)
void install_ngb_exitmenu(const NgbExitMenuSites &s); // the main menu's EXIT GAME row (ngb_exitmenu.cpp)
void install_ngb_aspect();                            // hayabusa.ini aspect 16:10 / 21:9 (ngb_aspect.cpp)
void install_music51_fix(uint32_t text_va, uint32_t text_size); // the music player's six channels at -96 dB (ngb_music51.cpp)
// ... 2004 (games/ng04/)
void install_ng04_exitmenu(const Ng04ExitMenuSites &s); // the title menu's EXIT GAME row (ng04_exitmenu.cpp)
// ... both (games/ninja_gaiden/)
// Ⓐ cancels the Xbox Live boxes (Black's Ranking, 2004's Master Ninja Tournament) instead of opening the dashboard; 2004's
// downloader goes back instead (ngb_livedash.cpp)
void install_live_boxes(const PatchSites &s);
void install_cpu_textures(uint32_t text_va, uint32_t text_size); // the ripple textures made on the CPU, made once, then copied (ngb_cpu_textures.cpp)
void install_saved_volumes(uint32_t text_va, uint32_t text_size); // the saved sound volumes at a cold start (ngb_sound_boot.cpp)

// Tenchu 3 (games/tenchu/tenchu.cpp): two players on one keyboard
void install_tenchu(const GameInstall &g);

// Dead or Alive 1, 2 Ultimate, 3 and Xtreme (games/doa/doa.cpp): Ultimate's disc marker and saves' address, Xtreme's
// soundtracks
void install_dead_or_alive(const GameInstall &g);
