// The keyboard's two players and the four players' pad remapping (loader/src/input/padkeys.cpp) alone, with a keyboard
// of its own in place of Windows' (GetAsyncKeyState is test_key here). From doa-native's tools/padkeys_test.cpp
// (doa-v1.1.0-final), which DOA's release checked; built and run with every build like ports_test (docs/35 5c).
#include "input/padkeys.h"
#include "keynames.h"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

static bool g_down[256];
SHORT WINAPI test_key(int k) { return g_down[k & 255] ? (SHORT)0x8000 : 0; }

static int g_failed;
static void check(const char *what, int got, int want)
{
    if (got != want) g_failed++;
    printf("%s  %s: 0x%x%s\n", got == want ? "ok  " : "FAIL", what, got, got == want ? "" : " (wrong)");
}

static padkeys::Pad press(int player, std::initializer_list<int> keys, bool focus = true, padkeys::Pad pad = {})
{
    memset(g_down, 0, sizeof g_down);
    for (int k : keys) g_down[k] = true;
    padkeys::apply_player(player, pad, focus);
    return pad;
}

int main()
{
    const std::initializer_list<int> both = {'W', 'D', 'J', VK_DOWN, VK_LEFT, VK_NUMPAD3};
    padkeys::Pad p1 = press(0, both), p2 = press(1, both);
    check("both at once: player 1 up and right", p1.buttons, 0x1 | 0x8);
    check("player 1 X", p1.analog[2], 255);
    check("player 1 not A", p1.analog[0], 0);
    check("player 2 down and left", p2.buttons, 0x2 | 0x4);
    check("player 2 A", p2.analog[0], 255);
    check("player 2 not X", p2.analog[2], 0);
    check("players 3 and 4 have no keys", press(2, both).buttons | press(3, both).buttons, 0);
    check("left and right together: neither", press(0, {'A', 'D', 'W'}).buttons, 0x1);
    check("no focus: no keys", press(0, {'W'}, false).buttons, 0);
    check("Alt+Enter is not START", press(0, {VK_MENU, VK_RETURN}).buttons, 0);
    check("Enter is player 1's START", press(0, {VK_RETURN}).buttons, 0x10);
    check("Enter is not player 2's", press(1, {VK_RETURN}).buttons, 0);
    padkeys::Pad pad = {};
    pad.buttons = 0x4, pad.analog[3] = 200, pad.lx = -20000;
    pad = press(0, {'J'}, true, pad);
    check("a pad on the same port stays: D-pad", pad.buttons, 0x4);
    check("its Y", pad.analog[3], 200);
    check("its stick", pad.lx, -20000);
    check("with the key's X", pad.analog[2], 255);

    padkeys::load_ini("kp2_a", "Q");
    check("hayabusa.ini: player 2's A on Q", press(1, {'Q'}).analog[0], 255);
    check("the old key is free", press(1, {VK_NUMPAD3}).analog[0], 0);
    check("player 1's keys are as before", press(0, {'L'}).analog[0], 255);

    // each player's pad has its own buttons: player 1 A and B swapped, player 2 X on RB (White's place is LB)
    padkeys::load_ini("pad1_a", "b");
    padkeys::load_ini("pad1_b", "a");
    padkeys::load_ini("pad2_x", "black");
    padkeys::load_ini("padmap_y", "a"); // Ninja Gaiden's line: not these players'
    padkeys::Pad a_down = {}, rb_down = {};
    a_down.analog[0] = 180, rb_down.analog[4] = 255;
    check("player 1's pad: A presses B", press(0, {}, true, a_down).analog[1], 180);
    check("and not A", press(0, {}, true, a_down).analog[0], 0);
    check("player 2's pad: A is A", press(1, {}, true, a_down).analog[0], 180);
    check("player 2's pad: RB presses X", press(1, {}, true, rb_down).analog[2], 255);
    check("player 1's pad: RB does not press X", press(0, {}, true, rb_down).analog[2], 0);
    check("player 3's pad: A is A", press(2, {}, true, a_down).analog[0], 180);
    check("and not Y", press(2, {}, true, a_down).analog[3], 0);
    // players 3 and 4: pad3_a = y is "the game's A comes from the controller's Y"
    padkeys::load_ini("pad3_a", "y");
    padkeys::load_ini("pad4_b", "x");
    padkeys::Pad y_down = {}, x_down = {};
    y_down.analog[3] = 150, x_down.analog[2] = 90;
    check("player 3's pad: Y presses A", press(2, {}, true, y_down).analog[0], 150);
    check("player 3's pad: A no longer presses A", press(2, {}, true, a_down).analog[0], 0);
    check("player 4's pad: X presses B", press(3, {}, true, x_down).analog[1], 90);
    check("player 4's pad: A is still A", press(3, {}, true, a_down).analog[0], 180);
    check("player 1's pad does not follow player 4's", press(0, {}, true, x_down).analog[1], 0);
    check("players 3 and 4 have no keys still", press(2, {'J'}).analog[2] | press(3, {VK_NUMPAD3}).analog[0], 0);
    check("remapped without focus too (a pad plays in the background as before)", press(0, {}, false, a_down).analog[1], 180);

    // no key twice, within a player or between them
    char name[32];
    FILE *f = tmpfile();
    padkeys::save_ini(f, true);
    rewind(f);
    int used[0x102] = {}, twice = 0, read = 0;
    char line[128], value[64];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "kp", 2) || sscanf(line, "%31s = %63s", name, value) < 2) continue;
        const std::string v = value;
        const size_t comma = v.find(',');
        for (const std::string &part : {v.substr(0, comma), comma == std::string::npos ? std::string() : v.substr(comma + 1)}) {
            const uint16_t k = keynames::from_ini(part); // the names the file is written with (shared/keynames.cpp)
            if (k && used[k]++) twice++, printf("      key %s again at %s\n", part.c_str(), name);
        }
        read++;
    }
    check("the players' key lines read back", read, 2 * padkeys::kInputs);
    check("keys used twice", twice, 0);

    // a game that walks with the left stick (Tenchu 3): both players at once
    padkeys::set_player_defaults(padlayout::kPlayerKeysStick);
    const std::initializer_list<int> walk = {'W', 'H', 'U', VK_LEFT, VK_DELETE};
    p1 = press(0, walk), p2 = press(1, walk);
    check("stick: player 1 walks up", p1.ly, 32767);
    check("stick: player 1's next item", p1.buttons, 0x8);
    check("stick: player 1 looks left", p1.rx, -32768);
    check("stick: player 2 walks left", p2.lx, -32768);
    check("stick: player 2's item before", p2.buttons, 0x4);
    check("stick: not each other's", p1.lx | p2.ly, 0);
    printf(g_failed ? "%d FAILED\n" : "all passed\n", g_failed);
    return g_failed != 0;
}
