// The texture cache's check of a texture's contents (d3d/texture.cpp host_texture): did the game put another picture
// under the same header? Up to 32 KB every dword is read, above that about 4096 of them, one from each group of `step`.
// Which one of its group moves on by one from group to group. It was the first of each group until 2026-12-21: DXT data
// repeats every 2 or 4 dwords, so in a DXT3 or DXT5 texture the dwords read were all alpha, the same in every opaque
// picture, and a new picture in the old one's place was never seen (docs/04 section 12).
#pragma once

#include <cstdint>

inline uint32_t texture_sample_hash(const uint8_t *p, uint32_t bytes, bool moving = true)
{
    uint32_t h = 2166136261u;
    const uint32_t n = bytes / 4;
    const uint32_t *d = (const uint32_t *)p;
    const uint32_t step = n > 8192 ? n / 4096 : 1;
    for (uint32_t i = 0, at = 0; i < n; i += step) {
        h = (h ^ d[i + at < n ? i + at : i]) * 16777619u;
        if (moving && ++at == step) at = 0;
    }
    return h;
}
