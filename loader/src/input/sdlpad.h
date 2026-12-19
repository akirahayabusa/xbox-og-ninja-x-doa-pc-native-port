// The controllers XInput does not see (DualShock 3/4, DualSense, Switch Pro, Joy-Con, DirectInput pads and adapters),
// read through SDL3 on a thread of their own and handed to the pad poll in Xbox layout (input/xinput.cpp).
// XInput pads stay with XInput: SDL skips them, so no pad is read twice.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace sdlpad {

// XInput's XINPUT_GAMEPAD layout, the SDL pads merged: buttons as XINPUT_GAMEPAD_* (D-pad 0x1-0x8, START 0x10,
// BACK 0x20, thumbs 0x40/0x80, shoulders 0x100/0x200, A B X Y 0x1000-0x8000)
struct State {
    uint16_t buttons;
    uint8_t lt, rt;
    int16_t lx, ly, rx, ry;
};

void start(int virtual_pads = 0, int virtual_unknown = 0); // once, when the game initializes its input (XInitDevices); virtual_*: below
bool read(State &s);                   // all pads merged; false while no SDL pad is open
void rumble(uint16_t low, uint16_t high); // every pad's motors (left = low frequency), passed on by the pad thread

// One pad at a time (input/ports.h): a pad keeps its slot while it is plugged in
constexpr int kSlots = 8;
uint32_t present();                    // bit i: slot i has a pad
bool read_slot(int slot, State &s);
void rumble_slot(int slot, uint16_t low, uint16_t high);
std::string name_slot(int slot);       // the pad's name (UTF-8)

// The controllers plugged in whose buttons SDL has no layout for, by name (UTF-8): nothing reads them
std::vector<std::string> unknown();

// Tests: pads SDL makes up, which then go the way of real ones (found, opened, given a slot and read); virtual_unknown:
// as many more without a layout
constexpr uint16_t kUnplugged = 0xFFFF; // held: the pad is unplugged meanwhile
void virtual_hold(int pad, uint16_t buttons); // the buttons held on virtual pad 0 .. 7, as State::buttons

} // namespace sdlpad
