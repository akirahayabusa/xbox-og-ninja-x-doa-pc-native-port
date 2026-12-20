// The 3D voices' filter (audio/hrtf.cpp hrtf::process, four samples at a time) against the plain one it replaced, which
// is kept here alone: the same to the bit. Run by every build (loader CMakeLists.txt hrtf_test; a failure fails it).
// Blocks of every length from 1 to 530 (so not only multiples of four, shorter than the 32-sample ramp, and longer than
// the 512 it does at once), a filter and a delay that stand, change at every block or change now and then, the ramp to
// them inside the block, and buffers at every alignment of a float.
#include "audio/hrtf.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

void logf(const char *, ...) {} // hrtf::load's, not called here

namespace {

using namespace hrtf;

struct OldState {
    float hist[HISTORY] = {};
    uint32_t pos = 0;
    Filter cur;
    bool valid = false;
};

void old_process(OldState &s, const Filter &target, const float *in, float *left, float *right, uint32_t n)
{
    if (!s.valid) {
        s.cur = target;
        s.valid = true;
    }
    // to a new target over one 32-sample frame of the voice processor, as its taps and delay ramp (hakuX-lr #166)
    bool moving = memcmp(&s.cur, &target, sizeof target) != 0;
    for (uint32_t i = 0; i < n; i++) {
        s.hist[s.pos] = in[i];
        float t = moving ? (i < 32 ? (i + 1) / 32.0f : 1.0f) : 0.0f;
        float itd = s.cur.itd + (target.itd - s.cur.itd) * t;
        for (int ch = 0; ch < 2; ch++) {
            float delay = ch == 0 ? (itd > 0 ? itd : 0) : (itd < 0 ? -itd : 0);
            int di = (int)delay;
            float fr = delay - di;
            const float *c0 = s.cur.c[ch], *c1 = target.c[ch];
            float acc = 0;
            for (int k = 0; k < TAPS; k++) {
                uint32_t p = (s.pos - di - k) & (HISTORY - 1);
                float x = s.hist[p];
                if (fr > 0) x = x * (1 - fr) + s.hist[(p - 1) & (HISTORY - 1)] * fr;
                acc += (moving ? c0[k] + (c1[k] - c0[k]) * t : c0[k]) * x;
            }
            (ch == 0 ? left : right)[i] = acc;
        }
        s.pos = (s.pos + 1) & (HISTORY - 1);
    }
    if (moving) s.cur = target;
}

float noise() { return (rand() - RAND_MAX / 2) / (RAND_MAX / 2.0f); }

void any_filter(Filter &f) // taps as the tables' (below 1), a whole delay of up to 42 samples at either ear
{
    for (auto &ear : f.c)
        for (float &c : ear) c = (rand() % 4096 - 2048) / 2048.0f;
    f.itd = (float)(rand() % 85 - 42);
}

} // namespace

int main()
{
    constexpr uint32_t MOST = 530, GUARD = 8;
    static float in[MOST + 4], a[2][MOST + 4 + GUARD], b[2][MOST + 4 + GUARD];
    uint64_t samples = 0;
    srand(20261220);
    for (int change = 0; change < 3; change++) { // never, at every block, at one in four
        State s;
        OldState o;
        Filter f;
        any_filter(f);
        for (uint32_t block = 0; block < 3 * MOST; block++) {
            const uint32_t n = block % MOST + 1, at = block / 3 % 4, to = block / 7 % 4; // the buffers' first float
            if (change == 1 || (change == 2 && rand() % 4 == 0)) any_filter(f);
            for (float &x : in) x = noise();
            for (auto &x : a) for (float &v : x) v = 123.0f;
            memcpy(b, a, sizeof b);
            process(s, f, in + at, a[0] + to, a[1] + (to + 1) % 4, n);
            old_process(o, f, in + at, b[0] + to, b[1] + (to + 1) % 4, n);
            samples += 2 * n;
            if (memcmp(a, b, sizeof a)) { // the guards behind the block too: nothing written past it
                printf("hrtf_test: FAILED: block %u of %u samples (change %d, in +%u, out +%u) differs\n", block, n, change, at, to);
                return 1;
            }
        }
    }
    printf("hrtf_test: %llu samples the same to the bit, all passed\n", (unsigned long long)samples);
    return 0;
}
