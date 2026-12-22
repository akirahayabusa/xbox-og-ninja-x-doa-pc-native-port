#include "doa_profile.h"

#include <algorithm>
#include <cstring>
#include <thread>

namespace doa_profile {

const uint8_t kPortAddress[6] = {0x00, 0x50, 0xF2, 0x00, 0x00, 0x01};

namespace {

#include "blowfish_tables.inc"

constexpr size_t kHeader = 24; // the signature and the seed
const char kEnd[] = "Lightning Offering Guy"; // with its 0, before the padding (DOA2.xbe 0x3C1E00, read at 0x20610)
const uint8_t kPad[7] = {0x8D, 0xF4, 0x8E, 0x6D, 0x93, 0x4D, 0x82}; // the padding (0x3C298C, compared at 0x217DE)

struct Mt { // MT19937 (Matsumoto, Nishimura), as the game's 0x1FD20 / 0x1FD60 / 0x1FEF0
    uint32_t s[624];
    int i = 624;
    void seed(uint32_t v)
    {
        s[0] = v;
        for (int k = 1; k < 624; k++) s[k] = 1812433253u * (s[k - 1] ^ (s[k - 1] >> 30)) + k;
        i = 624;
    }
    void seed(const uint32_t *key, int len)
    {
        seed(19650218u);
        int a = 1, b = 0;
        for (int c = std::max(624, len); c; c--) {
            s[a] = (s[a] ^ ((s[a - 1] ^ (s[a - 1] >> 30)) * 1664525u)) + key[b] + b;
            if (++a >= 624) s[0] = s[623], a = 1;
            if (++b >= len) b = 0;
        }
        for (int c = 623; c; c--) {
            s[a] = (s[a] ^ ((s[a - 1] ^ (s[a - 1] >> 30)) * 1566083941u)) - a;
            if (++a >= 624) s[0] = s[623], a = 1;
        }
        s[0] = 0x80000000u;
        i = 624;
    }
    uint32_t next()
    {
        if (i >= 624) {
            for (int k = 0; k < 624; k++) {
                const uint32_t y = (s[k] & 0x80000000u) | (s[(k + 1) % 624] & 0x7fffffffu);
                s[k] = s[(k + 397) % 624] ^ (y >> 1) ^ (y & 1 ? 0x9908b0dfu : 0);
            }
            i = 0;
        }
        uint32_t y = s[i++];
        y ^= y >> 11;
        y ^= (y << 7) & 0x9d2c5680u;
        y ^= (y << 15) & 0xefc60000u;
        return y ^ (y >> 18);
    }
};

struct Blowfish {
    uint32_t p[18], s[4][256];
    uint32_t f(uint32_t x) const { return ((s[0][x >> 24] + s[1][(x >> 16) & 255]) ^ s[2][(x >> 8) & 255]) + s[3][x & 255]; }
    void encrypt(uint32_t &l, uint32_t &r) const
    {
        for (int k = 0; k < 16; k += 2) l ^= p[k], r ^= f(l), r ^= p[k + 1], l ^= f(r);
        l ^= p[16], r ^= p[17];
        std::swap(l, r);
    }
    void decrypt(uint32_t &l, uint32_t &r) const
    {
        for (int k = 17; k > 1; k -= 2) l ^= p[k], r ^= f(l), r ^= p[k - 1], l ^= f(r);
        l ^= p[1], r ^= p[0];
        std::swap(l, r);
    }
    explicit Blowfish(const uint8_t *key, int len) // the bytes taken big-endian, as the game's 0x23250
    {
        memcpy(p, kBlowfishP, sizeof p);
        memcpy(s, kBlowfishS, sizeof s);
        for (int k = 0, j = 0; k < 18; k++) {
            uint32_t d = 0;
            for (int n = 0; n < 4; n++, j = (j + 1) % len) d = d << 8 | key[j];
            p[k] ^= d;
        }
        uint32_t l = 0, r = 0;
        for (int k = 0; k < 18; k += 2) encrypt(l, r), p[k] = l, p[k + 1] = r;
        for (int b = 0; b < 4; b++)
            for (int k = 0; k < 256; k += 2) encrypt(l, r), s[b][k] = l, s[b][k + 1] = r;
    }
};

uint32_t word(const uint8_t *p) { return (uint32_t)p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
void put(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24); }

// The stream and the cipher of a file with an address
struct Keys {
    Mt mt;
    uint8_t key[56];
    Keys(uint32_t seed, const uint8_t a[6])
    {
        const uint32_t words[3] = {seed, word(a), (uint32_t)a[4] | (uint32_t)a[5] << 8};
        mt.seed(words, 3);
        for (int k = 0; k < 14; k++) put(key + 4 * k, mt.next());
    }
};

bool shaped(const std::vector<uint8_t> &f) { return f.size() >= kHeader + 32 && (f.size() - kHeader) % 8 == 0; }

// The plain body (the whole of it, or only its first block and its last four, which hold the end and the padding: the
// rest of `out` then left as it was)
void decrypt(const std::vector<uint8_t> &f, const uint8_t a[6], std::vector<uint8_t> &out, bool ends_only)
{
    const size_t n = f.size() - kHeader, tail = n - 32;
    Keys k(word(f.data() + 20), a);
    const Blowfish bf(k.key, 56);
    out.resize(n);
    const uint8_t *in = f.data() + kHeader;
    for (size_t at = 0; at < n; at += 8) {
        uint32_t s0 = k.mt.next(), s1 = k.mt.next();
        if (ends_only && at != 0 && at < tail) continue;
        uint32_t l = word(in + at) ^ s0, r = word(in + at + 4) ^ s1;
        bf.decrypt(l, r);
        put(out.data() + at, l), put(out.data() + at + 4, r);
    }
}

bool plain_ok(const std::vector<uint8_t> &plain)
{
    const size_t pad = plain[0], end = plain.size() - pad;
    return pad < 8 && !memcmp(plain.data() + end, kPad, pad) && !memcmp(plain.data() + end - sizeof kEnd, kEnd, sizeof kEnd);
}

} // namespace

bool opens(const std::vector<uint8_t> &file, const uint8_t address[6])
{
    if (!shaped(file)) return false;
    std::vector<uint8_t> plain;
    decrypt(file, address, plain, true);
    return plain_ok(plain);
}

bool find_address(const std::vector<uint8_t> &file, uint8_t address[6], std::atomic<int> *progress,
                  const std::atomic<bool> *cancel)
{
    if (!shaped(file)) return false;
    const uint32_t seed = word(file.data() + 20), w0 = word(file.data() + kHeader), w1 = word(file.data() + kHeader + 4);
    const unsigned threads = std::max(1u, std::thread::hardware_concurrency() > 2 ? std::thread::hardware_concurrency() - 2 : 1u);
    std::atomic<uint32_t> found{0xFFFFFFFFu}, done{0};
    auto work = [&](uint32_t from, uint32_t to) {
        uint8_t a[6] = {0x00, 0x50, 0xF2};
        for (uint32_t x = from; x < to; x++) {
            if ((x & 0xFFF) == 0) {
                if (found.load() != 0xFFFFFFFFu || (cancel && cancel->load())) return;
                if (progress) progress->store((int)((uint64_t)(done += 0x1000) * 1000 / 0x1000000));
            }
            a[3] = (uint8_t)(x >> 16), a[4] = (uint8_t)(x >> 8), a[5] = (uint8_t)x;
            Keys k(seed, a);
            const Blowfish bf(k.key, 56);
            uint32_t l = w0 ^ k.mt.next(), r = w1 ^ k.mt.next();
            bf.decrypt(l, r);
            if ((l & 0xFF) >= 8) continue; // the first byte counts the padding: 7 at most
            if (opens(file, a)) found = x;
        }
    };
    std::vector<std::thread> t;
    for (unsigned i = 0; i < threads; i++)
        t.emplace_back(work, (uint32_t)((uint64_t)0x1000000 * i / threads), (uint32_t)((uint64_t)0x1000000 * (i + 1) / threads));
    for (std::thread &x : t) x.join();
    if (found.load() == 0xFFFFFFFFu) return false;
    const uint32_t x = found.load();
    const uint8_t a[6] = {0x00, 0x50, 0xF2, (uint8_t)(x >> 16), (uint8_t)(x >> 8), (uint8_t)x};
    memcpy(address, a, 6);
    return true;
}

void encrypt(std::vector<uint8_t> &file, const std::vector<uint8_t> &plain, const uint8_t address[6])
{
    file.resize(kHeader + plain.size());
    Keys k(word(file.data() + 20), address);
    const Blowfish bf(k.key, 56);
    uint8_t *out = file.data() + kHeader;
    for (size_t at = 0; at + 8 <= plain.size(); at += 8) { // as the game writes: Blowfish, then the stream (0xA4B10, 0xA2F60)
        uint32_t l = word(plain.data() + at), r = word(plain.data() + at + 4);
        bf.encrypt(l, r);
        put(out + at, l ^ k.mt.next()), put(out + at + 4, r ^ k.mt.next());
    }
}

bool encrypt_again(std::vector<uint8_t> &file, const uint8_t from[6], const uint8_t to[6])
{
    if (!shaped(file)) return false;
    std::vector<uint8_t> plain;
    decrypt(file, from, plain, false);
    if (!plain_ok(plain)) return false;
    encrypt(file, plain, to);
    return opens(file, to);
}

} // namespace doa_profile
