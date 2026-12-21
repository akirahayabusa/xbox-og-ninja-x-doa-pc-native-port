// The keyboard layout in hayabusa.ini, one list for the game program (loader input/padkeys.cpp) and the launcher's
// Controls page (launcher keys.h), so what the page writes the game reads: the pad inputs in order, each one's name in
// kb_<name> / padmap_<name> (kp1_ / kp2_ / pad1_ .. pad4_ for each player's), and the default keys (Windows virtual-key
// codes; the spelling of a key is keynames.h's).
#pragma once

#include <cstdint>

namespace padlayout {

constexpr int kInputs = 24;  // A B X Y BLACK WHITE LT RT START BACK LTHUMB RTHUMB, the D-pad, the two sticks' four sides
constexpr int kButtons = 12; // A .. RTHUMB: the inputs a PC pad button can be remapped to

inline constexpr const char *kIni[kInputs] = {
    "a",     "b",     "x",      "y",      "black", "white", "lt",    "rt",
    "start", "back",  "lthumb", "rthumb", "dup",   "ddown", "dleft", "dright",
    "lup",   "ldown", "lleft",  "lright", "rup",   "rdown", "rleft", "rright"};

// two keys an input at most; 0 = none. The right stick on the arrow keys (VK_UP 0x26, VK_DOWN 0x28, VK_LEFT 0x25,
// VK_RIGHT 0x27)
inline constexpr uint16_t kDefaults[kInputs][2] = {
    {'L', 0}, {'I', 0}, {'J', 0}, {'K', 0}, {'Z', 0}, {'X', 0}, {'O', 0}, {'Q', 0},
    {'B', 0}, {'V', 0}, {'C', 0}, {'N', 0},
    {'T', 0}, {'G', 0}, {'F', 0}, {'H', 0},
    {'W', 0}, {'S', 0}, {'A', 0}, {'D', 0}, {0x26, 0}, {0x28, 0}, {0x25, 0}, {0x27, 0}};

// Two players on one keyboard (programs with a port for each player, input/ports.h: kp1_<name>, kp2_<name>), from the
// Dead or Alive port (the user, 2026-12-04: W S A D and the arrow keys). They press the D-pad, which a fighting game
// reads without a dead zone. Player 1's buttons are under the right hand, in the pad's places (J K over L I: X Y A B);
// player 2's are the number pad's, with keys beside Enter for keyboards that have none. The sticks have no keys.
// VK_RETURN 0x0D, VK_BACK 0x08, VK_NUMPAD1..8 0x61..0x68, VK_ADD 0x6B, VK_SUBTRACT 0x6D, VK_OEM_1 ';' 0xBA,
// VK_OEM_COMMA 0xBC, VK_OEM_PERIOD 0xBE, VK_OEM_2 '/' 0xBF, VK_OEM_4 '[' 0xDB, VK_OEM_6 ']' 0xDD, VK_OEM_7 quote 0xDE
inline constexpr uint16_t kPlayerKeys[2][kInputs][2] = {
    {{'L', 0}, {'I', 0}, {'J', 0}, {'K', 0}, {'H', 0}, {'N', 0}, {'U', 0}, {'O', 0},
     {0x0D, 'B'}, {0x08, 'V'}, {0, 0}, {0, 0},
     {'W', 0}, {'S', 0}, {'A', 0}, {'D', 0}},
    {{0x63, 0xBF}, {0x65, 0xBA}, {0x61, 0xBC}, {0x62, 0xBE},
     {0x67, 0}, {0x68, 0}, {0x64, 0xDB}, {0x66, 0xDD},
     {0x6B, 0xDE}, {0x6D, 0}, {0, 0}, {0, 0},
     {0x26, 0}, {0x28, 0}, {0x25, 0}, {0x27, 0}}};

// The same for a game that walks with the left stick alone (Tenchu 3: its D-pad picks the item, seen in its versus,
// docs/48 P26). Player 1's are kDefaults, as before it had two (the user, 2026-12-21), but for the camera: player 2 walks
// with the arrows, so it is on Y M U P, up, down, left and right, around J K L I. Player 2's buttons are kPlayerKeys', the
// items on Home, End, Delete and Page Down, the stick clicks on Insert and Page Up, the camera on the number pad's 9 0 / *.
// VK_PRIOR 0x21, VK_NEXT 0x22, VK_END 0x23, VK_HOME 0x24, VK_INSERT 0x2D, VK_DELETE 0x2E, VK_NUMPAD0 0x60, VK_NUMPAD9 0x69,
// VK_MULTIPLY 0x6A, VK_DIVIDE 0x6F
inline constexpr uint16_t kPlayerKeysStick[2][kInputs][2] = {
    {{'L', 0}, {'I', 0}, {'J', 0}, {'K', 0}, {'Z', 0}, {'X', 0}, {'O', 0}, {'Q', 0},
     {'B', 0}, {'V', 0}, {'C', 0}, {'N', 0},
     {'T', 0}, {'G', 0}, {'F', 0}, {'H', 0},
     {'W', 0}, {'S', 0}, {'A', 0}, {'D', 0}, {'Y', 0}, {'M', 0}, {'U', 0}, {'P', 0}},
    {{0x63, 0xBF}, {0x65, 0xBA}, {0x61, 0xBC}, {0x62, 0xBE},
     {0x67, 0}, {0x68, 0}, {0x64, 0xDB}, {0x66, 0xDD},
     {0x6B, 0xDE}, {0x6D, 0}, {0x2D, 0}, {0x21, 0},
     {0x24, 0}, {0x23, 0}, {0x2E, 0}, {0x22, 0},
     {0x26, 0}, {0x28, 0}, {0x25, 0}, {0x27, 0}, {0x69, 0}, {0x60, 0}, {0x6F, 0}, {0x6A, 0}}};
using PlayerKeys = uint16_t[2][kInputs][2];

} // namespace padlayout
