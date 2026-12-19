#include "input/ports.h"

#include <atomic>

namespace ports {
namespace {

std::atomic<int8_t> g_port[kSources] = {}; // port + 1; 0: none

// XAPI's device type record: the ports with a device, whether one changed, the ports the game was last told of
uint32_t g_current, g_changed, g_told;

} // namespace

int port_of(int source) { return source >= 0 && source < kSources ? g_port[source].load(std::memory_order_relaxed) - 1 : -1; }

uint32_t connected() { return g_current; }

void update(uint32_t present, bool each, bool swap, uint32_t board)
{
    uint32_t pads = 0; // ports with a pad
    for (int s = 0; s < kSources; s++) {
        int p = port_of(s);
        if (p < 0) continue;
        if (present >> s & 1) pads |= 1u << p;
        else g_port[s] = 0;
    }
    for (int s = 0; s < kSources; s++) {
        if (!(present >> s & 1) || port_of(s) >= 0) continue;
        if (!each) {
            g_port[s] = 1;
            continue;
        }
        for (int n = 0; n < kPorts; n++) {
            const int p = swap && n < 2 ? 1 - n : n; // the order ports are given in: 2 1 3 4 when swapped
            if (pads >> p & 1) continue;
            g_port[s] = (int8_t)(p + 1);
            pads |= 1u << p;
            break;
        }
    }
    // Under the keyboard's ports nothing is seen to change when a pad comes or goes: the controller there stays.
    uint32_t now = pads | board;
    g_changed |= now ^ g_current;
    g_current = now;
}

uint32_t get_devices()
{
    g_changed = 0;
    g_told = g_current;
    return g_current;
}

bool get_changes(uint32_t *insertions, uint32_t *removals)
{
    if (!g_changed) {
        *insertions = *removals = 0;
        return false;
    }
    // a port that had a device, has one, and changed in between: out and in again
    const uint32_t again = g_changed & g_told & g_current;
    *insertions = (g_current & ~g_told) | again;
    *removals = (g_told & ~g_current) | again;
    g_changed = 0;
    g_told = g_current;
    return (*insertions | *removals) != 0;
}

} // namespace ports
