#include "audio/hrtf.h"

#include "common.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <emmintrin.h>
#include <vector>

namespace hrtf {
namespace {

constexpr int AZ_STEPS = 61, EL_STEPS = 31; // 0..180 in 3-degree steps, -90..90 in 6-degree steps

const uint16_t *g_index; // [azimuth step * 31 + elevation step] -> the far ear's 32-byte block; the near ear's follows
const uint8_t *g_blocks; // per block 31 taps and the delay in samples (byte 31)
uint32_t g_nblocks;
uint32_t g_choice;         // where the code that reads them is
std::vector<float> g_taps; // the blocks' taps decoded

// A tap: sign-magnitude minifloat, 1 sign, 3 exponent, 4 mantissa bits, in 2048ths (0x40 = 1/16, 0x7F = 31/32): the
// format measured on retail hardware (hakuX-lr #166, from raddad772's probes; Ryzee119's xbox-apu-hrtf), applied as
// written. Read as plain signed bytes the front filter's tail would be a large negative lobe and its DC gain negative.
// (2.2.19 used 1024ths to make up for the 3D voices' dry centre feed, which it did not mix: docs/05 of the port project.)
float tap(uint8_t b)
{
    int e = (b >> 4) & 7, m = b & 15;
    float v = (e == 0 ? m : (16 + m) << (e - 1)) / 2048.0f;
    return (b & 0x80) ? -v : v;
}

// The library's choice of filter (x2.1 FUN_0037D88F, DSOUND 3936 0x1CB509, 4928 0x1FACC6) reads its tables with
//   movzx ecx, word [reg*2 + index]; fnstsw ax; shl ecx, 5; ...; lea eax / edx, [ecx + blocks]
// The register of the index, the one lea fills and what stands before lea (pops, test ah, jne) differ between the
// versions (docs/05 13 of the port project): they are not asked for.
constexpr uint32_t kReadSize = 13, kLeaGap = 8, kLeaSize = 6; // up to the shl; the most bytes between it and lea; lea
bool reads_tables(const uint8_t *p, uint32_t &index, uint32_t &blocks)
{
    if (p[0] != 0x0F || p[1] != 0xB7 || p[2] != 0x0C || (p[3] & 0xC7) != 0x45) return false; // SIB: no base, reg * 2
    if (p[8] != 0xDF || p[9] != 0xE0 || p[10] != 0xC1 || p[11] != 0xE1 || p[12] != 5) return false;
    for (const uint8_t *q = p + kReadSize; q <= p + kReadSize + kLeaGap; q++)
        if (q[0] == 0x8D && (q[1] == 0x81 || q[1] == 0x91)) {
            memcpy(&index, p + 4, 4);
            memcpy(&blocks, q + 2, 4);
            return true;
        }
    return false;
}

// CFullHRTFSource_GetCenterVolume (x2.1 0x37D774): shl edi, 2; fld [edi + centre]; shl esi, 2; fmul [esi + centre]; ...
// fld [edi + front]; fmul [esi + front]. Two tables of 45 floats, by whole degrees of azimuth and elevation.
const uint8_t kCentrePattern[] = {0xC1, 0xE7, 0x02, 0xD9, 0x87, 0, 0, 0, 0, 0xC1, 0xE6, 0x02, 0xD8, 0x8E};
const float *g_centre, *g_front_share;

// The library's linear-to-millibel conversions: amplitude (0x37A7AB, 2000 log10) and power (0x37D1F1, 1000 log10),
// <= 0 silent (-10000), >= 1 unity; cvttss2si truncates.
int32_t amp_mb(float x) { return x <= 0 ? -10000 : x >= 1 ? 0 : (int32_t)(2000.0f * log10f(x)); }

// Finds the index and the blocks by the code that reads them. First asked before the hooks are written, which keep out of
// what is found here (in_tables). The image is searched once.
bool find()
{
    static bool s_looked;
    if (s_looked) return g_index != nullptr;
    s_looked = true;
    const uint8_t *img = (const uint8_t *)(uintptr_t)0x10000; // the XBE as mapped (its header first)
    uint32_t size = *(const uint32_t *)(img + 0x10C);           // SizeOfImage
    for (uint32_t i = 0; i + kReadSize + kLeaGap + kLeaSize <= size; i++) {
        uint32_t index, blocks;
        if (!reads_tables(img + i, index, blocks)) continue;
        if (index < 0x10000 || index - 0x10000 + AZ_STEPS * EL_STEPS * 2 > size || blocks < 0x10000 || blocks - 0x10000 >= size) continue;
        const uint16_t *idx = (const uint16_t *)(uintptr_t)index;
        uint32_t top = 0;
        bool ok = true;
        for (int k = 0; k < AZ_STEPS * EL_STEPS && ok; k++) {
            ok = (idx[k] & 1) == 0; // pairs: the far ear's block, then the near ear's
            if (idx[k] > top) top = idx[k];
        }
        if (!ok || blocks - 0x10000 + (top + 2) * 32 > size) continue;
        g_index = idx;
        g_blocks = (const uint8_t *)(uintptr_t)blocks;
        g_nblocks = top + 2;
        g_choice = 0x10000 + i;
        return true;
    }
    return false;
}

// FNV-1a over the tables as they stand, in the log: tools/hrtf_tables_check.py holds it against the game's file
uint32_t checksum(uint32_t h, const void *p, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 16777619u;
    return h;
}

} // namespace

bool loaded() { return !g_taps.empty(); }

bool in_tables(uint32_t addr)
{
    if (!find()) return false;
    return addr - (uint32_t)(uintptr_t)g_index < AZ_STEPS * EL_STEPS * 2 || addr - (uint32_t)(uintptr_t)g_blocks < g_nblocks * 32;
}

bool load()
{
    if (loaded()) return true;
    if (!find()) {
        logf("[dsound] HRTF: the library's tables were not found; 3D voices are panned as before");
        return false;
    }
    g_taps.resize(g_nblocks * TAPS);
    for (uint32_t b = 0; b < g_nblocks; b++)
        for (int t = 0; t < TAPS; t++) g_taps[b * TAPS + t] = tap(g_blocks[b * 32 + t]);
    logf("[dsound] HRTF: the library's tables at 0x%08x (index) and 0x%08x (%u filters of 31 taps a ear), from its "
         "filter choice at 0x%08x; checksum %08x", (uint32_t)(uintptr_t)g_index, (uint32_t)(uintptr_t)g_blocks, g_nblocks / 2,
         g_choice, checksum(checksum(2166136261u, g_index, AZ_STEPS * EL_STEPS * 2), g_blocks, g_nblocks * 32));
    const uint8_t *img = (const uint8_t *)(uintptr_t)0x10000; // the XBE as mapped (its header first)
    uint32_t size = *(const uint32_t *)(img + 0x10C);           // SizeOfImage
    for (uint32_t j = 0; j + 40 <= size; j++) { // the centre / front shares of GetCenterVolume
        bool c = true;
        for (uint32_t k = 0; k < sizeof kCentrePattern && c; k++) c = (k >= 5 && k < 9) || img[j + k] == kCentrePattern[k];
        if (!c || *(const uint32_t *)(img + j + 5) != *(const uint32_t *)(img + j + 14)) continue;
        // fld [edi + front] (D9 87), fmul [esi + front] (D8 8E): DSOUND 4928 has a push between them
        for (uint32_t k = j + 18; k + 13 <= j + 60 && k + 13 <= size && !g_centre; k++) {
            if (img[k] != 0xD9 || img[k + 1] != 0x87) continue;
            uint32_t m = k + 6;
            if (img[m] == 0x51) m++; // push ecx
            if (img[m] != 0xD8 || img[m + 1] != 0x8E || *(const uint32_t *)(img + k + 2) != *(const uint32_t *)(img + m + 2)) continue;
            g_centre = (const float *)(uintptr_t) * (const uint32_t *)(img + j + 5);
            g_front_share = (const float *)(uintptr_t) * (const uint32_t *)(img + k + 2);
            logf("[dsound] HRTF: the centre shares at 0x%08x and the front shares at 0x%08x (GetCenterVolume at 0x%08x); "
                 "straight ahead: centre %.3f, HRTF front %.3f", (uint32_t)(uintptr_t)g_centre,
                 (uint32_t)(uintptr_t)g_front_share, 0x10000 + j, g_centre[0] * g_centre[0],
                 1 - g_front_share[0] * g_front_share[0]);
        }
        if (g_centre) break;
    }
    if (!g_centre) logf("[dsound] HRTF: GetCenterVolume's tables were not found; 3D voices feed no dry centre");
    return true;
}

void angles(const float rel[3], const float front[3], const float top[3], const float right[3], float &az, float &el)
{
    auto dot = [&](const float *a) { return a[0] * rel[0] + a[1] * rel[1] + a[2] * rel[2]; };
    float f = dot(front), r = dot(right), u = dot(top);
    float d = sqrtf(rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2]);
    az = el = 0;
    if (d == 0) return;
    // octant approximations of atan, as the library computes them: 45 t below 45 degrees, 90 - 45 / t above
    float h = sqrtf(f * f + r * r), au = fabsf(u);
    el = au < h ? 45.0f * au / h : 90.0f - 45.0f * h / au;
    if (u < 0) el = -el;
    float af = fabsf(f), ar = fabsf(r);
    az = af > ar ? 45.0f * ar / af : ar == 0 ? 0.0f : 90.0f - 45.0f * af / ar;
    if (f < 0) az = 180.0f - az;
    if (r < 0) az = -az;
}

