// The texture cache's check (loader/src/d3d/tex_hash.h) sees a new picture under an old header, in every block format
// and size: DXT5 and DXT3 blocks are 4 dwords, the alpha first; an opaque picture's alpha is the same in all of them.
#include "d3d/tex_hash.h"

#include <cstdio>
#include <vector>

static int g_failed;
static void check(const char *what, uint32_t dwords, bool ok)
{
    if (!ok) g_failed++, printf("  tex_hash_test: FAILED %s, %u dwords\n", what, dwords);
}

static uint32_t hash(const std::vector<uint32_t> &v, bool moving = true) { return texture_sample_hash((const uint8_t *)v.data(), (uint32_t)v.size() * 4, moving); }

int main()
{
    int sizes = 0;
    for (uint32_t side = 64; side <= 1024; side *= 2)
        for (int mips = 0; mips < 2; mips++) {
            uint32_t blocks = 0;
            for (uint32_t s = side; s >= 4; s /= 2) {
                blocks += (s / 4) * (s / 4);
                if (!mips) break;
            }
            sizes++;
            for (int part = 0; part < 4; part++) { // one kind of dword changed all over: alpha ends, alpha bits, colours, colour bits
                std::vector<uint32_t> a(blocks * 4, 0x01234567u), b;
                for (uint32_t i = 0; i < a.size(); i += 4) a[i] = 0x0000FFFFu, a[i + 1] = 0;
                b = a;
                for (uint32_t i = part; i < b.size(); i += 4) b[i] ^= 0x00FF00FFu + i;
                check("a DXT5 picture's change is not seen", (uint32_t)a.size(), hash(a) != hash(b));
            }
            std::vector<uint32_t> a(blocks * 2, 0x55AA55AAu), b = a; // DXT1: colours, bits
            for (uint32_t i = 1; i < b.size(); i += 2) b[i] ^= i;
            check("a DXT1 picture's change is not seen", (uint32_t)a.size(), hash(a) != hash(b));
            std::vector<uint32_t> copy = a;
            check("the same picture looks changed", (uint32_t)a.size(), hash(a) == hash(copy));
        }
    // the way it was (cfg:texhash:0) misses it: what the fix is for
    std::vector<uint32_t> a(16384, 0), b = a;
    for (uint32_t i = 2; i < b.size(); i += 4) b[i] = i;
    check("the old check is not what it was", 16384, hash(a, false) == hash(b, false));
    if (g_failed) return 1;
    printf("  tex_hash_test: %d sizes, all passed\n", sizes);
    return 0;
}
