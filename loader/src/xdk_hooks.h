// What the shared code asks of an XDK layer (xdk/xdk.h; docs/35 §5b D). The replacements are written for XDK 5849's
// libraries; a program of an older XDK has its layer fill this in when the hooks are installed. Empty (the callbacks null,
// the flags false) for 5849 and later: the shared code tests each before calling it.
#pragma once

#include <cstdint>

namespace xd3d {

struct XdkHooks {
    // D3D8 (xdk/oldxdk.cpp): the program keeps its states in tables of its own numbering
    void (*sync_in)();                                     // d3d/pushbuf.cpp pb_flush: before anything reads render_state()
    void (*sync_out)();                                    // CreateDevice: after the default states
    void (*stored)(uint32_t state);                        // a render state written to render_state()
    void (*stored_texture)(uint32_t stage, uint32_t type); // a texture stage state written to texture_state()
    // DSOUND 3936 and before: mix bins are named by a bit mask, not by DSMIXBINS structures (audio/dsound.cpp)
    bool dsound_mask_bins;
    // D3D8's device object: where SetTexture keeps the four stages' textures, SetPalette their palettes 0x10 after them
    // (d3d/resources.cpp device_hold). 0: 5849's and 5659's, +0xF88 (Tenchu US SetTexture 0x33DD60, Ninja Gaiden Black
    // 0x3C79A0, 2004 0x39AC70)
    uint32_t dev_textures;
    // D3D8 3925: binding a surface anywhere holds its parent too while the surface is not held yet (0x1B4960 in Dead or
    // Alive 3's American disc); from 4134 only render targets and depth buffers do
    bool hold_parent;
};
extern XdkHooks g_xdk;

} // namespace xd3d