void pick(float az, float el, bool fold, Filter &out)
{
    if (!loaded()) return;
    int q = (int)(el >= 0 ? el + 3.0f : el - 3.0f) / 6 * 6; // truncations, as cvttss2si and idiv
    int aq = abs(q), a;
    float aa = fabsf(az);
    if (aq == 90) a = 0;
    else if (aq > 60) a = (int)(aa + 6.0f) / 12 * 12;
    else if (aq > 30) a = (int)(aa + 3.0f) / 6 * 6;
    else a = (int)(aa + 1.5f) / 3 * 3;
    if (fold && a > 90) a = 180 - a;
    uint32_t ai = (uint32_t)(a / 3), ei = (uint32_t)((q + 90) / 6);
    if (ai >= AZ_STEPS) ai = 0;
    if (ei >= EL_STEPS) ei = 0;
    uint32_t far_block = g_index[ai * EL_STEPS + ei];
    // the far ear: the left one for a source on the right (azimuth >= 0), delayed by the far block's last byte
    const float *far_taps = &g_taps[far_block * TAPS], *near_taps = &g_taps[(far_block + 1) * TAPS];
    bool right_side = az >= 0;
    memcpy(out.c[0], right_side ? far_taps : near_taps, sizeof out.c[0]);
    memcpy(out.c[1], right_side ? near_taps : far_taps, sizeof out.c[1]);
    float delay = g_blocks[far_block * 32 + 31];
    out.itd = right_side ? delay : -delay;
}

