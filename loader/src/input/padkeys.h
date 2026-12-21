// Ninja Gaiden Black's controls on PC: keys pressed into the Xbox pad, and the PC pad's buttons remapped. The game
// only reads its pad (it has no keyboard support of its own), so a key simply presses a pad input: a button, a
// trigger, a D-pad direction or a stick fully to one side. hayabusa.ini: kb_<input> = Key[,Key] (two keys at most),
// padmap_<input> = <input> (that game input comes from this button of the PC pad; absent = the same button).
// BLACK keeps its own action bindings (input/bindings.cpp).
// Dead or Alive's and Tenchu 3's programs (GameHooks::two_boards, input/ports.h) have two players on the one keyboard,
// each with keys of their own (kp1_<input>, kp2_<input>), and each of the four players' pads its own remapping
// (pad1_<input> .. pad4_<input>, instead of padmap_<input>).
#pragma once

#include "padlayout.h"

#include <cstdint>
#include <cstdio>

namespace padkeys {

// The pad inputs, in the order of hayabusa.ini and the launcher's Controls page (shared/padlayout.h)
enum Input {
    kA, kB, kX, kY, kBlack, kWhite, kLT, kRT, kStart, kBack, kLThumb, kRThumb,
    kDUp, kDDown, kDLeft, kDRight,
    kLUp, kLDown, kLLeft, kLRight, kRUp, kRDown, kRLeft, kRRight,
    kInputs
};
constexpr int kButtons = kDUp; // A .. RThumb: the inputs a PC pad button can be remapped to
const char *ini_name(int input);

constexpr int kPadPlayers = 4; // the console's controller ports
void set_player_defaults(const padlayout::PlayerKeys &keys); // the game's two keyboard players' keys, before its lines are read
bool load_ini(const char *key, const char *value); // kb_*, kp1_*, kp2_*, padmap_*, pad1_* .. pad4_* lines; false if not one of them
void save_ini(FILE *f, bool players); // players: the per-player lines too (only the programs that have them, so the
                                      // other programs' files stay as they were)

// Once per pad poll, after the PC pads were read into the Xbox pad (input/xinput.cpp): pc = the PC pads' merged
// state in Xbox layout before remapping; keys apply while the game window has focus.
struct Pad {
    uint16_t buttons;   // Xbox wButtons: D-pad 0x1-0x8, START 0x10, BACK 0x20, thumbs 0x40/0x80
    uint8_t analog[8];  // A B X Y BLACK WHITE LT RT
    int16_t lx, ly, rx, ry;
};
void apply(Pad &pad, bool focus);
void apply_player(int player, Pad &pad, bool focus); // player 0-3: that player's pad's buttons remapped; players 0 and 1 their keys too

} // namespace padkeys
