// What the game program's pad reader (loader/src/input/sdlpad.cpp) needs of the loader's common.h, for the launcher: the same
// file is built into both, so the launcher sees the pads the game will (launcher_doa/src/pads.cpp).
#pragma once

#include <windows.h>

#include <atomic>

struct PadReaderConfig {
    bool sdl_pads = true;
};
extern PadReaderConfig g_cfg;
void logf(const char *fmt, ...);