bool centre(float az, float el, int32_t &front_mb, int32_t &centre_mb)
{
    if (!g_centre) return false;
    int a = (int)fabsf(az), e = (int)fabsf(el); // cvttss2si of the magnitudes
    if (a >= 45 || e >= 45) {
        front_mb = 0, centre_mb = -10000;
        return true;
    }
    centre_mb = amp_mb(g_centre[a] * g_centre[e]);
    front_mb = amp_mb(1.0f - g_front_share[a] * g_front_share[e]);
    return true;
}

// Samples i .. i + count - 1 of one ear with a filter and a whole delay that stand still: four samples at a time, each
// summed over the taps in the same order as one by one, so the result is the same to the bit.
static void run_ear(const float *c, const float *x, int delay, float *out, uint32_t count)
{
    uint32_t i = 0;
    for (; i + 4 <= count; i += 4) {
        const float *p = x + i - delay;
        __m128 acc = _mm_setzero_ps();
        for (int k = 0; k < TAPS; k++) acc = _mm_add_ps(acc, _mm_mul_ps(_mm_set1_ps(c[k]), _mm_loadu_ps(p - k)));
        _mm_storeu_ps(out + i, acc);
    }
    for (; i < count; i++) {
        float acc = 0;
        for (int k = 0; k < TAPS; k++) acc += c[k] * x[(int)i - delay - k];
        out[i] = acc;
    }
}

void process(State &s, const Filter &target, const float *in, float *left, float *right, uint32_t n)
{
    constexpr uint32_t RAMP = 32, MOST = 512;
    for (; n > MOST; in += MOST, left += MOST, right += MOST, n -= MOST) process(s, target, in, left, right, MOST);
    if (!s.valid) {
        s.cur = target;
        s.valid = true;
    }
    float line[HISTORY + MOST]; // the samples before these, then these
    memcpy(line, s.hist, sizeof s.hist);
    memcpy(line + HISTORY, in, n * sizeof *in);
    const float *x = line + HISTORY;
    // to a new target over one 32-sample frame of the voice processor, as its taps and delay ramp (hakuX-lr #166)
    const bool moving = memcmp(&s.cur, &target, sizeof target) != 0;
    const uint32_t ramp = moving ? std::min(n, RAMP) : 0;
    float *ears[2] = {left, right};
    for (int ch = 0; ch < 2; ch++) {
        const float *c0 = s.cur.c[ch], *c1 = target.c[ch];
        for (uint32_t i = 0; i < ramp; i++) {
            float t = (i + 1) / (float)RAMP;
            float itd = s.cur.itd + (target.itd - s.cur.itd) * t;
            float delay = ch == 0 ? (itd > 0 ? itd : 0) : (itd < 0 ? -itd : 0);
            int di = (int)delay;
            float fr = delay - di, acc = 0;
            for (int k = 0; k < TAPS; k++) {
                const float *p = x + (int)i - di - k;
                float v = p[0];
                if (fr > 0) v = v * (1 - fr) + p[-1] * fr;
                acc += (c0[k] + (c1[k] - c0[k]) * t) * v;
            }
            ears[ch][i] = acc;
        }
        // a delay is a table's byte: whole samples once it stands
        const int delay = (int)(ch == 0 ? std::max(target.itd, 0.0f) : std::max(-target.itd, 0.0f));
        run_ear(c1, x + ramp, delay, ears[ch] + ramp, n - ramp);
    }
    if (moving) s.cur = target;
    memcpy(s.hist, line + n, sizeof s.hist);
}

} // namespace hrtf
