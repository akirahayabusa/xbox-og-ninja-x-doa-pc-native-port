#pragma once
// The CPU the game's threads share, like the single-core Xbox (pin_to_one_cpu in main.cpp chooses it): which threads go
// on it and which stay off.
#include <windows.h>

namespace game_cpu {
// The calling thread runs game code: on the game's CPU (or the performance cores, --multicore on a hybrid CPU).
void bind_game_thread();
// The calling thread is host code (the sound mixer, input, the perf sampler): off the game's CPU.
void leave();
} // namespace game_cpu
