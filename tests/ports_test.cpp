// The controller port rules (loader/src/input/ports.cpp) alone, no device needed: run by every build (loader
// CMakeLists.txt ports_test; a failure fails it). From the Dead or Alive port.
#include "input/ports.h"

#include <cstdio>

static int g_failed;

static void check(const char *what, long got, long want)
{
    if (got != want) g_failed++;
    printf("%s  %s: %ld%s\n", got == want ? "ok  " : "FAIL", what, got, got == want ? "" : " (wrong)");
}

int main()
{
    using namespace ports;
    uint32_t in, out;
    const int sdl0 = kXInput;

    update(0);
    check("no pad: the keyboard's two ports", get_devices(), 0x3);
    check("nothing changed since", get_changes(&in, &out), 0);

    update(1u << 2); // Windows put the only pad on index 2
    check("the first pad is player 1, whatever its slot", port_of(2), 0);
    check("no change to tell: the port had the keyboard", get_changes(&in, &out), 0);

    update(1u << 2 | 1u << sdl0);
    check("the second pad is player 2", port_of(sdl0), 1);

    update(1u << 2 | 1u << sdl0 | 1u << 0);
    check("the third is player 3, also from a lower slot", port_of(0), 2);
    check("player 1 keeps the port", port_of(2), 0);
    check("told", get_changes(&in, &out), 1);
    check("in", in, 0x4);
    check("out", out, 0);

    update(1u << sdl0 | 1u << 0); // player 1's pad unplugged
    check("player 2 stays player 2", port_of(sdl0), 1);
    check("player 3 stays player 3", port_of(0), 2);
    update(1u << sdl0 | 1u << 0 | 1u << 3); // back, on another slot
    check("plugged in again: player 1", port_of(3), 0);

    update(1u << sdl0 | 1u << 3); // player 3 gone and back between two questions
    update(1u << sdl0 | 1u << 3 | 1u << 0);
    check("out and in again is told", get_changes(&in, &out), 1);
    check("in", in, 0x4);
    check("out", out, 0x4);

    update(1u << sdl0 | 1u << 3);
    check("unplugged is told", get_changes(&in, &out), 1);
    check("in", in, 0);
    check("out", out, 0x4);

    update(0x1F);
    check("five pads: four ports", connected(), 0xF);
    int without = 0;
    for (int s = 0; s < kSources; s++) without += (0x1F >> s & 1) && port_of(s) < 0;
    check("the fifth has none", without, 1);

    update(0);
    update(0x3, false);
    check("pad_ports = 0: both pads are player 1", port_of(0) + port_of(1), 0);
    check("the keyboard is still two players", connected(), 0x3);

    update(0);
    update(1u << 1 | 1u << sdl0, true, true); // pad_swap
    check("swapped: the first pad is player 2", port_of(1), 1);
    check("swapped: the second is player 1", port_of(sdl0), 0);
    update(1u << 1 | 1u << sdl0 | 1u << 2, true, true);
    check("swapped: the third is player 3", port_of(2), 2);
    update(1u << sdl0 | 1u << 2, true, true);
    update(1u << sdl0 | 1u << 2 | 1u << 1, true, true);
    check("swapped, out and in again: player 2", port_of(1), 1);
    update(0);
    update(1u << 1, true, true);
    check("swapped, one pad: player 2, beside the keyboard's player 1", port_of(1), 1);
    update(0);
    update(0x3, false, true);
    check("pad_ports = 0 has no swap", port_of(0) + port_of(1), 0);

    // one keyboard (every game but Dead or Alive's)
    const bool each = true, swap = true;
    update(0, each, !swap, kOneBoard);
    check("one keyboard, no pad: port 0 only", get_devices(), 0x1);
    update(1u << 1, each, !swap, kOneBoard);
    check("one pad: beside the keyboard on port 0", connected(), 0x1);
    update(1u << 1 | 1u << sdl0, each, !swap, kOneBoard);
    check("a second pad is told", get_changes(&in, &out), 1);
    check("in: port 1", in, 0x2);
    update(1u << 1, each, !swap, kOneBoard);
    check("gone again: told", get_changes(&in, &out), 1);
    check("out: port 1", out, 0x2);
    update(1u << sdl0, each, !swap, kOneBoard);
    check("player 1's pad gone: the keyboard keeps port 0", connected() & 1, 1);
    update(0, each, !swap, kOneBoard);
    update(1u << 1, each, swap, kOneBoard);
    check("swapped, one pad: keyboard 1, pad 2", port_of(1) * 16 + (long)connected(), 0x13);
    update(0, each, !swap, kOneBoard);
    update(0x3, !each, !swap, kOneBoard);
    check("pad_ports = 0: one port, as before", connected(), 0x1);

    printf(g_failed ? "%d FAILED\n" : "all passed\n", g_failed);
    return g_failed != 0;
}
